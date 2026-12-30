#include "app_i18n.hpp"
#include "library.hpp"
#include "media.hpp"

#include <QClipboard>
#include <QDesktopServices>
#include <QDir>
#include <QFileInfo>
#include <QGuiApplication>
#include <QSaveFile>
#include <QUrl>
#include <utility>

namespace {

QString trLib(const char* source) { return AppI18n::tr(source); }

} // namespace

bool Library::exportTo(const QUrl& file) {
    const QString path = file.isLocalFile() ? file.toLocalFile() : file.toString();
    if (path.isEmpty()) {
        return false;
    }
    const QFileInfo info(path);
    auto allRows = m_db.queryVideos(m_filter);
    if (!allRows) {
        emit error(trLib("Could not load videos for export: ") + allRows.error());
        return false;
    }
    const QList<QVariantMap>& exportRows = *allRows;
    const auto bytes = serialize(exportRows, info.suffix());
    if (!bytes) {
        emit error(bytes.error());
        return false;
    }
    QSaveFile out(path);
    if (!out.open(QIODevice::WriteOnly) || out.write(*bytes) != bytes->size() || !out.commit()) {
        emit error(trLib("Export failed: ") + path + " (" + out.errorString() + ")");
        return false;
    }
    setStatus(trLib("Exported: %1 %2 → %3")
                  .arg(exportRows.size())
                  .arg(exportRows.size() == 1 ? trLib("entry") : trLib("entries"))
                  .arg(info.fileName()));
    return true;
}

void Library::play(qint64 id, const QString& path) {
    if (path.isEmpty()) {
        emit error(trLib("No file path available."));
        return;
    }
    if (!QFileInfo(path).isFile()) {
        if (id > 0 && !isLikelyUnmountedRemovable(path)) {
            updateFileMissing(id, true);
        }
        emit error(trLib("File not found: ") + path);
        return;
    }
    const QUrl url = QUrl::fromLocalFile(path);
    bool opened = false;
#ifdef FILMSPIND_ENABLE_TEST_HOOKS
    if (m_openUrlHandlerForTest) {
        opened = m_openUrlHandlerForTest(url);
    } else
#endif
    {
        opened = QDesktopServices::openUrl(url);
    }
    if (!opened) {
        emit error(trLib("Could not open: ") + path);
        return;
    }
    if (id > 0) {
        updateFileMissing(id, false);
        const auto row = m_db.videoById(id);
        if (row && row->value("watched").toInt() == 0) {
            setWatched(id, true);
        }
    }
}

#ifdef FILMSPIND_ENABLE_TEST_HOOKS
void Library::setOpenUrlHandlerForTest(std::function<bool(const QUrl&)> handler) {
    m_openUrlHandlerForTest = std::move(handler);
}
#endif

void Library::openSourceUrl(const QString& rawUrl) {
    const QString trimmed = rawUrl.trimmed();
    if (trimmed.isEmpty() || trimmed.size() > 2048) {
        emit error(trLib("Invalid or unsafe source URL."));
        return;
    }
    const QUrl url(trimmed, QUrl::StrictMode);
    if (!url.isValid() || url.scheme() != QLatin1StringView("https") || url.host().isEmpty() ||
        !url.userInfo().isEmpty() || (url.port() != -1 && url.port() != 443)) {
        emit error(trLib("Invalid or unsafe source URL."));
        return;
    }
    if (!QDesktopServices::openUrl(url)) {
        emit error(trLib("Could not open link in browser."));
    }
}

void Library::revealInFileManager(const QString& path) {
    if (path.isEmpty() || path == QLatin1StringView(":memory:")) {
        return;
    }
    const QFileInfo info(path);
    const QString dir = info.isDir() ? info.absoluteFilePath() : info.absolutePath();
    if (!QFileInfo::exists(dir)) {
        emit error(trLib("Folder not found: ") + dir);
        return;
    }
    if (!QDesktopServices::openUrl(QUrl::fromLocalFile(dir))) {
        emit error(trLib("Could not open folder: ") + dir);
    }
}

void Library::copyToClipboard(const QString& text) {
    if (QClipboard* clipboard = QGuiApplication::clipboard()) {
        clipboard->setText(text);
        setStatus(trLib("Copied to clipboard."));
    }
}

QString Library::thumbnailUrl(const QString& hash, const QString& videoPath, double duration) {
    const QString url = m_thumbnails.request(hash, videoPath, duration);
    if (url.isEmpty()) {
        return {};
    }
    const std::uint64_t hashEpoch = m_hashThumbEpochs.value(hash, 0);
    if (m_thumbnailEpoch == 0 && hashEpoch == 0) {
        return url;
    }
    QUrl parsed(url);
    parsed.setQuery(QString("v=%1-%2").arg(m_thumbnailEpoch).arg(hashEpoch));
    return parsed.toString();
}

void Library::clearThumbnailCache() {
    m_thumbNotifyTimer.stop();
    m_thumbnails.clear();
    m_hashThumbEpochs.clear();
    ++m_thumbnailEpoch;
    ++m_thumbnailRevision;
    emit thumbnailsChanged();
    setStatus(trLib("Thumbnail cache cleared."));
}

QVariantMap Library::thumbnailCacheInfo() const {
    const auto st = m_thumbnails.stats();
    return QVariantMap{
        {QStringLiteral("count"), st.count},
        {QStringLiteral("bytes"), st.bytes},
        {QStringLiteral("path"), m_thumbnails.cacheDir()},
    };
}

QString Library::prettyPath(const QString& path) const {
    if (path.isEmpty()) {
        return {};
    }
    const QString home = QDir::cleanPath(QDir::homePath());
    const QString clean = QDir::cleanPath(path);
    if (!home.isEmpty() && home != QLatin1StringView("/")) {
        if (clean == home) {
            return QStringLiteral("~");
        }
        if (clean.startsWith(home + '/')) {
            return QStringLiteral("~") + clean.mid(home.size());
        }
    }
    return path;
}

QUrl Library::firstDirectoryUrl(const QList<QUrl>& urls) const {
    for (const QUrl& url : urls) {
        if (!url.isLocalFile()) {
            continue;
        }
        const QFileInfo info(url.toLocalFile());
        if (info.exists() && info.isDir()) {
            return url;
        }
    }
    return {};
}
