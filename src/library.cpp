#include "library.hpp"
#include "app_i18n.hpp"

#include "media.hpp"

#include <QDir>
#include <QFileInfo>
#include <QLocale>
#include <QStandardPaths>
#include <algorithm>
#include <array>
#include <cmath>

namespace {

QString trLib(const char* source) { return AppI18n::tr(source); }

constexpr int kMaxDisplayedFailures = 8;
constexpr int kThumbCoalesceMs = 40;

bool hasParsedTags(const QString& rawTags) {
    const QStringList parts = rawTags.split(',', Qt::SkipEmptyParts);
    return std::ranges::any_of(parts, [](const QString& part) { return !normalizeKey(part).isEmpty(); });
}

QString formatStatsLine(const LibraryStats& stats) {
    const QLocale loc = AppI18n::isGerman() ? QLocale(QLocale::German) : QLocale(QLocale::English);
    const QString countLabel = (stats.count == 1) ? trLib("1 video") : trLib("%1 videos").arg(stats.count);
    const double safeDuration =
        (std::isfinite(stats.totalDuration) && stats.totalDuration > 0.0) ? stats.totalDuration : 0.0;
    const QString hours = loc.toString(safeDuration / 3600.0, 'f', 1);

    static constexpr std::array<const char*, 5> kUnits{"B", "KiB", "MiB", "GiB", "TiB"};
    double scaled = static_cast<double>(std::max<qint64>(0, stats.totalSize));
    std::size_t unitIdx = 0;
    while (scaled >= 1024.0 && unitIdx + 1 < kUnits.size()) {
        scaled /= 1024.0;
        ++unitIdx;
    }
    const QString sizeText =
        (unitIdx == 0)
            ? QString("%1 B").arg(std::llround(scaled))
            : (loc.toString(scaled, 'f', unitIdx >= 3 ? 2 : 1) + ' ' + QLatin1StringView(kUnits[unitIdx]));
    return QString("%1 · %2 h · %3").arg(countLabel, hours, sizeText);
}

QString formatFailureSummary(const QList<ImportFailure>& failures, int dbErrors) {
    QStringList lines;
    if (!failures.isEmpty()) {
        lines << (failures.size() == 1 ? trLib("1 file could not be read:")
                                       : trLib("%1 files could not be read:").arg(failures.size()));
        const int limit = std::min(static_cast<int>(failures.size()), kMaxDisplayedFailures);
        for (int i = 0; i < limit; ++i) {
            lines << "• " + failures[i].reason;
        }
        if (failures.size() > limit) {
            lines << trLib("… and %1 more.").arg(failures.size() - limit);
        }
    }
    if (dbErrors > 0) {
        lines << trLib("%1 database errors while saving.").arg(dbErrors);
    }
    return lines.join('\n');
}

} // namespace

Library::Library(QObject* parent) : QAbstractListModel(parent) {
    connect(&m_importer, &Importer::scanFinished, this, [this](int total) {
        if (total == 0) {
            setStatus(trLib("No new video files found."));
        } else {
            setStatus(trLib("0 / %1 files …").arg(total));
        }
    });
    connect(&m_importer, &Importer::progressChanged, this,
            [this](int done, int total, const QString& currentName) {
                if (total > 0) {
                    setProgress(static_cast<double>(done) / static_cast<double>(total));
                    setStatus(trLib("%1 / %2 · %3").arg(done).arg(total).arg(currentName));
                }
            });
    connect(&m_importer, &Importer::batchReady, this, &Library::onBatchReady);
    connect(&m_importer, &Importer::finished, this, &Library::onImportFinished);
    m_thumbNotifyTimer.setSingleShot(true);
    m_thumbNotifyTimer.setInterval(kThumbCoalesceMs);
    connect(&m_thumbNotifyTimer, &QTimer::timeout, this, [this] {
        ++m_thumbnailRevision;
        emit thumbnailsChanged();
    });
    connect(&m_thumbnails, &ThumbnailCache::ready, this, [this](const QString&) {
        if (!m_thumbNotifyTimer.isActive()) {
            m_thumbNotifyTimer.start();
        }
    });
}

QString Library::appVersion() const { return QStringLiteral(FILMSPIND_VERSION); }

int Library::roleForField(QByteArrayView name) {
    const auto& fields = Database::videoFields();
    for (int i = 0; i < fields.size(); ++i) {
        if (fields[i] == name) {
            return Qt::UserRole + i;
        }
    }
    return -1;
}

int Library::selectedRole() { return Qt::UserRole + static_cast<int>(Database::videoFields().size()); }

void Library::applySelection(QSet<qint64> next) {
    if (m_selected == next) {
        return;
    }
    m_selected = std::move(next);
    if (!m_rows.isEmpty()) {
        emit dataChanged(index(0), index(rowCount() - 1), {selectedRole()});
    }
    emit selectionChanged();
}

QList<qint64> Library::selectedIds() const {
    QList<qint64> ids;
    ids.reserve(m_selected.size());
    for (qint64 id : m_selected) {
        ids.append(id);
    }
    std::sort(ids.begin(), ids.end());
    return ids;
}

void Library::clearState() {
    m_thumbNotifyTimer.stop();
    m_thumbnails.setCacheDir({});
    m_hashThumbEpochs.clear();
    ++m_thumbnailEpoch;
    ++m_thumbnailRevision;
    emit thumbnailsChanged();

    if (m_undoSnapshot.has_value()) {
        m_undoSnapshot.reset();
        emit undoAvailableChanged();
    }
    m_dbPath.clear();
    const bool hadSelection = !m_selected.isEmpty();
    m_selected.clear();
    if (!m_rows.isEmpty()) {
        beginResetModel();
        m_rows.clear();
        m_rowIndex.clear();
        endResetModel();
        emit visibleCountChanged();
    } else {
        m_rowIndex.clear();
    }
    if (hadSelection) {
        emit selectionChanged();
    }
    if (m_matchedCount != 0) {
        m_matchedCount = 0;
        emit matchedCountChanged();
    }
    if (m_hasMore) {
        m_hasMore = false;
        emit hasMoreChanged();
    }
    if (!m_colors.isEmpty()) {
        m_colors.clear();
        ++m_colorRevision;
        emit colorsChanged();
    }
    if (!m_tags.isEmpty()) {
        m_tags.clear();
        emit tagsChanged();
    }
    if (!m_playlists.isEmpty()) {
        m_playlists.clear();
        emit playlistsChanged();
    }
    if (!m_channels.isEmpty()) {
        m_channels.clear();
        emit channelsChanged();
    }
    const LibraryStats emptyStats{};
    m_totalCount = 0;
    m_unwatchedCount = 0;
    m_topRatedCount = 0;
    m_totalDuration = 0.0;
    m_totalSize = 0;
    m_stats = formatStatsLine(emptyStats);
    emit statsChanged();
}

std::expected<void, QString> Library::open(const QString& dbPath, const QString& cacheDir) {
    if (m_importer.isRunning() || m_busy) {
        m_importer.stopAndWait();
        m_busy = false;
        m_cancelling = false;
        emit busyChanged();
        setProgress(0.0);
    }

    QString target = dbPath;
    if (target.isEmpty()) {
        const QString dir = QStandardPaths::writableLocation(QStandardPaths::AppDataLocation);
        if (!QDir().mkpath(dir)) {
            m_db.close();
            clearState();
            return std::unexpected(trLib("Could not create data directory: ") + dir);
        }
        target = dir + "/library.db";
    } else if (target != ":memory:") {
        const QString dir = QFileInfo(target).absolutePath();
        if (!dir.isEmpty() && !QDir().mkpath(dir)) {
            m_db.close();
            clearState();
            return std::unexpected(trLib("Could not create data directory: ") + dir);
        }
    }

    if (auto res = m_db.open(target); !res) {
        clearState();
        return res;
    }
    if (m_undoSnapshot.has_value()) {
        m_undoSnapshot.reset();
        emit undoAvailableChanged();
    }

    QString thumbsDir = cacheDir;
    if (thumbsDir.isEmpty()) {
        const QString baseCache = QStandardPaths::writableLocation(QStandardPaths::CacheLocation);
        if (!baseCache.isEmpty()) {
            thumbsDir = baseCache + "/thumbs";
        }
    }
    m_thumbNotifyTimer.stop();
    const QString prevCacheDir = m_thumbnails.cacheDir();
    m_thumbnails.setCacheDir(thumbsDir);
    if (!prevCacheDir.isEmpty() && m_thumbnails.cacheDir() != prevCacheDir) {
        m_hashThumbEpochs.clear();
        ++m_thumbnailEpoch;
        ++m_thumbnailRevision;
        emit thumbnailsChanged();
    }

    m_dbPath = target;
    m_filter = VideoFilter::fromVariantMap(m_filterMap, m_text, m_sort);
    updatePlaylistFiltered();
    reloadAllMeta();
    reloadStats();
    reload();
    return {};
}

QString Library::titleForVideoId(const QString& videoId) {
    auto res = m_db.titleByVideoId(videoId);
    if (!res) {
        emit error(res.error());
        return {};
    }
    return *res;
}

QHash<QString, QString> Library::knownHashes() {
    auto res = m_db.knownHashes();
    if (!res) {
        emit error(res.error());
        return {};
    }
    return *res;
}

Library::SingleImportResult Library::importProbedMedia(const Media& media, qint64 playlistId,
                                                       bool oldPathMissing) {
    if (!m_db.isOpen()) {
        return SingleImportResult{SingleImportResult::Outcome::Error, 0, trLib("No library open.")};
    }
    const BatchSummary summary =
        m_db.batchInsert({ImportItem{.media = media, .oldPathMissing = oldPathMissing}});
    if (summary.errors > 0 && summary.added == 0 && summary.moved == 0) {
        return SingleImportResult{SingleImportResult::Outcome::Error, 0,
                                  summary.lastError.isEmpty() ? trLib("Import failed.") : summary.lastError};
    }
    if (summary.added > 0) {
        const qint64 insertedId = summary.insertedIds.isEmpty() ? 0 : summary.insertedIds.first();
        bool playlistFailed = false;
        if (playlistId > 0 && insertedId > 0) {
            if (auto res = m_db.addToPlaylist(playlistId, insertedId); res) {
                reloadPlaylists();
            } else {
                playlistFailed = true;
            }
        }
        reloadStats();
        reloadChannels();
        reload();
        if (!summary.newChannels.isEmpty() && !m_busy) {
            const auto existingRes = m_db.existingTagKeys();
            if (!existingRes) {
                emit error(existingRes.error());
            } else {
                QStringList suggestions;
                for (const QString& ch : summary.newChannels) {
                    QString cleaned = ch;
                    cleaned.remove(',');
                    const QString key = normalizeKey(cleaned);
                    if (!key.isEmpty() && !existingRes->contains(key)) {
                        suggestions << ch;
                    }
                }
                if (!suggestions.isEmpty()) {
                    emit suggest(suggestions);
                }
            }
        }
        const QString msg = playlistFailed ? trLib("Downloaded and imported (playlist unavailable)")
                                           : trLib("Downloaded and imported");
        return SingleImportResult{SingleImportResult::Outcome::Added, insertedId, msg};
    }
    if (summary.moved > 0) {
        const auto idRes = m_db.idByHash(media.hash);
        if (!idRes) {
            emit error(idRes.error());
        }
        reloadStats();
        reload();
        return SingleImportResult{SingleImportResult::Outcome::Moved, idRes ? *idRes : 0,
                                  trLib("Existing video updated")};
    }
    const auto idRes = m_db.idByHash(media.hash);
    if (!idRes) {
        emit error(idRes.error());
    }
    return SingleImportResult{SingleImportResult::Outcome::Duplicate, idRes ? *idRes : 0,
                              trLib("File already in the library")};
}

int Library::rowCount(const QModelIndex& parent) const {
    return parent.isValid() ? 0 : static_cast<int>(m_rows.size());
}

QVariant Library::data(const QModelIndex& index, int role) const {
    if (!index.isValid() || index.row() < 0 || index.row() >= m_rows.size()) {
        return {};
    }
    if (role == selectedRole()) {
        return m_selected.contains(m_rows.at(index.row()).value("id").toLongLong());
    }
    const auto& fields = Database::videoFields();
    const int fieldIndex = role - Qt::UserRole;
    if (fieldIndex < 0 || fieldIndex >= fields.size()) {
        return {};
    }
    return m_rows.at(index.row()).value(QString::fromLatin1(fields.at(fieldIndex)));
}

QHash<int, QByteArray> Library::roleNames() const {
    const auto& fields = Database::videoFields();
    QHash<int, QByteArray> roles;
    roles.reserve(fields.size() + 1);
    for (int i = 0; i < fields.size(); ++i) {
        roles.insert(Qt::UserRole + i, fields.at(i));
    }
    roles.insert(selectedRole(), QByteArrayLiteral("selected"));
    return roles;
}

int Library::indexOfVideo(qint64 id) const { return m_rowIndex.value(id, -1); }

void Library::rebuildRowIndex() {
    m_rowIndex.clear();
    m_rowIndex.reserve(m_rows.size());
    for (int i = 0; i < m_rows.size(); ++i) {
        m_rowIndex.insert(m_rows.at(i).value("id").toLongLong(), i);
    }
}

bool Library::computePlaylistFiltered() const {
    return !m_filter.text.trimmed().isEmpty() || !m_filter.channel.isEmpty() ||
           hasParsedTags(m_filter.tags) || m_filter.minDur > 0 || m_filter.maxDur > 0 ||
           m_filter.height > 0 || m_filter.watched != 0 || m_filter.rating != 0 || m_filter.missing != 0 ||
           m_filter.days > 0;
}

void Library::updatePlaylistFiltered() {
    const bool next = computePlaylistFiltered();
    if (m_playlistFiltered != next) {
        m_playlistFiltered = next;
        emit filterChanged();
    }
}

void Library::setStatus(const QString& text, const QString& kind) {
    if (m_status != text || m_statusKind != kind) {
        m_status = text;
        m_statusKind = kind;
        emit statusChanged();
    }
}

void Library::setUiLanguage(const QString& language) {
    AppI18n::setLanguage(language);
    AppI18n::installQtTranslations();
    // Reformat KPI line (decimal separators / video labels) for the new UI language.
    reloadStats();
}

void Library::setProgress(double value) {
    const double clamped = std::clamp(value, 0.0, 1.0);
    if (!qFuzzyCompare(m_progress + 1.0, clamped + 1.0)) {
        m_progress = clamped;
        emit progressChanged();
    }
}

void Library::reload() {
    if (!m_db.isOpen()) {
        return;
    }
    int totalCount = 0;
    auto res = m_db.queryVideos(m_filter, kPageSize + 1, 0, &totalCount);
    if (!res) {
        emit error(res.error());
        return;
    }
    QList<QVariantMap> page = std::move(*res);
    const bool nextHasMore = page.size() > kPageSize;
    if (nextHasMore) {
        page.resize(kPageSize);
    }
    const qsizetype oldCount = m_rows.size();
    const bool hadSelection = !m_selected.isEmpty();
    m_selected.clear();
    beginResetModel();
    m_rows = std::move(page);
    rebuildRowIndex();
    endResetModel();
    if (m_rows.size() != oldCount) {
        emit visibleCountChanged();
    }
    if (m_hasMore != nextHasMore) {
        m_hasMore = nextHasMore;
        emit hasMoreChanged();
    }
    if (m_matchedCount != totalCount) {
        m_matchedCount = totalCount;
        emit matchedCountChanged();
    }
    if (hadSelection) {
        emit selectionChanged();
    }
}

void Library::refreshMatchedCount() {
    const auto countRes = m_db.countVideos(m_filter);
    if (!countRes) {
        emit error(countRes.error());
        return;
    }
    if (m_matchedCount != *countRes) {
        m_matchedCount = *countRes;
        emit matchedCountChanged();
    }
    const bool nextHasMore = m_matchedCount > static_cast<int>(m_rows.size());
    if (m_hasMore != nextHasMore) {
        m_hasMore = nextHasMore;
        emit hasMoreChanged();
    }
}

void Library::refillLoadedPage() {
    if (!m_db.isOpen()) {
        return;
    }
    if (!m_hasMore) {
        const int nextMatched = static_cast<int>(m_rows.size());
        if (m_matchedCount != nextMatched) {
            m_matchedCount = nextMatched;
            emit matchedCountChanged();
        }
        return;
    }
    const int offset = static_cast<int>(m_rows.size());
    int totalCount = offset;
    auto res = m_db.queryVideos(m_filter, 1, offset, &totalCount);
    if (!res) {
        emit error(res.error());
        return;
    }
    if (!res->isEmpty()) {
        const QVariantMap rowData = res->first();
        beginInsertRows({}, offset, offset);
        m_rowIndex.insert(rowData.value("id").toLongLong(), offset);
        m_rows.push_back(rowData);
        endInsertRows();
        emit visibleCountChanged();
    }
    if (m_matchedCount != totalCount) {
        m_matchedCount = totalCount;
        emit matchedCountChanged();
    }
    const bool nextHasMore = totalCount > static_cast<int>(m_rows.size());
    if (m_hasMore != nextHasMore) {
        m_hasMore = nextHasMore;
        emit hasMoreChanged();
    }
}

void Library::loadMore() {
    if (!m_hasMore || !m_db.isOpen()) {
        return;
    }
    auto res = m_db.queryVideos(m_filter, kPageSize + 1, static_cast<int>(m_rows.size()));
    if (!res) {
        emit error(res.error());
        return;
    }
    QList<QVariantMap> page = std::move(*res);
    const bool nextHasMore = page.size() > kPageSize;
    if (nextHasMore) {
        page.resize(kPageSize);
    }
    if (!page.isEmpty()) {
        const int first = static_cast<int>(m_rows.size());
        const int last = first + static_cast<int>(page.size()) - 1;
        beginInsertRows({}, first, last);
        for (const QVariantMap& row : page) {
            m_rowIndex.insert(row.value("id").toLongLong(), static_cast<int>(m_rows.size()));
            m_rows.push_back(row);
        }
        endInsertRows();
        emit visibleCountChanged();
    }
    if (m_hasMore != nextHasMore) {
        m_hasMore = nextHasMore;
        emit hasMoreChanged();
    }
}

void Library::reloadStats() {
    auto res = m_db.stats();
    if (!res) {
        emit error(res.error());
        return;
    }
    const QString formatted = formatStatsLine(*res);
    if (m_stats != formatted || m_totalCount != res->count || m_unwatchedCount != res->unwatchedCount ||
        m_topRatedCount != res->topRatedCount ||
        !qFuzzyCompare(m_totalDuration + 1.0, res->totalDuration + 1.0) || m_totalSize != res->totalSize) {
        m_stats = formatted;
        m_totalCount = res->count;
        m_unwatchedCount = res->unwatchedCount;
        m_topRatedCount = res->topRatedCount;
        m_totalDuration = res->totalDuration;
        m_totalSize = res->totalSize;
        emit statsChanged();
    }
}

void Library::reloadColors() {
    auto res = m_db.loadColors();
    if (!res) {
        emit error(res.error());
        return;
    }
    m_colors = std::move(*res);
    ++m_colorRevision;
    emit colorsChanged();
}

void Library::reloadTags() {
    if (auto res = m_db.list("tags")) {
        m_tags = std::move(*res);
        emit tagsChanged();
    } else {
        emit error(res.error());
    }
}

void Library::reloadPlaylists() {
    if (auto res = m_db.list("playlists")) {
        m_playlists = std::move(*res);
        emit playlistsChanged();
    } else {
        emit error(res.error());
    }
}

void Library::reloadChannels() {
    if (auto res = m_db.list("channels")) {
        m_channels = std::move(*res);
        emit channelsChanged();
    } else {
        emit error(res.error());
    }
}

void Library::reloadAllMeta() {
    reloadColors();
    reloadTags();
    reloadPlaylists();
    reloadChannels();
}

void Library::refreshSingleRow(qint64 id) {
    auto rowRes = m_db.videoById(id);
    if (!rowRes) {
        emit error(rowRes.error());
        return;
    }
    const int idx = indexOfVideo(id);
    if (idx >= 0 && !rowRes->isEmpty()) {
        m_rows[idx] = std::move(*rowRes);
        const QModelIndex modelIdx = index(idx);
        emit dataChanged(modelIdx, modelIdx);
    }
    emit videoUpdated(id);
}

void Library::importFolder(const QUrl& folder) {
    const QString root = folder.isLocalFile() ? folder.toLocalFile() : folder.toString();
    if (m_busy || root.isEmpty()) {
        return;
    }
    if (!m_db.isOpen()) {
        emit error(trLib("No library open."));
        return;
    }
    if (!QFileInfo(root).isDir()) {
        emit error(trLib("Selected folder does not exist: ") + root);
        return;
    }
    if (QStandardPaths::findExecutable("ffprobe").isEmpty()) {
        emit error(trLib("ffprobe was not found. Please install ffmpeg."));
        return;
    }

    m_importAdded = 0;
    m_importDuplicates = 0;
    m_importMoved = 0;
    m_importDbErrors = 0;
    m_importNewChannels.clear();

    auto knownPathsRes = m_db.knownPaths();
    if (!knownPathsRes) {
        emit error(knownPathsRes.error());
        return;
    }
    auto knownHashesRes = m_db.knownHashes();
    if (!knownHashesRes) {
        emit error(knownHashesRes.error());
        return;
    }

    m_busy = true;
    m_cancelling = false;
    emit busyChanged();
    setProgress(0.0);
    setStatus(trLib("Searching files …"));

    m_importer.start(root, std::move(*knownPathsRes), std::move(*knownHashesRes));
}

void Library::cancelImport() {
    if (!m_busy || m_cancelling) {
        return;
    }
    m_cancelling = true;
    emit busyChanged();
    setStatus(trLib("Cancelling import …"));
    m_importer.cancel();
}

void Library::onBatchReady(const QList<ImportItem>& items) {
    const BatchSummary summary = m_db.batchInsert(items);
    m_importAdded += summary.added;
    m_importDuplicates += summary.duplicates;
    m_importMoved += summary.moved;
    m_importDbErrors += summary.errors;
    for (const QString& ch : summary.newChannels) {
        m_importNewChannels.insert(ch);
    }
    if (summary.added > 0 || summary.moved > 0) {
        reloadStats();
    }
}

void Library::onImportFinished(int scanned, bool cancelled, const QList<ImportFailure>& failures) {
    QStringList parts;
    parts << trLib("%1 new").arg(m_importAdded);
    if (m_importMoved > 0) {
        parts << trLib("%1 moved").arg(m_importMoved);
    }
    if (m_importDuplicates > 0) {
        parts << (m_importDuplicates == 1 ? trLib("1 duplicate")
                                          : trLib("%1 duplicates").arg(m_importDuplicates));
    }
    const int totalErrors = static_cast<int>(failures.size()) + m_importDbErrors;
    if (totalErrors > 0) {
        parts << trLib("%1 errors").arg(totalErrors);
    }

    if (m_importAdded > 0 || m_importMoved > 0) {
        reloadStats();
        reloadChannels();
        reload();
    }

    const QString prefix = cancelled ? trLib("Import cancelled") : trLib("Import finished");
    QString kind = QStringLiteral("success");
    if (totalErrors > 0) {
        kind = QStringLiteral("error");
    } else if (cancelled) {
        kind = QStringLiteral("warning");
    }
    setStatus(trLib("%1 (%2 checked): %3").arg(prefix).arg(scanned).arg(parts.join(", ")), kind);
    setProgress(cancelled ? m_progress : 1.0);

    m_busy = false;
    m_cancelling = false;
    emit busyChanged();

    if (totalErrors > 0) {
        emit error(formatFailureSummary(failures, m_importDbErrors));
    }

    if (!m_importNewChannels.isEmpty()) {
        const auto existingRes = m_db.existingTagKeys();
        if (!existingRes) {
            m_importNewChannels.clear();
            emit error(existingRes.error());
        } else {
            QStringList suggestions;
            for (const QString& ch : m_importNewChannels) {
                QString cleaned = ch;
                cleaned.remove(',');
                const QString key = normalizeKey(cleaned);
                if (!key.isEmpty() && !existingRes->contains(key)) {
                    suggestions << ch;
                }
            }
            suggestions.sort(Qt::CaseInsensitive);
            m_importNewChannels.clear();
            if (!suggestions.isEmpty()) {
                emit suggest(suggestions);
            }
        }
    }
}

void Library::search(const QString& text, int sort) {
    if (m_text == text && m_sort == sort) {
        return;
    }
    m_text = text;
    m_sort = sort;
    m_filter = VideoFilter::fromVariantMap(m_filterMap, m_text, m_sort);
    updatePlaylistFiltered();
    reload();
}

void Library::setFilter(const QVariantMap& filter) {
    if (m_hasFilter && m_filterMap == filter) {
        return;
    }
    const VideoFilter next = VideoFilter::fromVariantMap(filter, m_text, m_sort);
    const bool sameSemantics =
        m_filter.channel == next.channel && m_filter.tags == next.tags && m_filter.anyTag == next.anyTag &&
        m_filter.minDur == next.minDur && m_filter.maxDur == next.maxDur && m_filter.height == next.height &&
        m_filter.watched == next.watched && m_filter.rating == next.rating &&
        m_filter.missing == next.missing && m_filter.days == next.days && m_filter.playlist == next.playlist;
    m_filterMap = filter;
    m_hasFilter = true;
    m_filter = next;
    updatePlaylistFiltered();
    if (!sameSemantics) {
        reload();
    }
}

QVariantList Library::list(const QString& what) const {
    if (what == "tags") {
        return m_tags;
    }
    if (what == "playlists") {
        return m_playlists;
    }
    if (what == "channels") {
        return m_channels;
    }
    auto res = m_db.list(what);
    return res ? *res : QVariantList{};
}

QVariantList Library::timeline() const {
    auto res = m_db.list("timeline");
    return res ? *res : QVariantList{};
}

QVariantMap Library::byId(qint64 id) const {
    auto res = m_db.videoById(id);
    return res ? *res : QVariantMap{};
}

QString Library::color(const QString& tag) const {
    return m_colors.value(normalizeKey(tag), QStringLiteral("#58a6ff"));
}

bool Library::setColor(const QString& tag, const QString& color) {
    auto res = m_db.setColor(tag, color);
    if (!res) {
        emit error(res.error());
        return false;
    }
    reloadColors();
    reloadTags();
    return true;
}

bool Library::addTag(qint64 id, const QString& tag) {
    auto res = m_db.addTag(id, tag);
    if (!res) {
        emit error(res.error());
        return false;
    }
    reloadTags();
    if (hasParsedTags(m_filter.tags) || m_filter.text.contains('#')) {
        reload();
        emit videoUpdated(id);
    } else {
        refreshSingleRow(id);
    }
    return true;
}

bool Library::removeTag(qint64 id, const QString& tag) {
    auto res = m_db.removeTag(id, tag);
    if (!res) {
        emit error(res.error());
        return false;
    }
    reloadColors();
    reloadTags();
    if (hasParsedTags(m_filter.tags) || m_filter.text.contains('#')) {
        reload();
        emit videoUpdated(id);
    } else {
        refreshSingleRow(id);
    }
    return true;
}

bool Library::tagChannel(const QString& channel) {
    auto res = m_db.tagChannel(channel);
    if (!res) {
        emit error(res.error());
        return false;
    }
    reloadTags();
    reload();
    return true;
}

QStringList Library::tagChannels(const QStringList& channels) {
    QStringList succeeded;
    QStringList errors;
    bool changedAny = false;
    for (const QString& ch : channels) {
        if (auto res = m_db.tagChannel(ch)) {
            succeeded << ch;
            if (*res > 0) {
                changedAny = true;
            }
        } else {
            errors << res.error();
        }
    }
    if (changedAny) {
        reloadTags();
        reload();
    }
    if (!errors.isEmpty()) {
        emit error(errors.join('\n'));
    }
    return succeeded;
}

bool Library::renameTag(const QString& oldTag, const QString& newTag) {
    auto res = m_db.renameTag(oldTag, newTag);
    if (!res) {
        emit error(res.error());
        return false;
    }
    reloadColors();
    reloadTags();
    reload();
    return true;
}

bool Library::deleteTag(const QString& tag) {
    auto res = m_db.deleteTag(tag);
    if (!res) {
        emit error(res.error());
        return false;
    }
    reloadColors();
    reloadTags();
    reload();
    return true;
}

bool Library::createPlaylist(const QString& name) {
    auto res = m_db.createPlaylist(name);
    if (!res) {
        emit error(res.error());
        return false;
    }
    reloadPlaylists();
    setStatus(trLib("Playlist created: ") + name.trimmed());
    return true;
}

bool Library::renamePlaylist(qint64 playlist, const QString& name) {
    auto res = m_db.renamePlaylist(playlist, name);
    if (!res) {
        emit error(res.error());
        return false;
    }
    reloadPlaylists();
    setStatus(trLib("Playlist renamed: ") + name.trimmed());
    return true;
}

bool Library::deletePlaylist(qint64 playlist) {
    auto res = m_db.deletePlaylist(playlist);
    if (!res) {
        emit error(res.error());
        return false;
    }
    reloadPlaylists();
    if (m_filter.playlist == playlist) {
        m_filter.playlist = 0;
        m_filterMap.insert("playlist", 0);
        reload();
    }
    setStatus(trLib("Playlist deleted."));
    return true;
}

Library::PlaylistAddResult Library::addToPlaylist(qint64 playlist, qint64 video) {
    auto res = m_db.addToPlaylist(playlist, video);
    if (!res) {
        emit error(res.error());
        return PlaylistAddError;
    }
    setStatus(*res ? trLib("Added to playlist.") : trLib("Video is already in this playlist."));
    if (*res) {
        reloadPlaylists();
        if (m_filter.playlist == playlist) {
            reload();
        }
        return PlaylistAdded;
    }
    return PlaylistAlreadyExists;
}

bool Library::removeFromPlaylist(qint64 playlist, qint64 video) {
    auto res = m_db.removeFromPlaylist(playlist, video);
    if (!res) {
        emit error(res.error());
        return false;
    }
    reloadPlaylists();
    if (m_selected.remove(video)) {
        emit selectionChanged();
    }
    if (m_filter.playlist == playlist) {
        const int idx = indexOfVideo(video);
        if (idx >= 0) {
            beginRemoveRows({}, idx, idx);
            m_rows.removeAt(idx);
            rebuildRowIndex();
            endRemoveRows();
            emit visibleCountChanged();
            refillLoadedPage();
        } else {
            refreshMatchedCount();
        }
    }
    setStatus(trLib("Removed from playlist."));
    return true;
}

bool Library::move(qint64 playlist, qint64 video, int delta) {
    if (m_filter.playlist == playlist && !m_playlistFiltered && delta == 1 && m_hasMore) {
        const int from = indexOfVideo(video);
        if (from >= 0 && from == static_cast<int>(m_rows.size()) - 1) {
            loadMore();
        }
    }
    auto res = m_db.moveInPlaylist(playlist, video, delta);
    if (!res) {
        emit error(res.error());
        return false;
    }
    if (!*res) {
        return false;
    }
    if (m_filter.playlist == playlist) {
        if (!m_playlistFiltered) {
            const int from = indexOfVideo(video);
            if (from >= 0 && (delta == 1 || delta == -1)) {
                const int to = from + delta;
                if (to >= 0 && to < m_rows.size()) {
                    const int destRow = (delta < 0) ? to : (to + 1);
                    if (beginMoveRows({}, from, from, {}, destRow)) {
                        m_rows.move(from, to);
                        rebuildRowIndex();
                        endMoveRows();
                        return true;
                    }
                }
            }
        }
        reload();
    }
    return true;
}

bool Library::rate(qint64 id, int stars) {
    const int clamped = std::clamp(stars, 0, 5);
    auto res = m_db.setRating(id, clamped);
    if (!res) {
        emit error(res.error());
        return false;
    }
    reloadStats();
    if (m_filter.rating != 0 || (m_filter.playlist == 0 && m_filter.sort == 4)) {
        reload();
        emit videoUpdated(id);
        return true;
    }
    const int idx = indexOfVideo(id);
    if (idx >= 0) {
        m_rows[idx].insert("rating", clamped);
        const QModelIndex modelIdx = index(idx);
        emit dataChanged(modelIdx, modelIdx, {roleForField("rating")});
    }
    emit videoUpdated(id);
    return true;
}

bool Library::setWatched(qint64 id, bool watched) {
    auto res = m_db.setWatched(id, watched);
    if (!res) {
        emit error(res.error());
        return false;
    }
    reloadStats();
    if (m_filter.watched != 0) {
        reload();
        emit videoUpdated(id);
        return true;
    }
    const int idx = indexOfVideo(id);
    if (idx >= 0) {
        m_rows[idx].insert("watched", watched ? 1 : 0);
        const QModelIndex modelIdx = index(idx);
        emit dataChanged(modelIdx, modelIdx, {roleForField("watched")});
    }
    emit videoUpdated(id);
    return true;
}

void Library::checkFiles() {
    if (!m_db.isOpen()) {
        emit error(trLib("No library open."));
        return;
    }
    const auto videos = m_db.videoPaths();
    if (!videos) {
        emit error(videos.error());
        return;
    }
    QHash<qint64, bool> states;
    states.reserve(videos->size());
    int missing = 0;
    for (const auto& entry : *videos) {
        const bool isMissing = entry.second.isEmpty() || (!QFileInfo(entry.second).isFile() &&
                                                          !isLikelyUnmountedRemovable(entry.second));
        states.insert(entry.first, isMissing);
        if (isMissing) {
            ++missing;
        }
    }
    if (auto res = m_db.setFileMissing(states); !res) {
        emit error(res.error());
        return;
    }
    reload();
    if (videos->isEmpty()) {
        setStatus(trLib("No videos in the library."));
    } else if (missing == 0) {
        setStatus(trLib("All %1 files are available.").arg(videos->size()));
    } else {
        setStatus(trLib("%1 of %2 files are missing.").arg(missing).arg(videos->size()));
    }
}

void Library::updateFileMissing(qint64 id, bool missing) {
    if (id <= 0 || !m_db.isOpen()) {
        return;
    }
    const int idx = indexOfVideo(id);
    if (idx >= 0 && (m_rows.at(idx).value("missing").toInt() != 0) == missing) {
        return;
    }
    QHash<qint64, bool> states;
    states.insert(id, missing);
    if (auto res = m_db.setFileMissing(states); !res) {
        emit error(res.error());
        return;
    }
    if (m_filter.missing != 0) {
        reload();
        return;
    }
    if (idx >= 0) {
        m_rows[idx].insert("missing", missing ? 1 : 0);
        const QModelIndex modelIdx = index(idx);
        emit dataChanged(modelIdx, modelIdx, {roleForField("missing")});
    }
}

bool Library::deleteVideo(qint64 id) {
    auto snapshot = m_db.snapshotForDelete({id});
    if (!snapshot) {
        emit error(snapshot.error());
        return false;
    }
    QString removedHash;
    if (const auto row = m_db.videoById(id); row && !row->isEmpty()) {
        removedHash = row->value("hash").toString();
    }
    auto res = m_db.deleteVideo(id);
    if (!res) {
        emit error(res.error());
        return false;
    }
    if (!removedHash.isEmpty()) {
        m_thumbnails.remove(removedHash);
        ++m_hashThumbEpochs[removedHash];
        ++m_thumbnailRevision;
        emit thumbnailsChanged();
    }
    if (m_selected.remove(id)) {
        emit selectionChanged();
    }
    const int idx = indexOfVideo(id);
    if (idx >= 0) {
        beginRemoveRows({}, idx, idx);
        m_rows.removeAt(idx);
        rebuildRowIndex();
        endRemoveRows();
        emit visibleCountChanged();
        refillLoadedPage();
    } else {
        refreshMatchedCount();
    }
    reloadStats();
    reloadColors();
    reloadTags();
    reloadPlaylists();
    reloadChannels();
    const bool hadUndo = m_undoSnapshot.has_value();
    m_undoSnapshot = std::move(*snapshot);
    if (!hadUndo) {
        emit undoAvailableChanged();
    }
    emit videoRemoved(id);
    setStatus(trLib("Removed from library (file kept on disk)."));
    return true;
}

bool Library::isSelected(qint64 id) const { return m_selected.contains(id); }

void Library::toggleSelected(qint64 id) {
    if (!m_rowIndex.contains(id)) {
        return;
    }
    QSet<qint64> next = m_selected;
    if (next.contains(id)) {
        next.remove(id);
    } else {
        next.insert(id);
    }
    applySelection(std::move(next));
}

void Library::setRangeSelected(int fromRow, int toRow, bool selected) {
    if (m_rows.isEmpty()) {
        return;
    }
    const int lastRow = static_cast<int>(m_rows.size()) - 1;
    const int begin = std::clamp(std::min(fromRow, toRow), 0, lastRow);
    const int end = std::clamp(std::max(fromRow, toRow), 0, lastRow);
    QSet<qint64> next = m_selected;
    for (int row = begin; row <= end; ++row) {
        const qint64 id = m_rows.at(row).value("id").toLongLong();
        if (selected) {
            next.insert(id);
        } else {
            next.remove(id);
        }
    }
    applySelection(std::move(next));
}

void Library::clearSelection() { applySelection({}); }

void Library::selectAll() {
    if (!m_db.isOpen()) {
        return;
    }
    auto res = m_db.queryVideos(m_filter, -1, 0);
    if (!res) {
        emit error(res.error());
        return;
    }
    QSet<qint64> next;
    next.reserve(res->size());
    for (const QVariantMap& row : *res) {
        const qint64 id = row.value("id").toLongLong();
        if (id > 0) {
            next.insert(id);
        }
    }
    applySelection(std::move(next));
}

bool Library::bulkSetWatched(bool watched) {
    if (m_selected.isEmpty()) {
        return false;
    }
    const QList<qint64> ids = selectedIds();
    auto res = m_db.setWatched(ids, watched);
    if (!res) {
        emit error(res.error());
        return false;
    }
    reloadStats();
    reload();
    setStatus(watched ? trLib("Marked %1 videos as watched.").arg(ids.size())
                      : trLib("Marked %1 videos as unwatched.").arg(ids.size()));
    return true;
}

bool Library::bulkRate(int stars) {
    if (m_selected.isEmpty()) {
        return false;
    }
    const int clamped = std::clamp(stars, 0, 5);
    const QList<qint64> ids = selectedIds();
    auto res = m_db.setRating(ids, clamped);
    if (!res) {
        emit error(res.error());
        return false;
    }
    reloadStats();
    reload();
    if (clamped == 0) {
        setStatus(trLib("Cleared rating for %1 videos.").arg(ids.size()));
    } else {
        setStatus(trLib("Rated %1 videos with %2 stars.").arg(ids.size()).arg(clamped));
    }
    return true;
}

bool Library::bulkAddTag(const QString& tag) {
    if (m_selected.isEmpty()) {
        return false;
    }
    const QList<qint64> ids = selectedIds();
    auto res = m_db.addTag(ids, tag);
    if (!res) {
        emit error(res.error());
        return false;
    }
    reloadTags();
    reload();
    setStatus(trLib("Added tag to %1 videos.").arg(ids.size()));
    return true;
}

int Library::bulkAddToPlaylist(qint64 playlist) {
    if (m_selected.isEmpty()) {
        return -1;
    }
    const QList<qint64> ids = selectedIds();
    auto res = m_db.addToPlaylist(playlist, ids);
    if (!res) {
        emit error(res.error());
        return -1;
    }
    reloadPlaylists();
    reload();
    if (*res > 0) {
        setStatus(trLib("Added %1 videos to playlist.").arg(*res));
    } else {
        setStatus(trLib("Video is already in this playlist."));
    }
    return *res;
}

bool Library::bulkRemoveFromPlaylist(qint64 playlist) {
    if (m_selected.isEmpty()) {
        return false;
    }
    const QList<qint64> ids = selectedIds();
    auto res = m_db.removeFromPlaylist(playlist, ids);
    if (!res) {
        emit error(res.error());
        return false;
    }
    reloadPlaylists();
    reload();
    setStatus(trLib("Removed %1 videos from playlist.").arg(*res));
    return true;
}

bool Library::undoDelete() {
    if (!m_undoSnapshot.has_value()) {
        return false;
    }
    if (!m_db.isOpen()) {
        emit error(trLib("No library open."));
        return false;
    }
    if (auto res = m_db.restoreDeleteSnapshot(*m_undoSnapshot); !res) {
        emit error(res.error());
        return false;
    }
    const int count = static_cast<int>(m_undoSnapshot->videos.size());
    m_undoSnapshot.reset();
    emit undoAvailableChanged();
    reloadAllMeta();
    reloadStats();
    reload();
    if (count == 1) {
        setStatus(trLib("Video restored."));
    } else {
        setStatus(trLib("%1 videos restored.").arg(count));
    }
    return true;
}

bool Library::bulkDelete() {
    if (m_selected.isEmpty()) {
        return false;
    }
    const QList<qint64> ids = selectedIds();
    auto snapshot = m_db.snapshotForDelete(ids);
    if (!snapshot) {
        emit error(snapshot.error());
        return false;
    }
    auto res = m_db.deleteVideos(ids);
    if (!res) {
        emit error(res.error());
        return false;
    }
    if (!res->isEmpty()) {
        for (const QString& hash : *res) {
            m_thumbnails.remove(hash);
            ++m_hashThumbEpochs[hash];
        }
        ++m_thumbnailRevision;
        emit thumbnailsChanged();
    }
    reloadStats();
    reloadColors();
    reloadTags();
    reloadPlaylists();
    reloadChannels();
    reload();
    const bool hadUndo = m_undoSnapshot.has_value();
    m_undoSnapshot = std::move(*snapshot);
    if (!hadUndo) {
        emit undoAvailableChanged();
    }
    for (qint64 id : ids) {
        emit videoRemoved(id);
    }
    setStatus(trLib("Removed %1 videos from library (files kept on disk).").arg(ids.size()));
    return true;
}
