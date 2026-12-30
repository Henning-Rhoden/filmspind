#include "database.hpp"
#include "app_i18n.hpp"
#include "database_internal.hpp"

#include <QDate>
#include <QDebug>
#include <QFileInfo>
#include <QRegularExpression>
#include <QSqlError>
#include <QSqlQuery>
#include <QSqlRecord>
#include <algorithm>
#include <atomic>

namespace {

std::atomic<int> g_connectionCounter{0};

constexpr const char* kSelectVideoColumns =
    "v.id, v.path, v.hash, v.title, v.channel, v.description, v.video_id, v.source_url,"
    " v.duration, v.width, v.height, v.fps, v.size, v.rating, v.watched,"
    " v.file_missing AS missing, v.imported,"
    " (SELECT group_concat(t, ', ') FROM (SELECT t FROM tags WHERE video=v.id ORDER BY t_norm)) AS tags";

using DatabaseInternal::formatSqlError;
using DatabaseInternal::isValidHexColor;
using DatabaseInternal::ScopedTransaction;

} // namespace

VideoFilter VideoFilter::fromVariantMap(const QVariantMap& map, const QString& text, int sort) {
    return VideoFilter{
        .text = text,
        .sort = sort,
        .channel = map.value("channel").toString(),
        .tags = map.value("tags").toString(),
        .anyTag = map.value("any").toBool(),
        .minDur = map.value("minDur").toInt(),
        .maxDur = map.value("maxDur").toInt(),
        .height = map.value("height").toInt(),
        .watched = map.value("watched").toInt(),
        .rating = map.value("rating").toInt(),
        .missing = map.value("missing").toInt(),
        .days = map.value("days").toInt(),
        .playlist = map.value("playlist").toLongLong(),
    };
}

const QList<QByteArray>& Database::videoFields() {
    static const QList<QByteArray> fields{
        "id",    "path",   "hash", "title", "channel", "description", "video_id", "source_url", "duration",
        "width", "height", "fps",  "size",  "rating",  "watched",     "missing",  "imported",   "tags"};
    return fields;
}

Database::Database() : m_connectionName(QString("filmspind_%1").arg(++g_connectionCounter)) {}

Database::~Database() { close(); }

QSqlDatabase Database::db() const { return QSqlDatabase::database(m_connectionName, false); }

bool Database::isOpen() const {
    if (!QSqlDatabase::contains(m_connectionName)) {
        return false;
    }
    return db().isOpen();
}

void Database::close() {
    if (!QSqlDatabase::contains(m_connectionName)) {
        return;
    }
    {
        QSqlDatabase conn = QSqlDatabase::database(m_connectionName, false);
        if (conn.isOpen()) {
            conn.close();
        }
    }
    QSqlDatabase::removeDatabase(m_connectionName);
}

std::expected<void, QString> Database::exec(const QString& sql, const QVariantList& args) const {
    QSqlQuery q(db());
    if (!q.prepare(sql)) {
        return std::unexpected(formatSqlError("Could not prepare database query", q.lastError()));
    }
    for (const QVariant& arg : args) {
        q.addBindValue(arg);
    }
    if (!q.exec()) {
        return std::unexpected(formatSqlError("Database error", q.lastError()));
    }
    return {};
}

bool Database::tableExists(const QString& name) const {
    QSqlQuery q(db());
    if (!q.prepare("SELECT 1 FROM sqlite_master WHERE type='table' AND name=?")) {
        return false;
    }
    q.addBindValue(name);
    return q.exec() && q.next();
}

std::expected<bool, QString> Database::videoColumnExists(const QString& column) const {
    QSqlQuery q(db());
    if (!q.exec("PRAGMA table_info(videos)")) {
        return std::unexpected(formatSqlError("Could not read database schema", q.lastError()));
    }
    while (q.next()) {
        if (q.value(1).toString() == column) {
            return true;
        }
    }
    return false;
}

namespace {

QString buildVideoWhere(const VideoFilter& filter, QVariantList& args) {
    static const QRegularExpression whitespace("\\s+");
    QString sql = QStringLiteral(" WHERE 1=1");

    QStringList words;
    for (const QString& word : filter.text.split(whitespace, Qt::SkipEmptyParts)) {
        if (word.startsWith('#')) {
            const QString tagKey = normalizeKey(word.mid(1));
            if (!tagKey.isEmpty()) {
                sql += " AND EXISTS(SELECT 1 FROM tags WHERE video=v.id AND t_norm=?)";
                args << tagKey;
            }
            continue;
        }
        words << word;
    }

    if (!words.isEmpty()) {
        const QString matchQuery = ftsQuery(words.join(' '));
        if (!matchQuery.isEmpty()) {
            sql += " AND v.id IN (SELECT rowid FROM fts WHERE fts MATCH ?)";
            args << matchQuery;
        }
    }

    if (!filter.channel.isEmpty()) {
        sql += " AND v.channel=?";
        args << filter.channel;
    }

    QStringList tagKeys;
    for (const QString& rawTag : filter.tags.split(',', Qt::SkipEmptyParts)) {
        const QString key = normalizeKey(rawTag);
        if (!key.isEmpty() && !tagKeys.contains(key)) {
            tagKeys << key;
        }
    }
    if (!tagKeys.isEmpty()) {
        if (filter.anyTag) {
            sql += " AND EXISTS(SELECT 1 FROM tags WHERE video=v.id AND t_norm IN (" +
                   QStringList(tagKeys.size(), "?").join(',') + "))";
            for (const QString& key : tagKeys) {
                args << key;
            }
        } else {
            for (const QString& key : tagKeys) {
                sql += " AND EXISTS(SELECT 1 FROM tags WHERE video=v.id AND t_norm=?)";
                args << key;
            }
        }
    }

    if (filter.minDur > 0) {
        sql += " AND v.duration>=?";
        args << filter.minDur;
    }
    if (filter.maxDur > 0) {
        sql += " AND v.duration<?";
        args << filter.maxDur;
    }
    if (filter.height > 0) {
        sql += " AND v.height>=?";
        args << filter.height;
    }
    if (filter.watched == 1 || filter.watched == 2) {
        sql += " AND v.watched=?";
        args << (filter.watched == 1 ? 1 : 0);
    }
    if (filter.rating == -1) {
        sql += " AND v.rating=0";
    } else if (filter.rating > 0) {
        sql += " AND v.rating>=?";
        args << std::clamp(filter.rating, 1, 5);
    }
    if (filter.missing == 1) {
        sql += " AND v.file_missing=0";
    } else if (filter.missing == 2) {
        sql += " AND v.file_missing=1";
    }
    if (filter.days > 0) {
        sql += " AND v.imported>=datetime('now', ?)";
        args << QString("-%1 days").arg(filter.days);
    }
    if (filter.playlist > 0) {
        sql += " AND v.id IN (SELECT video FROM items WHERE playlist=?)";
        args << filter.playlist;
    }
    return sql;
}

} // namespace

std::expected<QList<QVariantMap>, QString> Database::queryVideos(const VideoFilter& filter, int limit,
                                                                 int offset, int* totalCount) const {
    QVariantList args;
    QString sql = QStringLiteral("SELECT ") + QString::fromLatin1(kSelectVideoColumns);
    if (totalCount) {
        sql += QStringLiteral(", count(*) OVER() AS __total");
    }
    sql += QStringLiteral(" FROM videos v") + buildVideoWhere(filter, args);

    static const QStringList orderClauses{
        "v.imported DESC, v.id DESC",
        "v.title COLLATE NOCASE ASC, v.id DESC",
        "v.channel COLLATE NOCASE ASC, v.title COLLATE NOCASE ASC, v.id DESC",
        "v.duration DESC, v.id DESC",
        "v.rating DESC, v.imported DESC, v.id DESC",
    };
    if (filter.playlist > 0) {
        sql += " ORDER BY (SELECT pos FROM items WHERE playlist=? AND video=v.id) ASC, v.id ASC";
        args << filter.playlist;
    } else {
        sql += " ORDER BY " + orderClauses.value(filter.sort, orderClauses[0]);
    }
    if (limit > 0) {
        sql += " LIMIT ? OFFSET ?";
        args << limit << std::max(0, offset);
    }

    QSqlQuery q(db());
    if (!q.prepare(sql)) {
        return std::unexpected(formatSqlError("Could not prepare search", q.lastError()));
    }
    for (const QVariant& arg : args) {
        q.addBindValue(arg);
    }
    if (!q.exec()) {
        return std::unexpected(formatSqlError("Search failed", q.lastError()));
    }

    const auto& fields = videoFields();
    const QSqlRecord rec = q.record();
    QList<int> indices;
    indices.reserve(fields.size());
    for (const QByteArray& field : fields) {
        indices << rec.indexOf(field);
    }
    const int totalIndex = totalCount ? rec.indexOf(QStringLiteral("__total")) : -1;

    QList<QVariantMap> rows;
    bool totalSet = false;
    while (q.next()) {
        if (totalCount && !totalSet && totalIndex >= 0) {
            *totalCount = q.value(totalIndex).toInt();
            totalSet = true;
        }
        QVariantMap row;
        for (int i = 0; i < fields.size(); ++i) {
            row.insert(QString::fromLatin1(fields[i]), q.value(indices[i]));
        }
        rows << std::move(row);
    }
    return rows;
}

std::expected<int, QString> Database::countVideos(const VideoFilter& filter) const {
    QVariantList args;
    const QString sql = QStringLiteral("SELECT count(*) FROM videos v") + buildVideoWhere(filter, args);
    QSqlQuery q(db());
    if (!q.prepare(sql)) {
        return std::unexpected(formatSqlError("Could not prepare search", q.lastError()));
    }
    for (const QVariant& arg : args) {
        q.addBindValue(arg);
    }
    if (!q.exec() || !q.next()) {
        return std::unexpected(formatSqlError("Search failed", q.lastError()));
    }
    return q.value(0).toInt();
}

std::expected<QVariantMap, QString> Database::videoById(qint64 id) const {
    QSqlQuery q(db());
    if (!q.prepare(QStringLiteral("SELECT ") + QString::fromLatin1(kSelectVideoColumns) +
                   QStringLiteral(" FROM videos v WHERE v.id=?"))) {
        return std::unexpected(formatSqlError("Video query failed", q.lastError()));
    }
    q.addBindValue(id);
    if (!q.exec()) {
        return std::unexpected(formatSqlError("Could not load video", q.lastError()));
    }
    QVariantMap row;
    if (q.next()) {
        const QSqlRecord rec = q.record();
        const int count = rec.count();
        for (int i = 0; i < count; ++i) {
            row.insert(rec.fieldName(i), q.value(i));
        }
    }
    return row;
}

std::expected<LibraryStats, QString> Database::stats() const {
    QSqlQuery q(db());
    if (!q.exec("SELECT count(*), coalesce(sum(CASE WHEN watched=0 THEN 1 ELSE 0 END), 0),"
                " coalesce(sum(CASE WHEN rating>=4 THEN 1 ELSE 0 END), 0),"
                " total(duration), coalesce(sum(size), 0) FROM videos") ||
        !q.next()) {
        return std::unexpected(formatSqlError("Could not compute statistics", q.lastError()));
    }
    return LibraryStats{
        .count = q.value(0).toInt(),
        .unwatchedCount = q.value(1).toInt(),
        .topRatedCount = q.value(2).toInt(),
        .totalDuration = q.value(3).toDouble(),
        .totalSize = q.value(4).toLongLong(),
    };
}

std::expected<QVariantList, QString> Database::list(const QString& what) const {
    if (what == "timeline") {
        QSqlQuery countQ(db());
        if (!countQ.exec("SELECT count(*) FROM videos") || !countQ.next()) {
            return std::unexpected(formatSqlError("Could not load timeline", countQ.lastError()));
        }
        if (countQ.value(0).toInt() == 0) {
            return QVariantList{};
        }
        QSqlQuery q(db());
        if (!q.exec("SELECT strftime('%Y-%m', datetime(imported, 'localtime')) AS m, count(*) AS n"
                    " FROM videos GROUP BY m")) {
            return std::unexpected(formatSqlError("Could not load timeline", q.lastError()));
        }
        QHash<QString, int> byMonth;
        while (q.next()) {
            byMonth.insert(q.value(0).toString(), q.value(1).toInt());
        }
        const QDate today = QDate::currentDate();
        const QDate currentMonth(today.year(), today.month(), 1);
        QVariantList out;
        out.reserve(12);
        for (int offset = 11; offset >= 0; --offset) {
            const QString key = currentMonth.addMonths(-offset).toString("yyyy-MM");
            out << QVariantMap{{"name", key}, {"n", byMonth.value(key, 0)}};
        }
        return out;
    }

    static const QHash<QString, QString> queries{
        {"channels", "SELECT channel AS name, count(*) AS n FROM videos WHERE channel<>''"
                     " GROUP BY channel ORDER BY n DESC, channel COLLATE NOCASE ASC"},
        {"tags", "SELECT min(tags.t) AS name, tags.t_norm AS key, count(*) AS n,"
                 " coalesce(c.color, '#58a6ff') AS color"
                 " FROM tags LEFT JOIN colors c ON c.t_norm = tags.t_norm"
                 " GROUP BY tags.t_norm ORDER BY tags.t_norm ASC"},
        {"playlists", "SELECT p.id, p.name, count(i.video) AS n FROM playlists p"
                      " LEFT JOIN items i ON i.playlist = p.id"
                      " GROUP BY p.id ORDER BY p.name_norm ASC"},
    };
    const auto it = queries.constFind(what);
    if (it == queries.constEnd()) {
        return std::unexpected(AppI18n::tr("Unknown list type: ") + what);
    }

    QSqlQuery q(db());
    if (!q.exec(it.value())) {
        return std::unexpected(formatSqlError("Could not load list", q.lastError()));
    }
    const QSqlRecord rec = q.record();
    const int colCount = rec.count();
    QStringList colNames;
    colNames.reserve(colCount);
    for (int i = 0; i < colCount; ++i) {
        colNames << rec.fieldName(i);
    }
    QVariantList out;
    while (q.next()) {
        QVariantMap row;
        for (int i = 0; i < colCount; ++i) {
            row.insert(colNames[i], q.value(i));
        }
        out << std::move(row);
    }
    return out;
}

std::expected<QHash<QString, QString>, QString> Database::loadColors() const {
    if (!isOpen()) {
        return std::unexpected(AppI18n::tr("No library open."));
    }
    QHash<QString, QString> colors;
    QSqlQuery q(db());
    if (!q.exec("SELECT t_norm, color FROM colors")) {
        return std::unexpected(formatSqlError("Could not load colors", q.lastError()));
    }
    while (q.next()) {
        colors.insert(q.value(0).toString(), q.value(1).toString());
    }
    return colors;
}

std::expected<QSet<QString>, QString> Database::existingTagKeys() const {
    if (!isOpen()) {
        return std::unexpected(AppI18n::tr("No library open."));
    }
    QSet<QString> keys;
    QSqlQuery q(db());
    if (!q.exec("SELECT DISTINCT t_norm FROM tags")) {
        return std::unexpected(formatSqlError("Could not load tag keys", q.lastError()));
    }
    while (q.next()) {
        keys.insert(q.value(0).toString());
    }
    return keys;
}

std::expected<QSet<QString>, QString> Database::knownPaths() const {
    if (!isOpen()) {
        return std::unexpected(AppI18n::tr("No library open."));
    }
    QSet<QString> paths;
    QSqlQuery q(db());
    if (!q.exec("SELECT path FROM videos")) {
        return std::unexpected(formatSqlError("Could not load known paths", q.lastError()));
    }
    while (q.next()) {
        paths.insert(q.value(0).toString());
    }
    return paths;
}

std::expected<QHash<QString, QString>, QString> Database::knownHashes() const {
    if (!isOpen()) {
        return std::unexpected(AppI18n::tr("No library open."));
    }
    QHash<QString, QString> hashes;
    QSqlQuery q(db());
    if (!q.exec("SELECT hash, path FROM videos")) {
        return std::unexpected(formatSqlError("Could not load known hashes", q.lastError()));
    }
    while (q.next()) {
        hashes.insert(q.value(0).toString(), q.value(1).toString());
    }
    return hashes;
}

std::expected<QString, QString> Database::titleByVideoId(const QString& videoId) const {
    const QString clean = videoId.trimmed();
    if (clean.isEmpty()) {
        return QString{};
    }
    if (!isOpen()) {
        return std::unexpected(AppI18n::tr("No library open."));
    }
    QSqlQuery q(db());
    if (!q.prepare("SELECT title FROM videos WHERE video_id=? LIMIT 1")) {
        return std::unexpected(formatSqlError("Could not load video", q.lastError()));
    }
    q.addBindValue(clean);
    if (!q.exec()) {
        return std::unexpected(formatSqlError("Could not load video", q.lastError()));
    }
    if (q.next()) {
        const QString title = q.value(0).toString();
        return title.isEmpty() ? clean : title;
    }
    return QString{};
}

std::expected<qint64, QString> Database::idByHash(const QString& hash) const {
    if (hash.isEmpty()) {
        return 0;
    }
    if (!isOpen()) {
        return std::unexpected(AppI18n::tr("No library open."));
    }
    QSqlQuery q(db());
    if (!q.prepare("SELECT id FROM videos WHERE hash=? LIMIT 1")) {
        return std::unexpected(formatSqlError("Could not load video", q.lastError()));
    }
    q.addBindValue(hash);
    if (!q.exec()) {
        return std::unexpected(formatSqlError("Could not load video", q.lastError()));
    }
    if (q.next()) {
        return q.value(0).toLongLong();
    }
    return 0;
}

BatchSummary Database::batchInsert(const QList<ImportItem>& items) {
    BatchSummary summary;
    if (items.isEmpty()) {
        return summary;
    }

    ScopedTransaction tx(db());
    if (!tx.active) {
        summary.errors = static_cast<int>(items.size());
        summary.lastError = formatSqlError("Import transaction failed", db().lastError());
        return summary;
    }

    QSqlQuery ins(db());
    if (!ins.prepare("INSERT INTO videos(path, hash, title, channel, description,"
                     " video_id, source_url, duration, width, height, fps, size)"
                     " VALUES(?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?, ?)"
                     " ON CONFLICT DO NOTHING")) {
        summary.errors = static_cast<int>(items.size());
        summary.lastError = formatSqlError("Import query failed", ins.lastError());
        return summary;
    }
    QSqlQuery upd(db());
    if (!upd.prepare("UPDATE OR IGNORE videos SET path=?, file_missing=0 WHERE hash=? AND path<>?")) {
        summary.errors = static_cast<int>(items.size());
        summary.lastError = formatSqlError("Path update query failed", upd.lastError());
        return summary;
    }

    // Qt bindet null-QString{} als SQL NULL statt '' (würde NOT NULL verletzen).
    const auto nonNull = [](const QString& s) { return s.isNull() ? QStringLiteral("") : s; };

    QSet<QString> seenChannels;
    for (const ImportItem& item : items) {
        const Media& m = item.media;
        ins.addBindValue(nonNull(m.path));
        ins.addBindValue(nonNull(m.hash));
        ins.addBindValue(nonNull(m.title));
        ins.addBindValue(nonNull(m.channel));
        ins.addBindValue(nonNull(m.description));
        ins.addBindValue(nonNull(m.videoId));
        ins.addBindValue(nonNull(m.sourceUrl));
        ins.addBindValue(m.duration);
        ins.addBindValue(m.width);
        ins.addBindValue(m.height);
        ins.addBindValue(m.fps);
        ins.addBindValue(m.size);
        if (!ins.exec()) {
            ++summary.errors;
            summary.lastError = formatSqlError("Could not save video", ins.lastError());
            continue;
        }
        if (ins.numRowsAffected() > 0) {
            ++summary.added;
            const QVariant lastId = ins.lastInsertId();
            if (lastId.isValid()) {
                summary.insertedIds << lastId.toLongLong();
            }
            const QString ch = nonNull(m.channel);
            if (!ch.trimmed().isEmpty() && !seenChannels.contains(ch)) {
                seenChannels.insert(ch);
                summary.newChannels << ch;
            }
            continue;
        }
        if (item.oldPathMissing) {
            const QString path = nonNull(m.path);
            upd.addBindValue(path);
            upd.addBindValue(nonNull(m.hash));
            upd.addBindValue(path);
            if (!upd.exec()) {
                ++summary.errors;
                summary.lastError = formatSqlError("Could not update path", upd.lastError());
                continue;
            }
            if (upd.numRowsAffected() > 0) {
                ++summary.moved;
                continue;
            }
        }
        ++summary.duplicates;
    }

    if (!tx.commit()) {
        summary.added = 0;
        summary.duplicates = 0;
        summary.moved = 0;
        summary.insertedIds.clear();
        summary.newChannels.clear();
        summary.errors = static_cast<int>(items.size());
        summary.lastError = formatSqlError("Could not save import batch", db().lastError());
    }
    return summary;
}

std::expected<void, QString> Database::setRating(qint64 id, int stars) {
    QSqlQuery q(db());
    if (!q.prepare("UPDATE videos SET rating=? WHERE id=?")) {
        return std::unexpected(formatSqlError("Could not save video", q.lastError()));
    }
    q.addBindValue(std::clamp(stars, 0, 5));
    q.addBindValue(id);
    if (!q.exec()) {
        return std::unexpected(formatSqlError("Could not save video", q.lastError()));
    }
    if (q.numRowsAffected() == 0) {
        return std::unexpected(AppI18n::tr("Video was not found."));
    }
    return {};
}

std::expected<void, QString> Database::setWatched(qint64 id, bool watched) {
    QSqlQuery q(db());
    if (!q.prepare("UPDATE videos SET watched=? WHERE id=?")) {
        return std::unexpected(formatSqlError("Could not save video", q.lastError()));
    }
    q.addBindValue(watched ? 1 : 0);
    q.addBindValue(id);
    if (!q.exec()) {
        return std::unexpected(formatSqlError("Could not save video", q.lastError()));
    }
    if (q.numRowsAffected() == 0) {
        return std::unexpected(AppI18n::tr("Video was not found."));
    }
    return {};
}

std::expected<int, QString> Database::setRating(const QList<qint64>& ids, int stars) {
    if (ids.isEmpty()) {
        return 0;
    }
    ScopedTransaction tx(db());
    if (!tx.active) {
        return std::unexpected(formatSqlError("Transaction failed", db().lastError()));
    }
    QSqlQuery q(db());
    if (!q.prepare("UPDATE videos SET rating=? WHERE id=?")) {
        return std::unexpected(formatSqlError("Could not save video", q.lastError()));
    }
    const int clamped = std::clamp(stars, 0, 5);
    int updated = 0;
    for (qint64 id : ids) {
        q.bindValue(0, clamped);
        q.bindValue(1, id);
        if (!q.exec()) {
            return std::unexpected(formatSqlError("Could not save video", q.lastError()));
        }
        if (q.numRowsAffected() == 0) {
            return std::unexpected(AppI18n::tr("Video was not found."));
        }
        updated += q.numRowsAffected();
    }
    if (!tx.commit()) {
        return std::unexpected(formatSqlError("Could not save video", db().lastError()));
    }
    return updated;
}

std::expected<int, QString> Database::setWatched(const QList<qint64>& ids, bool watched) {
    if (ids.isEmpty()) {
        return 0;
    }
    ScopedTransaction tx(db());
    if (!tx.active) {
        return std::unexpected(formatSqlError("Transaction failed", db().lastError()));
    }
    QSqlQuery q(db());
    if (!q.prepare("UPDATE videos SET watched=? WHERE id=?")) {
        return std::unexpected(formatSqlError("Could not save video", q.lastError()));
    }
    const int flag = watched ? 1 : 0;
    int updated = 0;
    for (qint64 id : ids) {
        q.bindValue(0, flag);
        q.bindValue(1, id);
        if (!q.exec()) {
            return std::unexpected(formatSqlError("Could not save video", q.lastError()));
        }
        if (q.numRowsAffected() == 0) {
            return std::unexpected(AppI18n::tr("Video was not found."));
        }
        updated += q.numRowsAffected();
    }
    if (!tx.commit()) {
        return std::unexpected(formatSqlError("Could not save video", db().lastError()));
    }
    return updated;
}

std::expected<void, QString> Database::deleteVideo(qint64 id) {
    ScopedTransaction tx(db());
    if (!tx.active) {
        return std::unexpected(formatSqlError("Transaction failed", db().lastError()));
    }
    QSqlQuery q(db());
    if (!q.prepare("DELETE FROM videos WHERE id=?")) {
        return std::unexpected(formatSqlError("Could not remove video", q.lastError()));
    }
    q.addBindValue(id);
    if (!q.exec()) {
        return std::unexpected(formatSqlError("Could not remove video", q.lastError()));
    }
    if (q.numRowsAffected() == 0) {
        return std::unexpected(AppI18n::tr("Video was not found."));
    }
    if (auto res = pruneOrphanColors(); !res) {
        return res;
    }
    if (!tx.commit()) {
        return std::unexpected(formatSqlError("Could not remove video", db().lastError()));
    }
    return {};
}

std::expected<QStringList, QString> Database::deleteVideos(const QList<qint64>& ids) {
    if (ids.isEmpty()) {
        return QStringList{};
    }
    ScopedTransaction tx(db());
    if (!tx.active) {
        return std::unexpected(formatSqlError("Transaction failed", db().lastError()));
    }
    QSqlQuery select(db());
    if (!select.prepare("SELECT hash FROM videos WHERE id=?")) {
        return std::unexpected(formatSqlError("Could not remove video", select.lastError()));
    }
    QSqlQuery del(db());
    if (!del.prepare("DELETE FROM videos WHERE id=?")) {
        return std::unexpected(formatSqlError("Could not remove video", del.lastError()));
    }
    QStringList hashes;
    hashes.reserve(ids.size());
    for (qint64 id : ids) {
        select.bindValue(0, id);
        if (!select.exec()) {
            return std::unexpected(formatSqlError("Could not remove video", select.lastError()));
        }
        if (!select.next()) {
            return std::unexpected(AppI18n::tr("Video was not found."));
        }
        const QString hash = select.value(0).toString();
        del.bindValue(0, id);
        if (!del.exec()) {
            return std::unexpected(formatSqlError("Could not remove video", del.lastError()));
        }
        if (del.numRowsAffected() == 0) {
            return std::unexpected(AppI18n::tr("Video was not found."));
        }
        hashes << hash;
    }
    if (auto res = pruneOrphanColors(); !res) {
        return std::unexpected(res.error());
    }
    if (!tx.commit()) {
        return std::unexpected(formatSqlError("Could not remove video", db().lastError()));
    }
    return hashes;
}

std::expected<void, QString> Database::addTag(qint64 id, const QString& tag) {
    const QString clean = tag.trimmed();
    if (clean.isEmpty()) {
        return std::unexpected(AppI18n::tr("Tag must not be empty."));
    }
    if (clean.contains(',')) {
        return std::unexpected(AppI18n::tr("Tags must not contain commas."));
    }
    const QString norm = normalizeKey(clean);
    if (norm.isEmpty()) {
        return std::unexpected(AppI18n::tr("Tag must not be empty."));
    }
    return exec("INSERT INTO tags(video, t, t_norm) VALUES(?, ?, ?) ON CONFLICT(video, t_norm) DO NOTHING",
                {id, clean, norm});
}

std::expected<int, QString> Database::addTag(const QList<qint64>& ids, const QString& tag) {
    const QString clean = tag.trimmed();
    if (clean.isEmpty()) {
        return std::unexpected(AppI18n::tr("Tag must not be empty."));
    }
    if (clean.contains(',')) {
        return std::unexpected(AppI18n::tr("Tags must not contain commas."));
    }
    const QString norm = normalizeKey(clean);
    if (norm.isEmpty()) {
        return std::unexpected(AppI18n::tr("Tag must not be empty."));
    }
    if (ids.isEmpty()) {
        return 0;
    }
    ScopedTransaction tx(db());
    if (!tx.active) {
        return std::unexpected(formatSqlError("Transaction failed", db().lastError()));
    }
    QSqlQuery q(db());
    if (!q.prepare("INSERT INTO tags(video, t, t_norm) VALUES(?, ?, ?)"
                   " ON CONFLICT(video, t_norm) DO NOTHING")) {
        return std::unexpected(formatSqlError("Could not save tag", q.lastError()));
    }
    int added = 0;
    for (qint64 id : ids) {
        q.bindValue(0, id);
        q.bindValue(1, clean);
        q.bindValue(2, norm);
        if (!q.exec()) {
            return std::unexpected(formatSqlError("Could not save tag", q.lastError()));
        }
        added += q.numRowsAffected();
    }
    if (!tx.commit()) {
        return std::unexpected(formatSqlError("Could not save tag", db().lastError()));
    }
    return added;
}

std::expected<void, QString> Database::removeTag(qint64 id, const QString& tag) {
    const QString norm = normalizeKey(tag);
    if (norm.isEmpty()) {
        return {};
    }
    ScopedTransaction tx(db());
    if (!tx.active) {
        return std::unexpected(formatSqlError("Transaction failed", db().lastError()));
    }
    if (auto res = exec("DELETE FROM tags WHERE video=? AND t_norm=?", {id, norm}); !res) {
        return res;
    }
    if (auto res = pruneOrphanColors(); !res) {
        return res;
    }
    if (!tx.commit()) {
        return std::unexpected(formatSqlError("Could not remove tag", db().lastError()));
    }
    return {};
}

std::expected<int, QString> Database::tagChannel(const QString& channel) {
    QString clean = channel;
    clean.remove(',');
    clean = clean.trimmed();
    const QString norm = normalizeKey(clean);
    if (norm.isEmpty()) {
        return std::unexpected(AppI18n::tr("Channel name does not yield a valid tag."));
    }
    QSqlQuery q(db());
    if (!q.prepare("INSERT INTO tags(video, t, t_norm)"
                   " SELECT id, ?, ? FROM videos WHERE channel=?"
                   " ON CONFLICT(video, t_norm) DO NOTHING")) {
        return std::unexpected(formatSqlError("Channel tag failed", q.lastError()));
    }
    q.addBindValue(clean);
    q.addBindValue(norm);
    q.addBindValue(channel);
    if (!q.exec()) {
        return std::unexpected(formatSqlError("Could not tag channel", q.lastError()));
    }
    return std::max(0, q.numRowsAffected());
}

std::expected<void, QString> Database::renameTag(const QString& oldTag, const QString& newTag) {
    const QString oldNorm = normalizeKey(oldTag);
    const QString cleanNew = newTag.trimmed();
    const QString newNorm = normalizeKey(cleanNew);
    if (oldNorm.isEmpty() || newNorm.isEmpty()) {
        return std::unexpected(AppI18n::tr("Tag name must not be empty."));
    }
    if (cleanNew.contains(',')) {
        return std::unexpected(AppI18n::tr("Tags must not contain commas."));
    }

    ScopedTransaction tx(db());
    if (!tx.active) {
        return std::unexpected(formatSqlError("Transaction failed", db().lastError()));
    }

    if (oldNorm == newNorm) {
        if (auto res = exec("UPDATE tags SET t=? WHERE t_norm=?", {cleanNew, oldNorm}); !res) {
            return res;
        }
    } else {
        // Zusammenführen, falls Ziel-Tag bereits existiert (aber Ziel-Schreibweise nicht ändern,
        // wenn oldTag gar nicht vorkommt)
        if (auto res = exec("INSERT INTO tags(video, t, t_norm)"
                            " SELECT video, ?, ? FROM tags WHERE t_norm=?"
                            " ON CONFLICT(video, t_norm) DO NOTHING",
                            {cleanNew, newNorm, oldNorm});
            !res) {
            return res;
        }
        QSqlQuery delOld(db());
        if (!delOld.prepare("DELETE FROM tags WHERE t_norm=?")) {
            return std::unexpected(formatSqlError("Could not prepare database query", delOld.lastError()));
        }
        delOld.addBindValue(oldNorm);
        if (!delOld.exec()) {
            return std::unexpected(formatSqlError("Database error", delOld.lastError()));
        }
        if (delOld.numRowsAffected() > 0) {
            if (auto res = exec("UPDATE tags SET t=? WHERE t_norm=?", {cleanNew, newNorm}); !res) {
                return res;
            }
            if (auto res = exec("INSERT INTO colors(t_norm, color)"
                                " SELECT ?, color FROM colors WHERE t_norm=?"
                                " ON CONFLICT(t_norm) DO NOTHING",
                                {newNorm, oldNorm});
                !res) {
                return res;
            }
            if (auto res = exec("DELETE FROM colors WHERE t_norm=?", {oldNorm}); !res) {
                return res;
            }
        }
    }

    if (!tx.commit()) {
        return std::unexpected(formatSqlError("Could not rename tag", db().lastError()));
    }
    return {};
}

std::expected<void, QString> Database::deleteTag(const QString& tag) {
    const QString norm = normalizeKey(tag);
    if (norm.isEmpty()) {
        return {};
    }
    ScopedTransaction tx(db());
    if (!tx.active) {
        return std::unexpected(formatSqlError("Transaction failed", db().lastError()));
    }
    if (auto res = exec("DELETE FROM tags WHERE t_norm=?", {norm}); !res) {
        return res;
    }
    if (auto res = exec("DELETE FROM colors WHERE t_norm=?", {norm}); !res) {
        return res;
    }
    if (!tx.commit()) {
        return std::unexpected(formatSqlError("Could not delete tag", db().lastError()));
    }
    return {};
}

std::expected<void, QString> Database::setColor(const QString& tag, const QString& color) {
    const QString norm = normalizeKey(tag);
    const QString cleanColor = color.trimmed().toLower();
    if (norm.isEmpty()) {
        return std::unexpected(AppI18n::tr("Tag must not be empty."));
    }
    if (!isValidHexColor(cleanColor)) {
        return std::unexpected(AppI18n::tr("Invalid color value: ") + color);
    }
    return exec("INSERT OR REPLACE INTO colors(t_norm, color) VALUES(?, ?)", {norm, cleanColor});
}

std::expected<qint64, QString> Database::createPlaylist(const QString& name) {
    const QString clean = name.trimmed();
    const QString norm = normalizeKey(clean);
    if (norm.isEmpty()) {
        return std::unexpected(AppI18n::tr("Playlist name must not be empty."));
    }
    ScopedTransaction tx(db());
    if (!tx.active) {
        return std::unexpected(formatSqlError("Transaction failed", db().lastError()));
    }
    QSqlQuery check(db());
    if (!check.prepare("SELECT 1 FROM playlists WHERE name_norm=?")) {
        return std::unexpected(formatSqlError("Playlist check failed", check.lastError()));
    }
    check.addBindValue(norm);
    if (!check.exec()) {
        return std::unexpected(formatSqlError("Playlist check failed", check.lastError()));
    }
    if (check.next()) {
        return std::unexpected(AppI18n::tr("This playlist already exists: ") + clean);
    }
    QSqlQuery ins(db());
    if (!ins.prepare("INSERT INTO playlists(name, name_norm) VALUES(?, ?)")) {
        return std::unexpected(formatSqlError("Could not create playlist", ins.lastError()));
    }
    ins.addBindValue(clean);
    ins.addBindValue(norm);
    if (!ins.exec()) {
        return std::unexpected(formatSqlError("Could not create playlist", ins.lastError()));
    }
    const qint64 newId = ins.lastInsertId().toLongLong();
    if (!tx.commit()) {
        return std::unexpected(formatSqlError("Could not create playlist", db().lastError()));
    }
    return newId;
}

std::expected<void, QString> Database::renamePlaylist(qint64 playlist, const QString& name) {
    const QString clean = name.trimmed();
    const QString norm = normalizeKey(clean);
    if (norm.isEmpty()) {
        return std::unexpected(AppI18n::tr("Playlist name must not be empty."));
    }
    ScopedTransaction tx(db());
    if (!tx.active) {
        return std::unexpected(formatSqlError("Transaction failed", db().lastError()));
    }
    QSqlQuery check(db());
    if (!check.prepare("SELECT 1 FROM playlists WHERE name_norm=? AND id<>?")) {
        return std::unexpected(formatSqlError("Playlist check failed", check.lastError()));
    }
    check.addBindValue(norm);
    check.addBindValue(playlist);
    if (!check.exec()) {
        return std::unexpected(formatSqlError("Playlist check failed", check.lastError()));
    }
    if (check.next()) {
        return std::unexpected(AppI18n::tr("This playlist already exists: ") + clean);
    }
    QSqlQuery upd(db());
    if (!upd.prepare("UPDATE playlists SET name=?, name_norm=? WHERE id=?")) {
        return std::unexpected(formatSqlError("Could not rename playlist", upd.lastError()));
    }
    upd.addBindValue(clean);
    upd.addBindValue(norm);
    upd.addBindValue(playlist);
    if (!upd.exec()) {
        return std::unexpected(formatSqlError("Could not rename playlist", upd.lastError()));
    }
    if (upd.numRowsAffected() == 0) {
        return std::unexpected(AppI18n::tr("Playlist was not found."));
    }
    if (!tx.commit()) {
        return std::unexpected(formatSqlError("Could not rename playlist", db().lastError()));
    }
    return {};
}

std::expected<void, QString> Database::deletePlaylist(qint64 playlist) {
    // Nur die Liste und ihre Zuordnungen (per FK ON DELETE CASCADE); Videos bleiben erhalten
    return exec("DELETE FROM playlists WHERE id=?", {playlist});
}

std::expected<bool, QString> Database::addToPlaylist(qint64 playlist, qint64 video) {
    QSqlQuery q(db());
    if (!q.prepare("INSERT INTO items(playlist, video, pos)"
                   " SELECT ?, ?, coalesce(max(pos), -1) + 1 FROM items WHERE playlist=?"
                   " ON CONFLICT(playlist, video) DO NOTHING")) {
        return std::unexpected(formatSqlError("Playlist entry failed", q.lastError()));
    }
    q.addBindValue(playlist);
    q.addBindValue(video);
    q.addBindValue(playlist);
    if (!q.exec()) {
        return std::unexpected(formatSqlError("Could not add video to playlist", q.lastError()));
    }
    return q.numRowsAffected() > 0;
}

std::expected<int, QString> Database::addToPlaylist(qint64 playlist, const QList<qint64>& ids) {
    if (ids.isEmpty()) {
        return 0;
    }
    ScopedTransaction tx(db());
    if (!tx.active) {
        return std::unexpected(formatSqlError("Transaction failed", db().lastError()));
    }
    QSqlQuery check(db());
    if (!check.prepare("SELECT 1 FROM playlists WHERE id=?")) {
        return std::unexpected(formatSqlError("Playlist check failed", check.lastError()));
    }
    check.bindValue(0, playlist);
    if (!check.exec()) {
        return std::unexpected(formatSqlError("Playlist check failed", check.lastError()));
    }
    if (!check.next()) {
        return std::unexpected(AppI18n::tr("Playlist was not found."));
    }
    QSqlQuery q(db());
    if (!q.prepare("INSERT INTO items(playlist, video, pos)"
                   " SELECT ?, ?, coalesce(max(pos), -1) + 1 FROM items WHERE playlist=?"
                   " ON CONFLICT(playlist, video) DO NOTHING")) {
        return std::unexpected(formatSqlError("Playlist entry failed", q.lastError()));
    }
    int added = 0;
    for (qint64 id : ids) {
        q.bindValue(0, playlist);
        q.bindValue(1, id);
        q.bindValue(2, playlist);
        if (!q.exec()) {
            return std::unexpected(formatSqlError("Could not add video to playlist", q.lastError()));
        }
        added += q.numRowsAffected();
    }
    if (!tx.commit()) {
        return std::unexpected(formatSqlError("Could not add video to playlist", db().lastError()));
    }
    return added;
}

std::expected<void, QString> Database::removeFromPlaylist(qint64 playlist, qint64 video) {
    QSqlQuery q(db());
    if (!q.prepare("DELETE FROM items WHERE playlist=? AND video=?")) {
        return std::unexpected(formatSqlError("Could not remove video from playlist", q.lastError()));
    }
    q.addBindValue(playlist);
    q.addBindValue(video);
    if (!q.exec()) {
        return std::unexpected(formatSqlError("Could not remove video from playlist", q.lastError()));
    }
    if (q.numRowsAffected() == 0) {
        return std::unexpected(AppI18n::tr("Video was not found in this playlist."));
    }
    return {};
}

std::expected<int, QString> Database::removeFromPlaylist(qint64 playlist, const QList<qint64>& ids) {
    if (ids.isEmpty()) {
        return 0;
    }
    ScopedTransaction tx(db());
    if (!tx.active) {
        return std::unexpected(formatSqlError("Transaction failed", db().lastError()));
    }
    QSqlQuery check(db());
    if (!check.prepare("SELECT 1 FROM playlists WHERE id=?")) {
        return std::unexpected(formatSqlError("Playlist check failed", check.lastError()));
    }
    check.bindValue(0, playlist);
    if (!check.exec()) {
        return std::unexpected(formatSqlError("Playlist check failed", check.lastError()));
    }
    if (!check.next()) {
        return std::unexpected(AppI18n::tr("Playlist was not found."));
    }
    QSqlQuery q(db());
    if (!q.prepare("DELETE FROM items WHERE playlist=? AND video=?")) {
        return std::unexpected(formatSqlError("Could not remove video from playlist", q.lastError()));
    }
    int removed = 0;
    for (qint64 id : ids) {
        q.bindValue(0, playlist);
        q.bindValue(1, id);
        if (!q.exec()) {
            return std::unexpected(formatSqlError("Could not remove video from playlist", q.lastError()));
        }
        if (q.numRowsAffected() == 0) {
            return std::unexpected(AppI18n::tr("Video was not found in this playlist."));
        }
        removed += q.numRowsAffected();
    }
    if (!tx.commit()) {
        return std::unexpected(formatSqlError("Could not remove video from playlist", db().lastError()));
    }
    return removed;
}

std::expected<bool, QString> Database::moveInPlaylist(qint64 playlist, qint64 video, int delta) {
    ScopedTransaction tx(db());
    if (!tx.active) {
        return std::unexpected(formatSqlError("Transaction failed", db().lastError()));
    }
    QSqlQuery q(db());
    if (!q.prepare("SELECT video, pos FROM items WHERE playlist=? ORDER BY pos ASC, video ASC")) {
        return std::unexpected(formatSqlError("Could not read playlist", q.lastError()));
    }
    q.addBindValue(playlist);
    if (!q.exec()) {
        return std::unexpected(formatSqlError("Could not read playlist", q.lastError()));
    }
    QList<qint64> ids;
    QList<qint64> positions;
    while (q.next()) {
        ids << q.value(0).toLongLong();
        positions << q.value(1).toLongLong();
    }
    const qsizetype from = ids.indexOf(video);
    const qsizetype to = from + static_cast<qsizetype>(delta);
    if (from < 0 || to < 0 || to >= ids.size() || from == to) {
        return false;
    }

    auto updatePosition = [&](qint64 newPos, qint64 targetVideo) -> std::expected<void, QString> {
        QSqlQuery update(db());
        if (!update.prepare("UPDATE items SET pos=? WHERE playlist=? AND video=?")) {
            return std::unexpected(formatSqlError("Could not save order", update.lastError()));
        }
        update.addBindValue(newPos);
        update.addBindValue(playlist);
        update.addBindValue(targetVideo);
        if (!update.exec()) {
            return std::unexpected(formatSqlError("Could not save order", update.lastError()));
        }
        if (update.numRowsAffected() == 0) {
            return std::unexpected(AppI18n::tr("Video was not found in this playlist."));
        }
        return {};
    };

    if (positions.at(from) == positions.at(to)) {
        // Legacy rows with tied positions need a full renumber to fix their order.
        ids.swapItemsAt(from, to);
        for (qsizetype i = 0; i < ids.size(); ++i) {
            if (auto res = updatePosition(static_cast<qint64>(i), ids.at(i)); !res) {
                return std::unexpected(res.error());
            }
        }
    } else {
        if (auto res = updatePosition(positions.at(to), ids.at(from)); !res) {
            return std::unexpected(res.error());
        }
        if (auto res = updatePosition(positions.at(from), ids.at(to)); !res) {
            return std::unexpected(res.error());
        }
    }
    if (!tx.commit()) {
        return std::unexpected(formatSqlError("Could not save order", db().lastError()));
    }
    return true;
}

std::expected<QList<QPair<qint64, QString>>, QString> Database::videoPaths() const {
    if (!isOpen()) {
        return std::unexpected(AppI18n::tr("No library open."));
    }
    QSqlQuery q(db());
    if (!q.exec("SELECT id, path FROM videos ORDER BY id")) {
        return std::unexpected(formatSqlError("Could not load video", q.lastError()));
    }
    QList<QPair<qint64, QString>> out;
    while (q.next()) {
        out.append({q.value(0).toLongLong(), q.value(1).toString()});
    }
    return out;
}

std::expected<int, QString> Database::setFileMissing(const QHash<qint64, bool>& states) {
    if (!isOpen()) {
        return std::unexpected(AppI18n::tr("No library open."));
    }
    if (states.isEmpty()) {
        return 0;
    }
    ScopedTransaction tx(db());
    if (!tx.active) {
        return std::unexpected(formatSqlError("Transaction failed", db().lastError()));
    }
    QSqlQuery q(db());
    if (!q.prepare("UPDATE videos SET file_missing=? WHERE id=? AND file_missing<>?")) {
        return std::unexpected(formatSqlError("Could not save video", q.lastError()));
    }
    int changed = 0;
    for (auto it = states.cbegin(); it != states.cend(); ++it) {
        const int flag = it.value() ? 1 : 0;
        q.bindValue(0, flag);
        q.bindValue(1, it.key());
        q.bindValue(2, flag);
        if (!q.exec()) {
            return std::unexpected(formatSqlError("Could not save video", q.lastError()));
        }
        changed += q.numRowsAffected();
    }
    if (!tx.commit()) {
        return std::unexpected(formatSqlError("Transaction failed", db().lastError()));
    }
    return changed;
}

std::expected<DeletedVideoSnapshot, QString> Database::snapshotForDelete(const QList<qint64>& ids) const {
    DeletedVideoSnapshot snap;
    if (!isOpen()) {
        return std::unexpected(AppI18n::tr("No library open."));
    }
    for (qint64 id : ids) {
        auto row = videoById(id);
        if (!row) {
            return std::unexpected(row.error());
        }
        if (row->isEmpty()) {
            return std::unexpected(AppI18n::tr("Video was not found."));
        }
        QVariantMap video = *row;
        video.remove("tags");
        snap.videos.append(video);

        QSqlQuery tagQuery(db());
        if (!tagQuery.prepare("SELECT t FROM tags WHERE video=? ORDER BY t_norm ASC")) {
            return std::unexpected(formatSqlError("Could not load video", tagQuery.lastError()));
        }
        tagQuery.addBindValue(id);
        if (!tagQuery.exec()) {
            return std::unexpected(formatSqlError("Could not load video", tagQuery.lastError()));
        }
        QStringList tagList;
        while (tagQuery.next()) {
            tagList.append(tagQuery.value(0).toString());
        }
        if (!tagList.isEmpty()) {
            snap.tags.insert(id, tagList);
        }

        QSqlQuery itemQuery(db());
        if (!itemQuery.prepare(
                "SELECT playlist, pos FROM items WHERE video=? ORDER BY playlist ASC, pos ASC")) {
            return std::unexpected(formatSqlError("Could not load video", itemQuery.lastError()));
        }
        itemQuery.addBindValue(id);
        if (!itemQuery.exec()) {
            return std::unexpected(formatSqlError("Could not load video", itemQuery.lastError()));
        }
        QList<QPair<qint64, int>> memberships;
        while (itemQuery.next()) {
            memberships.append({itemQuery.value(0).toLongLong(), itemQuery.value(1).toInt()});
        }
        if (!memberships.isEmpty()) {
            snap.playlists.insert(id, memberships);
        }

        QSqlQuery colorQuery(db());
        if (!colorQuery.prepare(
                "SELECT c.t_norm, c.color FROM colors c JOIN tags t ON t.t_norm=c.t_norm WHERE t.video=?")) {
            return std::unexpected(formatSqlError("Could not load video", colorQuery.lastError()));
        }
        colorQuery.addBindValue(id);
        if (!colorQuery.exec()) {
            return std::unexpected(formatSqlError("Could not load video", colorQuery.lastError()));
        }
        while (colorQuery.next()) {
            snap.colors.insert(colorQuery.value(0).toString(), colorQuery.value(1).toString());
        }
    }
    return snap;
}

std::expected<void, QString> Database::restoreDeleteSnapshot(const DeletedVideoSnapshot& snapshot) {
    if (!isOpen()) {
        return std::unexpected(AppI18n::tr("No library open."));
    }
    if (snapshot.videos.isEmpty()) {
        return {};
    }
    ScopedTransaction tx(db());
    if (!tx.active) {
        return std::unexpected(formatSqlError("Transaction failed", db().lastError()));
    }
    auto textValue = [](const QVariant& value) { return value.isNull() ? QString() : value.toString(); };
    QSqlQuery videoIns(db());
    if (!videoIns.prepare(
            "INSERT INTO videos(id, path, hash, title, channel, description, video_id, source_url,"
            " duration, width, height, fps, size, rating, watched, imported, file_missing)"
            " VALUES(?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?,?)")) {
        return std::unexpected(formatSqlError("Could not restore video", videoIns.lastError()));
    }
    for (const QVariantMap& row : snapshot.videos) {
        const qint64 id = row.value("id").toLongLong();
        videoIns.bindValue(0, id);
        videoIns.bindValue(1, textValue(row.value("path")));
        videoIns.bindValue(2, textValue(row.value("hash")));
        videoIns.bindValue(3, textValue(row.value("title")));
        videoIns.bindValue(4, textValue(row.value("channel")));
        videoIns.bindValue(5, textValue(row.value("description")));
        videoIns.bindValue(6, textValue(row.value("video_id")));
        videoIns.bindValue(7, textValue(row.value("source_url")));
        videoIns.bindValue(8, row.value("duration"));
        videoIns.bindValue(9, row.value("width"));
        videoIns.bindValue(10, row.value("height"));
        videoIns.bindValue(11, row.value("fps"));
        videoIns.bindValue(12, row.value("size"));
        videoIns.bindValue(13, row.value("rating"));
        videoIns.bindValue(14, row.value("watched"));
        videoIns.bindValue(15, textValue(row.value("imported")));
        videoIns.bindValue(16, row.value("missing").toInt());
        if (!videoIns.exec()) {
            return std::unexpected(formatSqlError("Could not restore video", videoIns.lastError()));
        }

        QSqlQuery tagIns(db());
        if (!tagIns.prepare("INSERT OR IGNORE INTO tags(video, t, t_norm) VALUES(?,?,?)")) {
            return std::unexpected(formatSqlError("Could not restore video", tagIns.lastError()));
        }
        for (const QString& tag : snapshot.tags.value(id)) {
            tagIns.bindValue(0, id);
            tagIns.bindValue(1, tag);
            tagIns.bindValue(2, normalizeKey(tag));
            if (!tagIns.exec()) {
                return std::unexpected(formatSqlError("Could not restore video", tagIns.lastError()));
            }
        }

        QSqlQuery itemIns(db());
        if (!itemIns.prepare("INSERT OR IGNORE INTO items(playlist, video, pos) SELECT ?, ?, ? "
                             "WHERE EXISTS(SELECT 1 FROM playlists WHERE id=?) "
                             "AND EXISTS(SELECT 1 FROM videos WHERE id=?)")) {
            return std::unexpected(formatSqlError("Could not restore video", itemIns.lastError()));
        }
        for (const auto& membership : snapshot.playlists.value(id)) {
            itemIns.bindValue(0, membership.first);
            itemIns.bindValue(1, id);
            itemIns.bindValue(2, membership.second);
            itemIns.bindValue(3, membership.first);
            itemIns.bindValue(4, id);
            if (!itemIns.exec()) {
                return std::unexpected(formatSqlError("Could not restore video", itemIns.lastError()));
            }
        }
    }
    QSqlQuery colorIns(db());
    if (!colorIns.prepare("INSERT OR IGNORE INTO colors(t_norm, color) VALUES(?,?)")) {
        return std::unexpected(formatSqlError("Could not restore video", colorIns.lastError()));
    }
    for (auto it = snapshot.colors.cbegin(); it != snapshot.colors.cend(); ++it) {
        colorIns.bindValue(0, it.key());
        colorIns.bindValue(1, it.value());
        if (!colorIns.exec()) {
            return std::unexpected(formatSqlError("Could not restore video", colorIns.lastError()));
        }
    }
    if (!tx.commit()) {
        return std::unexpected(formatSqlError("Transaction failed", db().lastError()));
    }
    return {};
}

std::expected<void, QString> Database::checkIntegrity() const {
    if (auto res = exec("INSERT INTO fts(fts) VALUES('integrity-check')"); !res) {
        return res;
    }
    QSqlQuery fk(db());
    if (!fk.exec("PRAGMA foreign_key_check")) {
        return std::unexpected(formatSqlError("Foreign key check failed", fk.lastError()));
    }
    if (fk.next()) {
        return std::unexpected(AppI18n::tr("Foreign key integrity violation detected."));
    }
    return {};
}
