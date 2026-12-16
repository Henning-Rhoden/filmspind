#include "thumbnails.hpp"

#include <QColor>
#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QFileInfo>
#include <QImage>
#include <QImageIOHandler>
#include <QImageReader>
#include <QMetaObject>
#include <QPainter>
#include <QProcess>
#include <QStandardPaths>
#include <QUrl>
#include <algorithm>
#include <cmath>
#include <cstdio>

namespace {

constexpr int kThumbMaxWidth = 480;
constexpr int kThumbMaxHeight = 270;
constexpr int kJpegQuality = 86;
constexpr int kFfmpegTimeoutMs = 8000;
constexpr int kPollIntervalMs = 50;

QStringList findSidecarThumbnails(const QString& videoPath) {
    const QFileInfo info(videoPath);
    const QString base = info.absolutePath() + '/' + info.completeBaseName();
    QStringList out;
    for (const char* ext : {".webp", ".jpg", ".jpeg", ".png", ".WEBP", ".JPG", ".JPEG", ".PNG"}) {
        const QString candidate = base + QLatin1StringView(ext);
        if (QFileInfo(candidate).isFile()) {
            out << candidate;
        }
    }
    return out;
}

bool isSafeHash(const QString& hash) {
    if (hash.isEmpty() || hash.size() > 128) {
        return false;
    }
    for (QChar ch : hash) {
        if (!ch.isLetterOrNumber() && ch != '_' && ch != '-') {
            return false;
        }
    }
    return true;
}

bool saveScaledImage(const QString& sourcePath, const QString& tmpPath) {
    QImageReader reader(sourcePath);
    reader.setAutoTransform(true);
    const QSize orig = reader.size();
    const bool rotated90 = (reader.transformation() & QImageIOHandler::TransformationRotate90) != 0;
    const int preMaxW = rotated90 ? kThumbMaxHeight : kThumbMaxWidth;
    const int preMaxH = rotated90 ? kThumbMaxWidth : kThumbMaxHeight;
    if (orig.isValid() && (orig.width() > preMaxW * 2 || orig.height() > preMaxH * 2)) {
        reader.setScaledSize(orig.scaled(preMaxW, preMaxH, Qt::KeepAspectRatio));
    }
    QImage img = reader.read();
    if (img.isNull()) {
        return false;
    }
    if (img.width() > kThumbMaxWidth || img.height() > kThumbMaxHeight) {
        img = img.scaled(kThumbMaxWidth, kThumbMaxHeight, Qt::KeepAspectRatio, Qt::SmoothTransformation);
    }
    if (img.hasAlphaChannel()) {
        QImage flat(img.size(), QImage::Format_RGB32);
        flat.fill(QColor(0x14, 0x1a, 0x22)); // Theme.bgSurface
        QPainter painter(&flat);
        painter.drawImage(0, 0, img);
        painter.end();
        img = std::move(flat);
    }
    QFile out(tmpPath);
    if (!out.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        return false;
    }
    if (!img.save(&out, "JPEG", kJpegQuality) || !out.flush()) {
        out.close();
        QFile::remove(tmpPath);
        return false;
    }
    out.close();
    return out.error() == QFileDevice::NoError;
}

} // namespace

ThumbnailCache::ThumbnailCache(QObject* parent) : QObject(parent) {}

ThumbnailCache::~ThumbnailCache() {
    {
        std::scoped_lock lock(m_mutex);
        ++m_generation;
        m_activeCancelled = true;
        m_queue.clear();
    }
    if (m_worker.joinable()) {
        m_worker.request_stop();
        m_cv.notify_all();
    }
}

void ThumbnailCache::setCacheDir(const QString& dir) {
    std::scoped_lock lock(m_mutex);
    ++m_generation;
    m_activeCancelled = true;
    const QString normalizedDir = dir.isEmpty() ? QString{} : QDir(dir).absolutePath();
    if (!normalizedDir.isEmpty()) {
        QDir().mkpath(normalizedDir);
    }
    m_cacheDir = normalizedDir;
    m_attempted.clear();
    m_queue.clear();
    m_ffmpegChecked = false;
}

QString ThumbnailCache::cacheDir() const {
    std::scoped_lock lock(m_mutex);
    return m_cacheDir;
}

QString ThumbnailCache::cacheFilePath(const QString& hash) const {
    return m_cacheDir + '/' + hash + QStringLiteral(".jpg");
}

bool ThumbnailCache::isJobStaleLocked(std::uint64_t generation, const QString& hash) const {
    return m_generation != generation || m_activeCancelled || m_activeHash != hash;
}

bool ThumbnailCache::isJobStale(std::uint64_t generation, const QString& hash) const {
    std::scoped_lock lock(m_mutex);
    return isJobStaleLocked(generation, hash);
}

void ThumbnailCache::ensureWorkerStarted() {
    if (!m_worker.joinable()) {
        m_worker = std::jthread([this](std::stop_token stop) { workerLoop(stop); });
    }
}

QString ThumbnailCache::request(const QString& hash, const QString& videoPath, double duration) {
    if (!isSafeHash(hash)) {
        return {};
    }
    std::scoped_lock lock(m_mutex);
    if (m_cacheDir.isEmpty()) {
        return {};
    }
    const QString target = cacheFilePath(hash);
    if (QFileInfo(target).isFile()) {
        return QUrl::fromLocalFile(target).toString();
    }
    if (videoPath.isEmpty() || m_attempted.contains(hash)) {
        return {};
    }
    m_attempted.insert(hash);
    m_queue.push_back(Job{.hash = hash, .videoPath = videoPath, .duration = duration});
    ensureWorkerStarted();
    m_cv.notify_one();
    return {};
}

void ThumbnailCache::remove(const QString& hash) {
    if (!isSafeHash(hash)) {
        return;
    }
    std::scoped_lock lock(m_mutex);
    m_attempted.remove(hash);
    std::erase_if(m_queue, [&hash](const Job& j) { return j.hash == hash; });
    if (m_activeHash == hash) {
        m_activeCancelled = true;
    }
    if (!m_cacheDir.isEmpty()) {
        QFile::remove(cacheFilePath(hash));
    }
}

void ThumbnailCache::clear() {
    std::scoped_lock lock(m_mutex);
    ++m_generation;
    m_activeCancelled = true;
    m_attempted.clear();
    m_queue.clear();
    if (m_cacheDir.isEmpty()) {
        return;
    }
    QDir dir(m_cacheDir);
    for (const QString& file :
         dir.entryList({QStringLiteral("*.jpg"), QStringLiteral("*.jpg.part")}, QDir::Files)) {
        dir.remove(file);
    }
}

ThumbnailCache::CacheStats ThumbnailCache::stats() const {
    QString dirPath;
    {
        std::scoped_lock lock(m_mutex);
        dirPath = m_cacheDir;
    }
    if (dirPath.isEmpty()) {
        return {};
    }
    QDir dir(dirPath);
    if (!dir.exists()) {
        return {};
    }
    CacheStats out;
    const QFileInfoList entries = dir.entryInfoList({QStringLiteral("*.jpg")}, QDir::Files);
    out.count = static_cast<int>(entries.size());
    for (const QFileInfo& info : entries) {
        out.bytes += info.size();
    }
    return out;
}

bool ThumbnailCache::generateThumbnail(const Job& job, const QString& tmpPath, std::uint64_t generation,
                                       std::stop_token stop) const {
    if (stop.stop_requested() || isJobStale(generation, job.hash)) {
        return false;
    }
    for (const QString& sidecar : findSidecarThumbnails(job.videoPath)) {
        if (stop.stop_requested() || isJobStale(generation, job.hash)) {
            QFile::remove(tmpPath);
            return false;
        }
        if (saveScaledImage(sidecar, tmpPath)) {
            return true;
        }
        QFile::remove(tmpPath);
    }

    bool needCheck = false;
    bool useFfmpeg = false;
    {
        std::scoped_lock lock(m_mutex);
        if (isJobStaleLocked(generation, job.hash)) {
            return false;
        }
        needCheck = !m_ffmpegChecked;
        useFfmpeg = m_hasFfmpeg;
    }
    if (needCheck) {
        const bool found = !QStandardPaths::findExecutable(QStringLiteral("ffmpeg")).isEmpty();
        std::scoped_lock lock(m_mutex);
        m_hasFfmpeg = found;
        m_ffmpegChecked = true;
        useFfmpeg = found && !isJobStaleLocked(generation, job.hash);
    }
    const QFileInfo videoInfo(job.videoPath);
    const QString absVideo = videoInfo.absoluteFilePath();
    if (!useFfmpeg || !videoInfo.isFile()) {
        return false;
    }

    const double seekSec =
        (std::isfinite(job.duration) && job.duration > 4.0) ? std::min(15.0, job.duration * 0.15) : 0.0;
    QFile::remove(tmpPath);

    QStringList args{QStringLiteral("-nostdin"), QStringLiteral("-v"), QStringLiteral("error")};
    if (seekSec > 0.0) {
        args << QStringLiteral("-ss") << QString::number(seekSec, 'f', 2);
    }
    args << QStringLiteral("-i") << absVideo << QStringLiteral("-frames:v") << QStringLiteral("1")
         << QStringLiteral("-vf")
         << QString("scale=min(%1\\,iw):min(%2\\,ih):force_original_aspect_ratio=decrease")
                .arg(kThumbMaxWidth)
                .arg(kThumbMaxHeight)
         << QStringLiteral("-c:v") << QStringLiteral("mjpeg") << QStringLiteral("-q:v") << QStringLiteral("4")
         << QStringLiteral("-f") << QStringLiteral("mjpeg") << QStringLiteral("-y") << tmpPath;

    QProcess process;
    QElapsedTimer timer;
    timer.start();
    process.start(QStringLiteral("ffmpeg"), args);
    while (process.state() == QProcess::Starting) {
        if (stop.stop_requested() || isJobStale(generation, job.hash) || timer.elapsed() >= 3000) {
            process.kill();
            process.waitForFinished(1500);
            QFile::remove(tmpPath);
            return false;
        }
        process.waitForStarted(kPollIntervalMs);
    }
    if (process.state() == QProcess::NotRunning && process.error() == QProcess::FailedToStart) {
        QFile::remove(tmpPath);
        return false;
    }
    while (process.state() != QProcess::NotRunning) {
        if (stop.stop_requested() || isJobStale(generation, job.hash) ||
            timer.elapsed() >= kFfmpegTimeoutMs) {
            process.kill();
            process.waitForFinished(1500);
            QFile::remove(tmpPath);
            return false;
        }
        process.waitForFinished(kPollIntervalMs);
    }

    if (process.exitStatus() != QProcess::NormalExit || process.exitCode() != 0 ||
        !QFileInfo(tmpPath).isFile() || QFileInfo(tmpPath).size() == 0) {
        QFile::remove(tmpPath);
        return false;
    }
    return true;
}

void ThumbnailCache::workerLoop(std::stop_token stop) {
    while (!stop.stop_requested()) {
        Job job;
        QString targetPath;
        QString tmpPath;
        std::uint64_t generation = 0;
        {
            std::unique_lock lock(m_mutex);
            m_activeHash.clear();
            m_activeCancelled = false;
            m_cv.wait(lock, stop, [this] { return !m_queue.empty(); });
            if (stop.stop_requested()) {
                return;
            }
            job = std::move(m_queue.front());
            m_queue.pop_front();
            if (m_cacheDir.isEmpty()) {
                continue;
            }
            generation = m_generation;
            m_activeHash = job.hash;
            m_activeCancelled = false;
            targetPath = cacheFilePath(job.hash);
            tmpPath =
                m_cacheDir + '/' + job.hash + '.' + QString::number(++m_tmpSeq) + QStringLiteral(".jpg.part");
        }

        bool readyToEmit = false;
        if (QFileInfo(targetPath).isFile()) {
            std::scoped_lock lock(m_mutex);
            readyToEmit = !isJobStaleLocked(generation, job.hash) && QFileInfo(targetPath).isFile();
        } else {
            const bool ok = generateThumbnail(job, tmpPath, generation, stop);
            std::scoped_lock lock(m_mutex);
            if (ok && !stop.stop_requested() && !isJobStaleLocked(generation, job.hash)) {
                const QByteArray src = QFile::encodeName(tmpPath);
                const QByteArray dst = QFile::encodeName(targetPath);
                if (std::rename(src.constData(), dst.constData()) == 0) {
                    readyToEmit = true;
                } else {
                    QFile::remove(tmpPath);
                }
            } else {
                QFile::remove(tmpPath);
            }
        }

        if (readyToEmit) {
            const QString hash = job.hash;
            QMetaObject::invokeMethod(
                this,
                [this, hash, generation] {
                    bool stillValid = false;
                    {
                        std::scoped_lock lock(m_mutex);
                        stillValid = (m_generation == generation) && !m_cacheDir.isEmpty() &&
                                     QFileInfo(cacheFilePath(hash)).isFile();
                    }
                    if (stillValid) {
                        emit ready(hash);
                    }
                },
                Qt::QueuedConnection);
        }
    }
}
