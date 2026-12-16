#include "downloader.hpp"
#include "app_i18n.hpp"
#include "yt_dlp_util.hpp"

#include "importer.hpp"
#include "library.hpp"
#include "media.hpp"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QMetaObject>
#include <QNetworkReply>
#include <QRegularExpression>
#include <QStandardPaths>
#include <algorithm>
#include <cmath>
#include <cstdio>

#ifdef Q_OS_UNIX
#include <csignal>
#include <unistd.h>
#endif

namespace {

using YtDlpUtil::formatPercent;
using YtDlpUtil::stripAnsiAndControl;

QString trDl(const char* source) { return AppI18n::tr(source); }

constexpr qsizetype kMaxLineBufferBytes = 64 * 1024;
constexpr qsizetype kMaxStderrTailLines = 12;
constexpr qsizetype kMaxStderrLineChars = 400;
constexpr qsizetype kMaxUpdateOutputBytes = 256 * 1024;
constexpr int kDownloadKillGraceMs = 2000;
constexpr int kVersionTimeoutMs = 5000;
constexpr int kPollIntervalMs = 50;
constexpr int kUpdateProcTimeoutMs = 120000;

// cppcheck-suppress constParameterReference
void configureProcessGroup(QProcess& proc) {
#ifdef Q_OS_UNIX
    proc.setChildProcessModifier([] {
        (void)::setpgid(0, 0);
        (void)std::signal(SIGTERM, SIG_DFL);
    });
#else
    Q_UNUSED(proc);
#endif
}

void terminateProcessGroup(QProcess& proc) {
#ifdef Q_OS_UNIX
    const qint64 pid = proc.processId();
    if (pid > 0) {
        (void)::killpg(static_cast<pid_t>(pid), SIGTERM);
    }
#endif
    proc.terminate();
}

void killProcessGroup(QProcess& proc) {
#ifdef Q_OS_UNIX
    const qint64 pid = proc.processId();
    if (pid > 0) {
        (void)::killpg(static_cast<pid_t>(pid), SIGKILL);
    }
#endif
    proc.kill();
}

bool isWritableExecutableWithDir(const QString& path) {
    if (path.isEmpty() || path.startsWith(QLatin1StringView("/app/"))) {
        return false;
    }
    const QFileInfo info(path);
    const QString parentDir = info.absolutePath();
    if (parentDir.isEmpty()) {
        return false;
    }
#ifdef Q_OS_UNIX
    return ::access(QFile::encodeName(path).constData(), W_OK | R_OK | X_OK) == 0 &&
           ::access(QFile::encodeName(parentDir).constData(), W_OK | X_OK) == 0;
#else
    return info.isWritable() && QFileInfo(parentDir).isWritable();
#endif
}

QString extractMeaningfulError(const QStringList& tail, const QString& fallback) {
    for (qsizetype i = tail.size() - 1; i >= 0; --i) {
        const QString line = tail.at(i).trimmed();
        if (line.startsWith(QLatin1StringView("ERROR:"), Qt::CaseInsensitive)) {
            const QString clean = line.mid(6).trimmed();
            if (!clean.isEmpty()) {
                return clean;
            }
        }
    }
    for (qsizetype i = tail.size() - 1; i >= 0; --i) {
        const QString line = tail.at(i).trimmed();
        if (!line.isEmpty() && !line.startsWith(QLatin1StringView("WARNING:"), Qt::CaseInsensitive)) {
            return line;
        }
    }
    return fallback;
}

bool isPathInsideDir(const QString& filePath, const QString& dirPath) {
    const QString canonDir = QFileInfo(dirPath).canonicalFilePath();
    const QString canonFile = QFileInfo(filePath).canonicalFilePath();
    if (canonDir.isEmpty() || canonFile.isEmpty()) {
        return false;
    }
    if (canonDir == QLatin1StringView("/")) {
        return canonFile.startsWith('/') && canonFile.size() > 1;
    }
    return canonFile.startsWith(canonDir + '/');
}

QString detectJsRuntime() {
    if (!QStandardPaths::findExecutable(QStringLiteral("deno")).isEmpty()) {
        return QStringLiteral("deno");
    }
    if (!QStandardPaths::findExecutable(QStringLiteral("node")).isEmpty()) {
        return QStringLiteral("node");
    }
    if (!QStandardPaths::findExecutable(QStringLiteral("quickjs")).isEmpty() ||
        !QStandardPaths::findExecutable(QStringLiteral("qjs")).isEmpty()) {
        return QStringLiteral("quickjs");
    }
    return {};
}

} // namespace

Downloader::Downloader(Library* library, QObject* parent)
    : QAbstractListModel(parent), m_library(library), m_downloadDir(defaultDownloadDir()) {
    m_downloadProc.setProcessChannelMode(QProcess::SeparateChannels);
    configureProcessGroup(m_downloadProc);
    connect(&m_downloadProc, &QProcess::readyReadStandardOutput, this, &Downloader::onDownloadStdout);
    connect(&m_downloadProc, &QProcess::readyReadStandardError, this, &Downloader::onDownloadStderr);
    connect(&m_downloadProc, &QProcess::finished, this, &Downloader::onDownloadFinished);
    connect(&m_downloadProc, &QProcess::errorOccurred, this, &Downloader::onDownloadError);

    m_downloadKillTimer.setSingleShot(true);
    m_downloadKillTimer.setInterval(kDownloadKillGraceMs);
    connect(&m_downloadKillTimer, &QTimer::timeout, this, [this] {
        if (m_downloadProc.state() != QProcess::NotRunning) {
            killProcessGroup(m_downloadProc);
        }
    });

    m_versionProc.setProcessChannelMode(QProcess::SeparateChannels);
    connect(&m_versionProc, &QProcess::finished, this, [this](int exitCode, QProcess::ExitStatus exitStatus) {
        m_versionTimeoutTimer.stop();
        if (m_activeVersionProcGen != m_versionGeneration) {
            return;
        }
        QString parsed;
        if (exitStatus == QProcess::NormalExit && exitCode == 0) {
            const QString out = QString::fromUtf8(m_versionProc.readAllStandardOutput());
            const qsizetype nl = out.indexOf('\n');
            parsed = (nl >= 0 ? out.left(nl) : out).trimmed();
        }
        if (m_ytDlpVersion != parsed) {
            m_ytDlpVersion = parsed;
            emit toolsChanged();
        }
    });
    connect(&m_versionProc, &QProcess::errorOccurred, this, [this](QProcess::ProcessError err) {
        if (err == QProcess::FailedToStart) {
            m_versionTimeoutTimer.stop();
            if (m_activeVersionProcGen == m_versionGeneration && !m_ytDlpVersion.isEmpty()) {
                m_ytDlpVersion.clear();
                emit toolsChanged();
            }
        }
    });
    m_versionTimeoutTimer.setSingleShot(true);
    m_versionTimeoutTimer.setInterval(kVersionTimeoutMs);
    connect(&m_versionTimeoutTimer, &QTimer::timeout, this, [this] {
        if (m_versionProc.state() != QProcess::NotRunning) {
            m_versionProc.kill();
        }
    });

    m_updateProc.setProcessChannelMode(QProcess::MergedChannels);
    configureProcessGroup(m_updateProc);
    connect(&m_updateProc, &QProcess::readyReadStandardOutput, this, [this] {
        const QByteArray chunk = m_updateProc.readAllStandardOutput();
        if (m_updateProcOutput.size() < kMaxUpdateOutputBytes) {
            m_updateProcOutput.append(chunk.left(kMaxUpdateOutputBytes - m_updateProcOutput.size()));
        }
    });
    connect(&m_updateProc, &QProcess::finished, this, &Downloader::onUpdateProcessFinished);
    connect(&m_updateProc, &QProcess::errorOccurred, this, &Downloader::onUpdateProcessError);

    m_updateTimeoutTimer.setSingleShot(true);
    m_updateTimeoutTimer.setInterval(kUpdateProcTimeoutMs);
    connect(&m_updateTimeoutTimer, &QTimer::timeout, this, [this] {
        if (m_updateProc.state() != QProcess::NotRunning) {
            m_updateCancelled = true;
            ++m_updateGeneration;
            terminateProcessGroup(m_updateProc);
            if (!m_updateProc.waitForFinished(500)) {
                killProcessGroup(m_updateProc);
                m_updateProc.waitForFinished(1000);
            }
            finishUpdate(false, trDl("Timed out while updating yt-dlp."));
        }
    });

    m_replyTimeoutTimer.setSingleShot(true);
    connect(&m_replyTimeoutTimer, &QTimer::timeout, this, [this] {
        if (m_activeReply) {
            abortActiveReply();
            finishUpdate(false, trDl("Timed out while fetching the yt-dlp update."));
        }
    });
}

Downloader::~Downloader() { stopAndWait(); }

void Downloader::stopAndWait() {
    ++m_activeGeneration;
    ++m_updateGeneration;
    m_activeCancelled = true;
    m_updateCancelled = true;
    m_downloadKillTimer.stop();
    m_versionTimeoutTimer.stop();
    m_updateTimeoutTimer.stop();
    m_replyTimeoutTimer.stop();

    m_downloadProc.disconnect(this);
    if (m_downloadProc.state() != QProcess::NotRunning) {
        terminateProcessGroup(m_downloadProc);
        if (!m_downloadProc.waitForFinished(kDownloadKillGraceMs)) {
            killProcessGroup(m_downloadProc);
            m_downloadProc.waitForFinished(kDownloadKillGraceMs);
        }
    }

    m_versionProc.disconnect(this);
    if (m_versionProc.state() != QProcess::NotRunning) {
        m_versionProc.kill();
        m_versionProc.waitForFinished(1000);
    }

    m_updateProc.disconnect(this);
    if (m_updateProc.state() != QProcess::NotRunning) {
        terminateProcessGroup(m_updateProc);
        if (!m_updateProc.waitForFinished(1000)) {
            killProcessGroup(m_updateProc);
            m_updateProc.waitForFinished(1000);
        }
    }

    abortActiveReply();
    cleanupUpdateTempFile();
    joinInstallThread();
    joinProbeThread();
}

int Downloader::rowCount(const QModelIndex& parent) const {
    return parent.isValid() ? 0 : static_cast<int>(m_items.size());
}

QVariant Downloader::data(const QModelIndex& index, int role) const {
    if (!index.isValid() || index.row() < 0 || index.row() >= m_items.size()) {
        return {};
    }
    const QueueItem& item = m_items.at(index.row());
    switch (role) {
    case IdRole:
        return item.id;
    case UrlRole:
        return item.url;
    case VideoIdRole:
        return item.videoId;
    case TitleRole:
        return item.title.isEmpty() ? item.url : item.title;
    case QualityRole:
        return item.quality;
    case QualityLabelRole:
        return labelForQuality(item.quality);
    case TargetDirRole:
        return item.targetDir;
    case PlaylistIdRole:
        return item.playlistId;
    case StatusRole:
        return static_cast<int>(item.status);
    case StatusLabelRole:
        return labelForStatus(item.status);
    case ProgressRole:
        return item.progress;
    case SpeedRole:
        return item.speed;
    case EtaRole:
        return item.eta;
    case DetailRole:
        return item.detail;
    case FilePathRole:
        return item.filePath;
    case ImportedVideoIdRole:
        return item.importedVideoId;
    default:
        return {};
    }
}

QHash<int, QByteArray> Downloader::roleNames() const {
    return {
        {IdRole, "itemId"},
        {UrlRole, "url"},
        {VideoIdRole, "videoId"},
        {TitleRole, "title"},
        {QualityRole, "quality"},
        {QualityLabelRole, "qualityLabel"},
        {TargetDirRole, "targetDir"},
        {PlaylistIdRole, "playlistId"},
        {StatusRole, "status"},
        {StatusLabelRole, "statusLabel"},
        {ProgressRole, "progress"},
        {SpeedRole, "speed"},
        {EtaRole, "eta"},
        {DetailRole, "detail"},
        {FilePathRole, "filePath"},
        {ImportedVideoIdRole, "importedVideoId"},
    };
}

void Downloader::setDownloadDir(const QString& dir) {
    const QString cleaned = dir.trimmed().isEmpty() ? defaultDownloadDir() : QDir::cleanPath(dir.trimmed());
    if (m_downloadDir != cleaned) {
        m_downloadDir = cleaned;
        emit downloadDirChanged();
    }
}

void Downloader::setDownloadDirUrl(const QUrl& folderUrl) {
    if (!folderUrl.isLocalFile()) {
        return;
    }
    const QString local = folderUrl.toLocalFile();
    if (!local.trimmed().isEmpty()) {
        setDownloadDir(local);
    }
}

void Downloader::setQuality(const QString& quality) {
    const QString normalized = normalizeQuality(quality);
    if (m_quality != normalized) {
        m_quality = normalized;
        emit qualityChanged();
    }
}

QVariantList Downloader::qualityOptions() const {
    static const QStringList ids{QStringLiteral("best"), QStringLiteral("1080"), QStringLiteral("720"),
                                 QStringLiteral("480"), QStringLiteral("mp4")};
    QVariantList out;
    out.reserve(ids.size());
    for (const QString& qid : ids) {
        out << QVariantMap{{QStringLiteral("id"), qid}, {QStringLiteral("label"), labelForQuality(qid)}};
    }
    return out;
}

QString Downloader::defaultDownloadDirPath() const { return defaultDownloadDir(); }

QString Downloader::qualityLabel(const QString& quality) const { return labelForQuality(quality); }

void Downloader::setManagedBinDir(const QString& dir) {
    m_managedBinDirOverride = dir.trimmed().isEmpty() ? QString{} : QDir::cleanPath(dir.trimmed());
    m_toolsResolved = false;
}

void Downloader::setUpdateFetcherForTest(UpdateFetcher fetcher) {
    m_updateFetcherForTest = std::move(fetcher);
}

QString Downloader::managedBinDir() const {
    if (!m_managedBinDirOverride.isEmpty()) {
        return m_managedBinDirOverride;
    }
    const QString base = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
    if (base.isEmpty()) {
        return QDir::homePath() + QStringLiteral("/.local/share/Filmspind/bin");
    }
    return QDir::cleanPath(base + QStringLiteral("/bin"));
}

QString Downloader::managedYtDlpPath() const { return managedBinDir() + QStringLiteral("/yt-dlp"); }

qsizetype Downloader::indexOfId(int id) const {
    for (qsizetype i = 0; i < m_items.size(); ++i) {
        if (m_items.at(i).id == id) {
            return i;
        }
    }
    return -1;
}

bool Downloader::isActiveStatus(ItemStatus status) {
    return status == Queued || status == Downloading || status == Merging || status == Importing;
}

void Downloader::notifyRow(qsizetype row) {
    if (row >= 0 && row < m_items.size()) {
        const QModelIndex idx = index(static_cast<int>(row));
        emit dataChanged(idx, idx);
    }
}

void Downloader::recomputeSummary() {
    int active = 0;
    bool completed = false;
    double curProg = -1.0;
    QString summary;

    for (const QueueItem& item : m_items) {
        if (isActiveStatus(item.status)) {
            ++active;
        } else {
            completed = true;
        }
    }

    if (m_activeItemId > 0) {
        const qsizetype row = indexOfId(m_activeItemId);
        if (row >= 0) {
            const QueueItem& cur = m_items.at(row);
            curProg = cur.progress;
            QStringList parts;
            if (cur.status == Merging) {
                parts << trDl("Processing");
            } else if (cur.status == Importing) {
                parts << trDl("Importing");
            } else if (curProg >= 0.0) {
                parts << (trDl("Downloading ") + formatPercent(curProg));
            } else {
                parts << trDl("Downloading …");
            }
            if (active > 1) {
                parts << QStringLiteral("1/%1").arg(active);
            }
            if (!cur.speed.isEmpty() && cur.status == Downloading) {
                parts << cur.speed;
            }
            summary = parts.join(QStringLiteral(" · "));
        }
    } else if (active > 0) {
        summary = active == 1 ? trDl("1 download waiting") : trDl("%1 downloads waiting").arg(active);
    }

    const int curCount = static_cast<int>(m_items.size());
    const bool changed = m_lastCount != curCount || m_activeCount != active || m_hasCompleted != completed ||
                         !qFuzzyCompare(m_currentProgress + 2.0, curProg + 2.0) ||
                         m_currentSummary != summary;
    m_lastCount = curCount;
    m_activeCount = active;
    m_hasCompleted = completed;
    m_currentProgress = curProg;
    m_currentSummary = summary;
    if (changed) {
        emit queueChanged();
    }
}

void Downloader::resolveToolsSync() {
    const QString managed = managedYtDlpPath();
    const QFileInfo managedInfo(managed);
    QString path;
    bool managedActive = false;

    if (managedInfo.isFile() && managedInfo.isExecutable()) {
        path = managedInfo.absoluteFilePath();
        managedActive = true;
    } else {
        const QString found = QStandardPaths::findExecutable(QStringLiteral("yt-dlp"));
        if (!found.isEmpty()) {
            path = found;
        }
    }

    const bool avail = !path.isEmpty();
    const bool writable = avail && isWritableExecutableWithDir(path);
    const bool ffmpeg = !QStandardPaths::findExecutable(QStringLiteral("ffmpeg")).isEmpty();
    const QString runtime = detectJsRuntime();

    const bool pathChanged = (m_ytDlpPath != path);
    const bool changed = !m_toolsResolved || pathChanged || m_ytDlpAvailable != avail ||
                         m_ytDlpManaged != managedActive || m_ytDlpWritable != writable ||
                         m_ffmpegAvailable != ffmpeg || m_jsRuntime != runtime;

    const bool clearVersion = (!avail || pathChanged) && !m_ytDlpVersion.isEmpty();
    m_toolsResolved = true;
    m_ytDlpAvailable = avail;
    m_ytDlpManaged = managedActive;
    m_ytDlpWritable = writable;
    m_ytDlpPath = path;
    m_ffmpegAvailable = ffmpeg;
    m_jsRuntime = runtime;
    if (!avail || pathChanged) {
        m_ytDlpVersion.clear();
    }
    if (changed || clearVersion) {
        emit toolsChanged();
    }
}

void Downloader::retranslate() {
    // Force QML to re-read translated labels (quality options, status text, summary).
    emit toolsChanged();
    emit queueChanged();
    emit updateChanged();
}

void Downloader::refreshTools() {
    ++m_versionGeneration;
    resolveToolsSync();
    if (!m_ytDlpAvailable) {
        return;
    }
    if (m_versionProc.state() != QProcess::NotRunning) {
        m_versionTimeoutTimer.stop();
        m_versionProc.kill();
        m_versionProc.waitForFinished(500);
    }
    m_activeVersionProcGen = m_versionGeneration;
    m_versionTimeoutTimer.start();
    m_versionProc.start(m_ytDlpPath, {QStringLiteral("--version")});
}

QVariantMap Downloader::enqueue(const QString& url, const QString& quality, const QString& targetDir,
                                qint64 playlistId) {
    const auto parsed = parseYouTubeUrl(url);
    if (!parsed) {
        return {{QStringLiteral("ok"), false},
                {QStringLiteral("kind"), QStringLiteral("error")},
                {QStringLiteral("message"), parsed.error()},
                {QStringLiteral("id"), 0}};
    }

    // Doppeltes Einreihen in der aktiven Warteschlange verhindern
    if (const auto it = std::ranges::find_if(m_items,
                                             [&](const QueueItem& existing) {
                                                 return existing.videoId == parsed->videoId &&
                                                        isActiveStatus(existing.status);
                                             });
        it != m_items.end()) {
        return {{QStringLiteral("ok"), false},
                {QStringLiteral("kind"), QStringLiteral("warning")},
                {QStringLiteral("message"), trDl("This video is already in the queue.")},
                {QStringLiteral("id"), it->id}};
    }

    if (!m_library || !m_library->isOpen()) {
        return {{QStringLiteral("ok"), false},
                {QStringLiteral("kind"), QStringLiteral("error")},
                {QStringLiteral("message"), trDl("No library open.")},
                {QStringLiteral("id"), 0}};
    }

    // Vorab-Duplikaterkennung über gespeicherte video_id
    const QString existingTitle = m_library->titleForVideoId(parsed->videoId);
    if (!existingTitle.isEmpty()) {
        const QString msg = trDl("Already in the library: ") + existingTitle;
        if (const auto it = std::ranges::find_if(m_items,
                                                 [&](const QueueItem& existing) {
                                                     return existing.videoId == parsed->videoId &&
                                                            existing.status == Duplicate;
                                                 });
            it != m_items.end()) {
            return {{QStringLiteral("ok"), false},
                    {QStringLiteral("kind"), QStringLiteral("warning")},
                    {QStringLiteral("message"), msg},
                    {QStringLiteral("id"), it->id}};
        }
        QueueItem dup;
        dup.id = m_nextId++;
        dup.url = parsed->canonicalUrl;
        dup.videoId = parsed->videoId;
        dup.title = existingTitle;
        dup.quality = normalizeQuality(quality.isEmpty() ? m_quality : quality);
        dup.targetDir = targetDir.trimmed().isEmpty() ? m_downloadDir : QDir::cleanPath(targetDir.trimmed());
        dup.playlistId = playlistId;
        dup.status = Duplicate;
        dup.detail = trDl("Already present in the library");
        const int row = static_cast<int>(m_items.size());
        beginInsertRows({}, row, row);
        m_items.append(std::move(dup));
        endInsertRows();
        recomputeSummary();
        return {{QStringLiteral("ok"), false},
                {QStringLiteral("kind"), QStringLiteral("warning")},
                {QStringLiteral("message"), msg},
                {QStringLiteral("id"), m_items.last().id}};
    }

    if (!m_toolsResolved) {
        resolveToolsSync();
    }
    if (!m_ytDlpAvailable) {
        resolveToolsSync();
    }
    if (!m_ytDlpAvailable) {
        return {{QStringLiteral("ok"), false},
                {QStringLiteral("kind"), QStringLiteral("error")},
                {QStringLiteral("message"), trDl("yt-dlp was not found. Please click “Get yt-dlp” above.")},
                {QStringLiteral("id"), 0}};
    }
    if (m_updating) {
        return {{QStringLiteral("ok"), false},
                {QStringLiteral("kind"), QStringLiteral("warning")},
                {QStringLiteral("message"), trDl("Please wait until the yt-dlp update has finished.")},
                {QStringLiteral("id"), 0}};
    }
    if (QStandardPaths::findExecutable(QStringLiteral("ffprobe")).isEmpty()) {
        return {{QStringLiteral("ok"), false},
                {QStringLiteral("kind"), QStringLiteral("error")},
                {QStringLiteral("message"), trDl("ffprobe was not found. Please install ffmpeg.")},
                {QStringLiteral("id"), 0}};
    }

    const QString destDir =
        targetDir.trimmed().isEmpty() ? m_downloadDir : QDir::cleanPath(targetDir.trimmed());
    if (destDir.isEmpty()) {
        return {{QStringLiteral("ok"), false},
                {QStringLiteral("kind"), QStringLiteral("error")},
                {QStringLiteral("message"), trDl("No valid target folder set.")},
                {QStringLiteral("id"), 0}};
    }
    const QFileInfo dirInfo(destDir);
    if (dirInfo.exists() && !dirInfo.isDir()) {
        return {{QStringLiteral("ok"), false},
                {QStringLiteral("kind"), QStringLiteral("error")},
                {QStringLiteral("message"), trDl("Target path is not a folder: ") + destDir},
                {QStringLiteral("id"), 0}};
    }
    if (!dirInfo.exists() && !QDir().mkpath(destDir)) {
        return {{QStringLiteral("ok"), false},
                {QStringLiteral("kind"), QStringLiteral("error")},
                {QStringLiteral("message"), trDl("Could not create target folder: ") + destDir},
                {QStringLiteral("id"), 0}};
    }

    QueueItem item;
    item.id = m_nextId++;
    item.url = parsed->canonicalUrl;
    item.videoId = parsed->videoId;
    item.title = QStringLiteral("YouTube-Video [") + parsed->videoId + ']';
    item.quality = normalizeQuality(quality.isEmpty() ? m_quality : quality);
    item.targetDir = QFileInfo(destDir).absoluteFilePath();
    item.playlistId = playlistId;
    item.status = Queued;
    item.detail = trDl("Waiting in queue");

    const int insertedId = item.id;
    const int row = static_cast<int>(m_items.size());
    beginInsertRows({}, row, row);
    m_items.append(std::move(item));
    endInsertRows();
    recomputeSummary();

    startNext();

    return {{QStringLiteral("ok"), true},
            {QStringLiteral("kind"), QStringLiteral("info")},
            {QStringLiteral("message"), trDl("Added to queue")},
            {QStringLiteral("id"), insertedId}};
}

void Downloader::cancelItem(int id) {
    const qsizetype row = indexOfId(id);
    if (row < 0) {
        return;
    }
    QueueItem& item = m_items[row];
    if (item.status == Queued) {
        item.status = Cancelled;
        item.progress = -1.0;
        item.speed.clear();
        item.eta.clear();
        item.detail = trDl("Cancelled");
        notifyRow(row);
        recomputeSummary();
        return;
    }
    if (item.id == m_activeItemId &&
        (item.status == Downloading || item.status == Merging || item.status == Importing)) {
        m_activeCancelled = true;
        item.detail = trDl("Cancelling …");
        notifyRow(row);
        if (m_downloadProc.state() != QProcess::NotRunning) {
            terminateProcessGroup(m_downloadProc);
            m_downloadKillTimer.start();
        } else if (m_probeThread.joinable()) {
            m_probeThread.request_stop();
        }
    }
}

void Downloader::removeItem(int id) {
    const qsizetype row = indexOfId(id);
    if (row < 0 || isActiveStatus(m_items.at(row).status)) {
        return;
    }
    const int iRow = static_cast<int>(row);
    beginRemoveRows({}, iRow, iRow);
    m_items.removeAt(row);
    endRemoveRows();
    recomputeSummary();
}

void Downloader::retryItem(int id) {
    const qsizetype row = indexOfId(id);
    if (row < 0) {
        return;
    }
    QueueItem& item = m_items[row];
    if (item.status != Failed && item.status != Cancelled) {
        return;
    }
    if (m_updating) {
        return;
    }
    if (std::ranges::any_of(m_items, [&](const QueueItem& existing) {
            return existing.id != item.id && existing.videoId == item.videoId &&
                   isActiveStatus(existing.status);
        })) {
        return;
    }
    if (m_library && m_library->isOpen()) {
        const QString existingTitle = m_library->titleForVideoId(item.videoId);
        if (!existingTitle.isEmpty()) {
            item.status = Duplicate;
            item.title = existingTitle;
            item.detail = trDl("Already present in the library");
            notifyRow(row);
            recomputeSummary();
            return;
        }
    }
    item.status = Queued;
    item.progress = -1.0;
    item.speed.clear();
    item.eta.clear();
    item.filePath.clear();
    item.importedVideoId = 0;
    item.detail = trDl("Waiting in queue");
    notifyRow(row);
    recomputeSummary();
    startNext();
}

void Downloader::cancelAll() {
    for (qsizetype i = 0; i < m_items.size(); ++i) {
        if (m_items.at(i).status == Queued) {
            m_items[i].status = Cancelled;
            m_items[i].progress = -1.0;
            m_items[i].detail = trDl("Cancelled");
            notifyRow(i);
        }
    }
    if (m_activeItemId > 0) {
        cancelItem(m_activeItemId);
    } else {
        recomputeSummary();
    }
}

void Downloader::clearFinished() {
    bool removedAny = false;
    for (qsizetype i = m_items.size() - 1; i >= 0; --i) {
        if (!isActiveStatus(m_items.at(i).status)) {
            const int iRow = static_cast<int>(i);
            beginRemoveRows({}, iRow, iRow);
            m_items.removeAt(i);
            endRemoveRows();
            removedAny = true;
        }
    }
    if (removedAny) {
        recomputeSummary();
    }
}

void Downloader::startNext() {
    while (m_activeItemId == 0 && !m_updating) {
        qsizetype nextRow = -1;
        for (qsizetype i = 0; i < m_items.size(); ++i) {
            if (m_items.at(i).status == Queued) {
                nextRow = i;
                break;
            }
        }
        if (nextRow < 0) {
            recomputeSummary();
            return;
        }

        resolveToolsSync();
        QueueItem& item = m_items[nextRow];
        if (!m_library || !m_library->isOpen()) {
            item.status = Failed;
            item.detail = trDl("Library is no longer open.");
            const int id = item.id;
            const QString title = item.title;
            const QString msg = item.detail;
            notifyRow(nextRow);
            recomputeSummary();
            emit downloadFinished(id, title, false, msg);
            continue;
        }
        const QString existingTitle = m_library->titleForVideoId(item.videoId);
        if (!existingTitle.isEmpty()) {
            item.status = Duplicate;
            item.title = existingTitle;
            item.progress = 1.0;
            item.detail = trDl("Already present in the library");
            const int id = item.id;
            const QString title = item.title;
            const QString msg = item.detail;
            notifyRow(nextRow);
            recomputeSummary();
            emit downloadFinished(id, title, false, msg);
            continue;
        }
        if (!m_ytDlpAvailable) {
            item.status = Failed;
            item.detail = trDl("yt-dlp is not available.");
            const int id = item.id;
            const QString title = item.title;
            const QString msg = item.detail;
            notifyRow(nextRow);
            recomputeSummary();
            emit downloadFinished(id, title, false, msg);
            continue;
        }
        if (QStandardPaths::findExecutable(QStringLiteral("ffprobe")).isEmpty()) {
            item.status = Failed;
            item.detail = trDl("ffprobe was not found. Please install ffmpeg.");
            const int id = item.id;
            const QString title = item.title;
            const QString msg = item.detail;
            notifyRow(nextRow);
            recomputeSummary();
            emit downloadFinished(id, title, false, msg);
            continue;
        }
        if (!QDir().mkpath(item.targetDir)) {
            item.status = Failed;
            item.detail = trDl("Could not create target folder.");
            const int id = item.id;
            const QString title = item.title;
            const QString msg = item.detail;
            notifyRow(nextRow);
            recomputeSummary();
            emit downloadFinished(id, title, false, msg);
            continue;
        }

        joinProbeThread();
        m_activeItemId = item.id;
        m_activeCancelled = false;
        ++m_activeGeneration;
        m_stdoutBuf.clear();
        m_stderrBuf.clear();
        m_stderrTail.clear();
        m_activeOutputFile.clear();

        item.status = Downloading;
        item.progress = -1.0;
        item.speed.clear();
        item.eta.clear();
        item.detail = trDl("Starting yt-dlp …");
        notifyRow(nextRow);
        recomputeSummary();

        QStringList args{
            QStringLiteral("--no-playlist"),
            QStringLiteral("--no-simulate"),
            QStringLiteral("--no-quiet"),
            QStringLiteral("--newline"),
            QStringLiteral("--progress"),
            QStringLiteral("--no-color"),
            QStringLiteral("--no-update"),
            QStringLiteral("--write-info-json"),
            QStringLiteral("--write-thumbnail"),
            QStringLiteral("--no-write-playlist-metafiles"),
            QStringLiteral("--windows-filenames"),
            QStringLiteral("--trim-filenames"),
            QStringLiteral("180"),
            QStringLiteral("--paths"),
            item.targetDir,
            QStringLiteral("-o"),
            QStringLiteral("%(title).140s [%(id)s].%(ext)s"),
            QStringLiteral("--progress-template"),
            QStringLiteral("download:FILMSPIND_PROG:%(progress._percent_str)s|"
                           "%(progress.downloaded_bytes)s|%(progress.total_bytes)s|"
                           "%(progress.total_bytes_estimate)s|%(progress._speed_str)s|"
                           "%(progress._eta_str)s|%(info.title)s"),
            QStringLiteral("--print"),
            QStringLiteral("after_move:FILMSPIND_FILE:%(filepath)s"),
            QStringLiteral("-f"),
            formatSpecForQuality(item.quality),
        };
        if (item.quality == QLatin1StringView("mp4")) {
            args << QStringLiteral("--merge-output-format") << QStringLiteral("mp4");
        }
        if (m_jsRuntime == QLatin1StringView("node") || m_jsRuntime == QLatin1StringView("quickjs")) {
            args << QStringLiteral("--js-runtimes") << m_jsRuntime;
        }
        args << QStringLiteral("--") << item.url;

        m_downloadProc.setWorkingDirectory(item.targetDir);
        m_downloadProc.start(m_ytDlpPath, args);
        return;
    }
}

void Downloader::onDownloadStdout() {
    m_stdoutBuf.append(m_downloadProc.readAllStandardOutput());
    m_stdoutBuf.replace('\r', '\n');
    while (true) {
        const qsizetype nl = m_stdoutBuf.indexOf('\n');
        if (nl < 0) {
            break;
        }
        const QString line = QString::fromUtf8(m_stdoutBuf.left(nl));
        m_stdoutBuf.remove(0, nl + 1);
        handleStdoutLine(line);
    }
    if (m_stdoutBuf.size() > kMaxLineBufferBytes) {
        m_stdoutBuf.remove(0, m_stdoutBuf.size() - kMaxLineBufferBytes);
    }
}

void Downloader::onDownloadStderr() {
    m_stderrBuf.append(m_downloadProc.readAllStandardError());
    m_stderrBuf.replace('\r', '\n');
    while (true) {
        const qsizetype nl = m_stderrBuf.indexOf('\n');
        if (nl < 0) {
            break;
        }
        const QString raw = QString::fromUtf8(m_stderrBuf.left(nl));
        m_stderrBuf.remove(0, nl + 1);
        const QString clean = stripAnsiAndControl(raw).left(kMaxStderrLineChars);
        if (!clean.isEmpty()) {
            if (clean.contains(QLatin1StringView("[Merger]")) ||
                clean.contains(QLatin1StringView("[Fixup")) ||
                clean.contains(QLatin1StringView("Merging formats"))) {
                const qsizetype row = indexOfId(m_activeItemId);
                if (row >= 0 && !m_activeCancelled) {
                    m_items[row].status = Merging;
                    m_items[row].progress = -1.0;
                    m_items[row].detail = trDl("Merging video & audio …");
                    notifyRow(row);
                    recomputeSummary();
                }
            }
            m_stderrTail.append(clean);
            while (m_stderrTail.size() > kMaxStderrTailLines) {
                m_stderrTail.removeFirst();
            }
        }
    }
    if (m_stderrBuf.size() > kMaxLineBufferBytes) {
        m_stderrBuf.remove(0, m_stderrBuf.size() - kMaxLineBufferBytes);
    }
}

void Downloader::handleStdoutLine(const QString& line) {
    QString raw = line;
    while (raw.endsWith('\r') || raw.endsWith('\n')) {
        raw.chop(1);
    }
    const QString trimmed = raw.trimmed();
    if (trimmed.isEmpty()) {
        return;
    }
    constexpr QLatin1StringView kFilePrefix("FILMSPIND_FILE:");
    if (raw.startsWith(kFilePrefix)) {
        m_activeOutputFile = raw.mid(kFilePrefix.size());
        return;
    }
    const qsizetype row = indexOfId(m_activeItemId);
    if (row < 0 || m_activeCancelled) {
        return;
    }
    if (const auto sample = parseProgressLine(trimmed)) {
        QueueItem& item = m_items[row];
        item.status = Downloading;
        if (sample->progress >= 0.0) {
            item.progress = sample->progress;
        }
        if (!sample->speed.isEmpty()) {
            item.speed = sample->speed;
        }
        if (!sample->eta.isEmpty()) {
            item.eta = sample->eta;
        }
        if (!sample->title.isEmpty()) {
            item.title = sample->title;
        }
        QStringList parts;
        if (item.progress >= 0.0) {
            parts << formatPercent(item.progress);
        }
        if (!item.speed.isEmpty()) {
            parts << item.speed;
        }
        if (!item.eta.isEmpty()) {
            parts << (QStringLiteral("ETA ") + item.eta);
        }
        item.detail = parts.isEmpty() ? trDl("Downloading …") : parts.join(QStringLiteral(" · "));
        notifyRow(row);
        recomputeSummary();
        return;
    }
    if (trimmed.contains(QLatin1StringView("[Merger]")) || trimmed.contains(QLatin1StringView("[Fixup")) ||
        trimmed.contains(QLatin1StringView("Merging formats"))) {
        QueueItem& item = m_items[row];
        item.status = Merging;
        item.progress = -1.0;
        item.detail = trDl("Merging video & audio …");
        notifyRow(row);
        recomputeSummary();
    }
}

void Downloader::onDownloadError(QProcess::ProcessError procError) {
    if (procError != QProcess::FailedToStart) {
        return;
    }
    m_downloadKillTimer.stop();
    const qsizetype row = indexOfId(m_activeItemId);
    m_activeItemId = 0;
    if (row >= 0) {
        m_items[row].status = Failed;
        m_items[row].progress = -1.0;
        m_items[row].detail = trDl("Could not start yt-dlp.");
        const int id = m_items[row].id;
        const QString title = m_items[row].title;
        notifyRow(row);
        recomputeSummary();
        emit downloadFinished(id, title, false, m_items[row].detail);
    } else {
        recomputeSummary();
    }
    startNext();
}

void Downloader::onDownloadFinished(int exitCode, QProcess::ExitStatus exitStatus) {
    m_downloadKillTimer.stop();
    onDownloadStdout();
    onDownloadStderr();
    if (!m_stdoutBuf.trimmed().isEmpty()) {
        handleStdoutLine(QString::fromUtf8(m_stdoutBuf));
        m_stdoutBuf.clear();
    }
    if (!m_stderrBuf.trimmed().isEmpty()) {
        const QString tail = stripAnsiAndControl(QString::fromUtf8(m_stderrBuf)).left(kMaxStderrLineChars);
        if (!tail.isEmpty()) {
            m_stderrTail.append(tail);
        }
        m_stderrBuf.clear();
    }

    const qsizetype row = indexOfId(m_activeItemId);
    if (row < 0) {
        m_activeItemId = 0;
        recomputeSummary();
        startNext();
        return;
    }

    QueueItem& item = m_items[row];
    if (m_activeCancelled) {
        item.status = Cancelled;
        item.progress = -1.0;
        item.speed.clear();
        item.eta.clear();
        item.detail = trDl("Cancelled");
        m_activeItemId = 0;
        notifyRow(row);
        recomputeSummary();
        startNext();
        return;
    }

    if (exitStatus != QProcess::NormalExit || exitCode != 0) {
        item.status = Failed;
        item.progress = -1.0;
        item.speed.clear();
        item.eta.clear();
        item.detail =
            extractMeaningfulError(m_stderrTail, trDl("Download failed (exit code %1).").arg(exitCode));
        const int id = item.id;
        const QString title = item.title;
        const QString msg = item.detail;
        m_activeItemId = 0;
        notifyRow(row);
        recomputeSummary();
        emit downloadFinished(id, title, false, msg);
        startNext();
        return;
    }

    const QString outFile =
        m_activeOutputFile.isEmpty() ? QString{} : QDir(item.targetDir).absoluteFilePath(m_activeOutputFile);
    if (outFile.isEmpty() || !QFileInfo(outFile).isFile() || !isPathInsideDir(outFile, item.targetDir)) {
        item.status = Failed;
        item.progress = -1.0;
        item.detail = trDl("Downloaded file could not be found in the target folder.");
        const int id = item.id;
        const QString title = item.title;
        const QString msg = item.detail;
        m_activeItemId = 0;
        notifyRow(row);
        recomputeSummary();
        emit downloadFinished(id, title, false, msg);
        startNext();
        return;
    }

    item.filePath = QFileInfo(outFile).absoluteFilePath();
    item.status = Importing;
    item.progress = -1.0;
    item.speed.clear();
    item.eta.clear();
    item.detail = trDl("Importing into the library …");
    notifyRow(row);
    recomputeSummary();

    startProbeForActive(item.filePath);
}

void Downloader::startProbeForActive(const QString& filePath) {
    joinProbeThread();
    const qsizetype row = indexOfId(m_activeItemId);
    if (row < 0) {
        m_activeItemId = 0;
        startNext();
        return;
    }
    const std::uint64_t generation = m_activeGeneration;
    const int itemId = m_items.at(row).id;
    const QHash<QString, QString> hashes =
        (m_library && m_library->isOpen()) ? m_library->knownHashes() : QHash<QString, QString>{};

    m_probeThread = std::jthread([this, generation, itemId, filePath, hashes](std::stop_token stop) {
        auto probed = probe(filePath, stop);
        bool oldMissing = false;
        if (probed) {
            const auto it = hashes.constFind(probed->hash);
            if (it != hashes.constEnd() && it.value() != probed->path) {
                oldMissing = !QFileInfo(it.value()).isFile() && !isLikelyUnmountedRemovable(it.value());
            }
        }
        const bool cancelled =
            stop.stop_requested() || (!probed && probed.error().kind == ProbeErrorKind::Cancelled);
        QMetaObject::invokeMethod(
            this,
            [this, generation, itemId, cancelled, oldMissing, probed = std::move(probed)]() mutable {
                if (generation != m_activeGeneration || itemId != m_activeItemId) {
                    return;
                }
                const qsizetype curRow = indexOfId(itemId);
                m_activeItemId = 0;
                if (curRow < 0) {
                    recomputeSummary();
                    startNext();
                    return;
                }
                QueueItem& cur = m_items[curRow];
                if (cancelled || m_activeCancelled) {
                    cur.status = Cancelled;
                    cur.progress = -1.0;
                    cur.detail = trDl("Cancelled");
                    notifyRow(curRow);
                    recomputeSummary();
                    startNext();
                    return;
                }
                if (!probed) {
                    cur.status = Failed;
                    cur.progress = -1.0;
                    cur.detail = probed.error().message;
                    const QString title = cur.title;
                    const QString msg = cur.detail;
                    notifyRow(curRow);
                    recomputeSummary();
                    emit downloadFinished(itemId, title, false, msg);
                    startNext();
                    return;
                }
                Media media = std::move(*probed);
                if (media.videoId.isEmpty()) {
                    media.videoId = cur.videoId;
                }
                if (media.sourceUrl.isEmpty()) {
                    media.sourceUrl = cur.url;
                }
                if (!media.title.trimmed().isEmpty()) {
                    cur.title = media.title;
                }
                if (!m_library || !m_library->isOpen()) {
                    cur.status = Failed;
                    cur.detail = trDl("Library is no longer open.");
                    notifyRow(curRow);
                    recomputeSummary();
                    startNext();
                    return;
                }
                const Library::SingleImportResult imported =
                    m_library->importProbedMedia(media, cur.playlistId, oldMissing);
                cur.progress = 1.0;
                cur.importedVideoId = imported.videoId;
                cur.detail = imported.message;
                bool added = false;
                switch (imported.outcome) {
                case Library::SingleImportResult::Outcome::Added:
                    cur.status = Done;
                    added = true;
                    break;
                case Library::SingleImportResult::Outcome::Moved:
                    cur.status = Done;
                    break;
                case Library::SingleImportResult::Outcome::Duplicate:
                    cur.status = Duplicate;
                    break;
                case Library::SingleImportResult::Outcome::Error:
                    cur.status = Failed;
                    cur.progress = -1.0;
                    break;
                }
                const QString title = cur.title;
                const QString msg = cur.detail;
                notifyRow(curRow);
                recomputeSummary();
                emit downloadFinished(itemId, title, added, msg);
                startNext();
            },
            Qt::QueuedConnection);
    });
}

void Downloader::joinProbeThread() {
    if (m_probeThread.joinable()) {
        m_probeThread.request_stop();
        m_probeThread.join();
    }
}

void Downloader::joinInstallThread() {
    if (m_installThread.joinable()) {
        m_installThread.request_stop();
        m_installThread.join();
    }
}

// --- Reine statische Hilfsfunktionen (Implementierung in yt_dlp_util) ---

std::expected<ParsedYouTubeUrl, QString> Downloader::parseYouTubeUrl(const QString& raw) {
    return YtDlpUtil::parseYouTubeUrl(raw);
}

QString Downloader::normalizeQuality(const QString& quality) { return YtDlpUtil::normalizeQuality(quality); }

QString Downloader::formatSpecForQuality(const QString& quality) {
    return YtDlpUtil::formatSpecForQuality(quality);
}

QString Downloader::labelForQuality(const QString& quality) { return YtDlpUtil::labelForQuality(quality); }

QString Downloader::labelForStatus(ItemStatus status) {
    return YtDlpUtil::labelForStatus(static_cast<int>(status));
}

QString Downloader::defaultDownloadDir() { return YtDlpUtil::defaultDownloadDir(); }

std::optional<DownloadProgressSample> Downloader::parseProgressLine(const QString& line) {
    return YtDlpUtil::parseProgressLine(line);
}

std::optional<QString> Downloader::parseSha256Sums(const QByteArray& content, const QString& fileName) {
    return YtDlpUtil::parseSha256Sums(content, fileName);
}

bool Downloader::isAllowedUpdateUrl(const QUrl& url) { return YtDlpUtil::isAllowedUpdateUrl(url); }

std::optional<QString> Downloader::parseReleaseTagFromLocation(const QUrl& location) {
    return YtDlpUtil::parseReleaseTagFromLocation(location);
}

bool Downloader::isPackageManagerMessage(const QString& output) {
    return YtDlpUtil::isPackageManagerMessage(output);
}

std::expected<QString, QString> Downloader::installVerifiedBinary(const QString& tempFile,
                                                                  const QString& destFile,
                                                                  const QString& expectedSha256,
                                                                  bool verifyExecutable,
                                                                  std::stop_token stop) {
    return YtDlpUtil::installVerifiedBinary(tempFile, destFile, expectedSha256, verifyExecutable, stop);
}
