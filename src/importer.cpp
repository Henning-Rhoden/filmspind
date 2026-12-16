#include "importer.hpp"

#include <QDir>
#include <QDirIterator>
#include <QElapsedTimer>
#include <QFileInfo>
#include <QMetaObject>
#include <QStorageInfo>
#include <QStringList>

namespace {

constexpr int kBatchSize = 25;
constexpr qint64 kBatchIntervalMs = 200;
constexpr qint64 kProgressIntervalMs = 100;

bool isVideoSuffix(const QString& suffix) {
    const QString lower = suffix.toLower();
    return lower == "mp4" || lower == "mkv" || lower == "webm" || lower == "mov" || lower == "m4v";
}

} // namespace

// Schützt vor falschem Pfad-Update, wenn eine externe Platte unter /media oder /mnt gerade abgesteckt ist.
bool isLikelyUnmountedRemovable(const QString& filePath) {
    for (const char* prefix : {"/media/", "/mnt/", "/run/media/"}) {
        const QString p = QLatin1StringView(prefix);
        if (!filePath.startsWith(p)) {
            continue;
        }
        const qsizetype slashAfterRoot = filePath.indexOf('/', p.size());
        if (slashAfterRoot < 0) {
            return false;
        }
        const QString firstSeg = filePath.left(slashAfterRoot);
        const QDir firstDir(firstSeg);
        if (!firstDir.exists() || firstDir.isEmpty(QDir::AllEntries | QDir::NoDotAndDotDot)) {
            return true;
        }
        qsizetype mountEnd = slashAfterRoot;
        const bool checkSecondLevel =
            (p == "/run/media/") ||
            (p == "/media/" && QStorageInfo(firstSeg).rootPath() == QStorageInfo(p.chopped(1)).rootPath());
        if (checkSecondLevel) {
            const qsizetype next = filePath.indexOf('/', slashAfterRoot + 1);
            if (next > 0) {
                mountEnd = next;
            }
        }
        const QString mountPoint = filePath.left(mountEnd);
        const QDir dir(mountPoint);
        return !dir.exists() || dir.isEmpty(QDir::AllEntries | QDir::NoDotAndDotDot);
    }
    return false;
}

Importer::Importer(QObject* parent) : QObject(parent) {
    qRegisterMetaType<ImportItem>();
    qRegisterMetaType<QList<ImportItem>>();
    qRegisterMetaType<ImportFailure>();
    qRegisterMetaType<QList<ImportFailure>>();
}

Importer::~Importer() { stopAndWait(); }

void Importer::cancel() {
    if (m_worker.joinable()) {
        m_worker.request_stop();
    }
}

void Importer::stopAndWait() {
    m_session.fetch_add(1);
    if (m_worker.joinable()) {
        m_worker.request_stop();
        m_worker.join();
    }
    m_running.store(false);
}

void Importer::start(const QString& rootDir, QSet<QString> knownPaths, QHash<QString, QString> knownHashes) {
    stopAndWait();
    const std::uint64_t session = m_session.fetch_add(1) + 1;

    m_running.store(true);
    m_worker = std::jthread([this, session, rootDir, knownPaths = std::move(knownPaths),
                             knownHashes = std::move(knownHashes)](std::stop_token stop) mutable {
        QStringList files;
        QDirIterator it(rootDir, QDir::Files, QDirIterator::Subdirectories);
        while (it.hasNext() && !stop.stop_requested()) {
            const QString candidate = it.next();
            const QFileInfo info(candidate);
            if (!isVideoSuffix(info.suffix()) || !info.isFile()) {
                continue;
            }
            const QString absPath = info.absoluteFilePath();
            if (!knownPaths.contains(absPath)) {
                files << absPath;
            }
        }
        files.sort();

        const int total = static_cast<int>(files.size());
        if (!stop.stop_requested()) {
            QMetaObject::invokeMethod(
                this,
                [this, session, total] {
                    if (m_session.load() == session) {
                        emit scanFinished(total);
                    }
                },
                Qt::QueuedConnection);
        }

        QList<ImportItem> batch;
        batch.reserve(kBatchSize);
        QList<ImportFailure> failures;
        QElapsedTimer batchTimer;
        QElapsedTimer progressTimer;
        batchTimer.start();
        progressTimer.start();

        auto flushBatch = [&] {
            if (batch.isEmpty()) {
                return;
            }
            QList<ImportItem> payload = std::move(batch);
            batch.clear();
            batch.reserve(kBatchSize);
            batchTimer.restart();
            QMetaObject::invokeMethod(
                this,
                [this, session, payload = std::move(payload)] {
                    if (m_session.load() == session) {
                        emit batchReady(payload);
                    }
                },
                Qt::QueuedConnection);
        };

        int done = 0;
        bool cancelled = stop.stop_requested();
        for (const QString& file : files) {
            if (stop.stop_requested()) {
                cancelled = true;
                break;
            }
            auto result = probe(file, stop);
            if (!result) {
                if (result.error().kind == ProbeErrorKind::Cancelled || stop.stop_requested()) {
                    cancelled = true;
                    break;
                }
                ++done;
                failures << ImportFailure{.path = file, .reason = result.error().message};
            } else {
                ++done;
                const Media& media = *result;
                bool oldMissing = false;
                const auto hashIt = knownHashes.constFind(media.hash);
                if (hashIt != knownHashes.constEnd() && hashIt.value() != media.path) {
                    const QString& oldPath = hashIt.value();
                    oldMissing = !QFileInfo(oldPath).isFile() && !isLikelyUnmountedRemovable(oldPath);
                    if (oldMissing) {
                        knownHashes.insert(media.hash, media.path);
                    }
                } else if (hashIt == knownHashes.constEnd()) {
                    knownHashes.insert(media.hash, media.path);
                }
                batch << ImportItem{.media = std::move(*result), .oldPathMissing = oldMissing};
                if (batch.size() >= kBatchSize || batchTimer.elapsed() >= kBatchIntervalMs) {
                    flushBatch();
                }
            }

            if (done == total || progressTimer.elapsed() >= kProgressIntervalMs) {
                progressTimer.restart();
                const QString name = QFileInfo(file).fileName();
                QMetaObject::invokeMethod(
                    this,
                    [this, session, done, total, name] {
                        if (m_session.load() == session) {
                            emit progressChanged(done, total, name);
                        }
                    },
                    Qt::QueuedConnection);
            }
        }

        flushBatch();
        m_running.store(false);
        QMetaObject::invokeMethod(
            this,
            [this, session, done, cancelled, failures = std::move(failures)] {
                if (m_session.load() == session) {
                    emit finished(done, cancelled, failures);
                }
            },
            Qt::QueuedConnection);
    });
}
