#include "app_i18n.hpp"
#include "database.hpp"
#include "database_internal.hpp"

#include <QDebug>
#include <QFileInfo>
#include <QRegularExpression>
#include <QSet>
#include <QSqlError>
#include <QSqlQuery>
#include <algorithm>
#include <array>

namespace {

using DatabaseInternal::formatSqlError;
using DatabaseInternal::isValidHexColor;
using DatabaseInternal::ScopedTransaction;

QString uniquePlaylistName(const QString& base, QSet<QString>& usedNorms) {
    QString candidate = base.trimmed();
    if (candidate.isEmpty())
        candidate = "Playlist";
    QString norm = normalizeKey(candidate);
    if (!usedNorms.contains(norm)) {
        usedNorms.insert(norm);
        return candidate;
    }
    for (int suffix = 2;; ++suffix) {
        const QString next = QString("%1 (%2)").arg(candidate, QString::number(suffix));
        norm = normalizeKey(next);
        if (!usedNorms.contains(norm)) {
            usedNorms.insert(norm);
            return next;
        }
    }
}

} // namespace

std::expected<void, QString> Database::ensureVideoSourceColumns() const {
    auto hasVideoId = videoColumnExists(QStringLiteral("video_id"));
    if (!hasVideoId) {
        return std::unexpected(hasVideoId.error());
    }
    if (!*hasVideoId) {
        if (auto res = exec("ALTER TABLE videos ADD COLUMN video_id TEXT NOT NULL DEFAULT ''"); !res) {
            return res;
        }
    }
    auto hasSourceUrl = videoColumnExists(QStringLiteral("source_url"));
    if (!hasSourceUrl) {
        return std::unexpected(hasSourceUrl.error());
    }
    if (!*hasSourceUrl) {
        if (auto res = exec("ALTER TABLE videos ADD COLUMN source_url TEXT NOT NULL DEFAULT ''"); !res) {
            return res;
        }
    }
    return {};
}

std::expected<void, QString> Database::ensureVideoMissingColumn() const {
    auto hasMissing = videoColumnExists(QStringLiteral("file_missing"));
    if (!hasMissing) {
        return std::unexpected(hasMissing.error());
    }
    if (!*hasMissing) {
        if (auto res = exec("ALTER TABLE videos ADD COLUMN file_missing INTEGER NOT NULL DEFAULT 0"); !res) {
            return res;
        }
    }
    return {};
}

std::expected<void, QString> Database::open(const QString& filePath) {
    close();
    bool driverMissing = false;
    QString openError;
    {
        QSqlDatabase conn = QSqlDatabase::addDatabase("QSQLITE", m_connectionName);
        if (!conn.isValid()) {
            driverMissing = true;
        } else {
            conn.setDatabaseName(filePath);
            if (!conn.open()) {
                openError = formatSqlError("Could not open database", conn.lastError());
            }
        }
    }
    if (driverMissing) {
        close();
        return std::unexpected(AppI18n::tr("SQLite driver (QSQLITE) is not available."));
    }
    if (!openError.isEmpty()) {
        close();
        return std::unexpected(openError);
    }
    if (auto res = exec("PRAGMA busy_timeout = 5000"); !res) {
        close();
        return res;
    }
    if (filePath != ":memory:") {
        const QFileInfo dbInfo(filePath);
        const QFileInfo dirInfo(dbInfo.absolutePath());
        if (dirInfo.isWritable() && (!dbInfo.exists() || dbInfo.isWritable())) {
            if (auto res = exec("PRAGMA journal_mode = WAL"); !res) {
                close();
                return res;
            }
        }
    }
    if (auto res = migrate(); !res) {
        close();
        return res;
    }
    if (auto res = exec("PRAGMA foreign_keys = ON"); !res) {
        close();
        return res;
    }
    return {};
}

std::expected<void, QString> Database::createSchemaV1Tables(bool asNew) const {
    const QStringList statements = asNew ? QStringList{
        QStringLiteral("CREATE TABLE IF NOT EXISTS tags_new("
                       " video INTEGER NOT NULL REFERENCES videos(id) ON DELETE CASCADE,"
                       " t TEXT NOT NULL,"
                       " t_norm TEXT NOT NULL,"
                       " UNIQUE(video, t_norm))"),
        QStringLiteral("CREATE TABLE IF NOT EXISTS colors_new("
                       " t_norm TEXT PRIMARY KEY,"
                       " color TEXT NOT NULL)"),
        QStringLiteral("CREATE TABLE IF NOT EXISTS playlists_new("
                       " id INTEGER PRIMARY KEY,"
                       " name TEXT NOT NULL,"
                       " name_norm TEXT NOT NULL UNIQUE)"),
        QStringLiteral("CREATE TABLE IF NOT EXISTS items_new("
                       " playlist INTEGER NOT NULL REFERENCES playlists(id) ON DELETE CASCADE,"
                       " video INTEGER NOT NULL REFERENCES videos(id) ON DELETE CASCADE,"
                       " pos INTEGER NOT NULL,"
                       " UNIQUE(playlist, video))"),
    } : QStringList{
        QStringLiteral("CREATE TABLE IF NOT EXISTS tags("
                       " video INTEGER NOT NULL REFERENCES videos(id) ON DELETE CASCADE,"
                       " t TEXT NOT NULL,"
                       " t_norm TEXT NOT NULL,"
                       " UNIQUE(video, t_norm))"),
        QStringLiteral("CREATE TABLE IF NOT EXISTS colors("
                       " t_norm TEXT PRIMARY KEY,"
                       " color TEXT NOT NULL)"),
        QStringLiteral("CREATE TABLE IF NOT EXISTS playlists("
                       " id INTEGER PRIMARY KEY,"
                       " name TEXT NOT NULL,"
                       " name_norm TEXT NOT NULL UNIQUE)"),
        QStringLiteral("CREATE TABLE IF NOT EXISTS items("
                       " playlist INTEGER NOT NULL REFERENCES playlists(id) ON DELETE CASCADE,"
                       " video INTEGER NOT NULL REFERENCES videos(id) ON DELETE CASCADE,"
                       " pos INTEGER NOT NULL,"
                       " UNIQUE(playlist, video))"),
    };
    for (const QString& sql : statements) {
        if (auto res = exec(sql); !res) {
            return res;
        }
    }
    return {};
}

std::expected<void, QString> Database::createIndexesAndFts(bool rebuildFts) const {
    QStringList statements = {
        "CREATE INDEX IF NOT EXISTS idx_tags_norm ON tags(t_norm)",
        "CREATE INDEX IF NOT EXISTS idx_tags_video ON tags(video)",
        "CREATE INDEX IF NOT EXISTS idx_videos_channel ON videos(channel)",
        "CREATE INDEX IF NOT EXISTS idx_videos_imported ON videos(imported)",
        "CREATE INDEX IF NOT EXISTS idx_videos_watched_imported ON videos(watched, imported DESC)",
        "CREATE INDEX IF NOT EXISTS idx_videos_rating_imported ON videos(rating, imported DESC)",
        "CREATE INDEX IF NOT EXISTS idx_items_playlist_pos ON items(playlist, pos)",
        "CREATE VIRTUAL TABLE IF NOT EXISTS fts USING fts5("
        " title, channel, description,"
        " content='videos', content_rowid='id',"
        " tokenize='unicode61 remove_diacritics 2')",
        "CREATE TRIGGER IF NOT EXISTS videos_ai AFTER INSERT ON videos BEGIN"
        " INSERT INTO fts(rowid, title, channel, description)"
        " VALUES(new.id, new.title, new.channel, new.description); END",
        "CREATE TRIGGER IF NOT EXISTS videos_ad AFTER DELETE ON videos BEGIN"
        " INSERT INTO fts(fts, rowid, title, channel, description)"
        " VALUES('delete', old.id, old.title, old.channel, old.description); END",
        "CREATE TRIGGER IF NOT EXISTS videos_au AFTER UPDATE OF title, channel, description ON videos BEGIN"
        " INSERT INTO fts(fts, rowid, title, channel, description)"
        " VALUES('delete', old.id, old.title, old.channel, old.description);"
        " INSERT INTO fts(rowid, title, channel, description)"
        " VALUES(new.id, new.title, new.channel, new.description); END",
    };
    auto hasVideoId = videoColumnExists(QStringLiteral("video_id"));
    if (!hasVideoId) {
        return std::unexpected(hasVideoId.error());
    }
    if (*hasVideoId) {
        statements.prepend(
            "CREATE INDEX IF NOT EXISTS idx_videos_video_id ON videos(video_id) WHERE video_id <> ''");
    }
    auto hasMissing = videoColumnExists(QStringLiteral("file_missing"));
    if (!hasMissing) {
        return std::unexpected(hasMissing.error());
    }
    if (*hasMissing) {
        statements.prepend("CREATE INDEX IF NOT EXISTS idx_videos_file_missing ON videos(file_missing)");
    }
    for (const QString& sql : statements) {
        if (auto res = exec(sql); !res) {
            return res;
        }
    }
    if (rebuildFts) {
        if (auto res = exec("INSERT INTO fts(fts) VALUES('rebuild')"); !res) {
            return res;
        }
    }
    return {};
}

std::expected<bool, QString> Database::hasRequiredSchemaObjects() const {
    for (const char* column : {"video_id", "source_url", "file_missing"}) {
        auto exists = videoColumnExists(QString::fromLatin1(column));
        if (!exists) {
            return std::unexpected(exists.error());
        }
        if (!*exists) {
            return false;
        }
    }
    struct SchemaObject {
        const char* type;
        const char* name;
    };
    static constexpr std::array<SchemaObject, 18> kRequired{{
        {"index", "idx_tags_norm"},
        {"index", "idx_tags_video"},
        {"index", "idx_videos_channel"},
        {"index", "idx_videos_imported"},
        {"index", "idx_videos_watched_imported"},
        {"index", "idx_videos_rating_imported"},
        {"index", "idx_videos_video_id"},
        {"index", "idx_videos_file_missing"},
        {"index", "idx_items_playlist_pos"},
        {"table", "videos"},
        {"table", "tags"},
        {"table", "colors"},
        {"table", "playlists"},
        {"table", "items"},
        {"table", "fts"},
        {"trigger", "videos_ai"},
        {"trigger", "videos_ad"},
        {"trigger", "videos_au"},
    }};
    QSqlQuery q(db());
    if (!q.exec("SELECT type, name FROM sqlite_master")) {
        return std::unexpected(formatSqlError("Could not read database schema", q.lastError()));
    }
    QSet<QString> present;
    while (q.next()) {
        present.insert(q.value(0).toString() + QLatin1Char(':') + q.value(1).toString());
    }
    return std::ranges::all_of(kRequired, [&present](const SchemaObject& object) {
        return present.contains(QString::fromLatin1(object.type) + QLatin1Char(':') +
                                QString::fromLatin1(object.name));
    });
}

std::expected<void, QString> Database::migrate() {
    int version = 0;
    {
        QSqlQuery q(db());
        if (!q.exec("PRAGMA user_version") || !q.next()) {
            return std::unexpected(formatSqlError("Could not read schema version", q.lastError()));
        }
        version = q.value(0).toInt();
    }
    if (version < 0) {
        return std::unexpected(AppI18n::tr("Invalid database schema version (%1).").arg(version));
    }
    if (version > kSchemaVersion) {
        return std::unexpected(
            AppI18n::tr("Database schema (version %1) is newer than this Filmspind version (supports %2).")
                .arg(version)
                .arg(kSchemaVersion));
    }
    if (version == 0) {
        if (auto res = migrateToV1(); !res) {
            return res;
        }
        version = 1;
    }
    if (version == 1) {
        for (const char* core : {"videos", "tags", "colors", "playlists", "items"}) {
            if (!tableExists(QLatin1StringView(core))) {
                return std::unexpected(AppI18n::tr("Database schema is incomplete (missing table: %1).")
                                           .arg(QLatin1StringView(core)));
            }
        }
        if (auto res = migrateToV2(); !res) {
            return res;
        }
        version = 2;
    }
    if (version == 2) {
        if (auto res = migrateToV3(); !res) {
            return res;
        }
        version = 3;
    }
    if (version == 3) {
        if (auto res = migrateToV4(); !res) {
            return res;
        }
    }
    // Nur bei fehlenden Objekten schreiben (hält Read-only-Datenbanken schreibfrei)
    auto schemaOk = hasRequiredSchemaObjects();
    if (!schemaOk) {
        return std::unexpected(schemaOk.error());
    }
    if (*schemaOk) {
        return {};
    }
    for (const char* core : {"videos", "tags", "colors", "playlists", "items"}) {
        if (!tableExists(QLatin1StringView(core))) {
            return std::unexpected(AppI18n::tr("Database schema is incomplete (missing table: %1).")
                                       .arg(QLatin1StringView(core)));
        }
    }
    if (auto res = ensureVideoSourceColumns(); !res) {
        return res;
    }
    if (auto res = ensureVideoMissingColumn(); !res) {
        return res;
    }
    const bool needRebuildFts = !tableExists("fts");
    return createIndexesAndFts(needRebuildFts);
}

std::expected<void, QString> Database::migrateToV1() {
    const bool upgrading = tableExists("videos");
    if (auto res = exec("PRAGMA foreign_keys = OFF"); !res) {
        return res;
    }

    ScopedTransaction tx(db());
    if (!tx.active) {
        return std::unexpected(formatSqlError("Could not start migration transaction", db().lastError()));
    }

    const char* createVideos = "CREATE TABLE IF NOT EXISTS videos("
                               " id INTEGER PRIMARY KEY,"
                               " path TEXT NOT NULL UNIQUE,"
                               " hash TEXT NOT NULL UNIQUE,"
                               " title TEXT NOT NULL DEFAULT '',"
                               " channel TEXT NOT NULL DEFAULT '',"
                               " description TEXT NOT NULL DEFAULT '',"
                               " duration REAL NOT NULL DEFAULT 0,"
                               " width INTEGER NOT NULL DEFAULT 0,"
                               " height INTEGER NOT NULL DEFAULT 0,"
                               " fps REAL NOT NULL DEFAULT 0,"
                               " size INTEGER NOT NULL DEFAULT 0,"
                               " rating INTEGER NOT NULL DEFAULT 0,"
                               " watched INTEGER NOT NULL DEFAULT 0,"
                               " file_missing INTEGER NOT NULL DEFAULT 0,"
                               " imported TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP)";
    if (auto res = exec(createVideos); !res) {
        return res;
    }

    if (upgrading) {
        if (auto res = createSchemaV1Tables(true); !res) {
            return res;
        }

        if (tableExists("tags")) {
            {
                QSqlQuery read(db());
                if (!read.exec(
                        "SELECT video, t FROM tags WHERE video IN (SELECT id FROM videos) ORDER BY rowid")) {
                    return std::unexpected(formatSqlError("Could not migrate tags", read.lastError()));
                }
                QSqlQuery ins(db());
                if (!ins.prepare("INSERT INTO tags_new(video, t, t_norm) VALUES(?, ?, ?)"
                                 " ON CONFLICT(video, t_norm) DO NOTHING")) {
                    return std::unexpected(
                        formatSqlError("Could not prepare tag migration", ins.lastError()));
                }
                while (read.next()) {
                    QString clean = read.value(1).toString();
                    clean.remove(',');
                    clean = clean.trimmed();
                    const QString norm = normalizeKey(clean);
                    if (norm.isEmpty()) {
                        continue;
                    }
                    ins.addBindValue(read.value(0).toLongLong());
                    ins.addBindValue(clean);
                    ins.addBindValue(norm);
                    if (!ins.exec()) {
                        return std::unexpected(formatSqlError("Tag migration failed", ins.lastError()));
                    }
                }
            }
            if (auto res = exec("DROP TABLE tags"); !res) {
                return res;
            }
        }
        if (auto res = exec("ALTER TABLE tags_new RENAME TO tags"); !res) {
            return res;
        }

        if (tableExists("colors")) {
            {
                QSqlQuery read(db());
                if (!read.exec("SELECT t, color FROM colors")) {
                    return std::unexpected(formatSqlError("Could not migrate colors", read.lastError()));
                }
                QSqlQuery ins(db());
                if (!ins.prepare("INSERT INTO colors_new(t_norm, color) VALUES(?, ?)"
                                 " ON CONFLICT(t_norm) DO NOTHING")) {
                    return std::unexpected(
                        formatSqlError("Could not prepare color migration", ins.lastError()));
                }
                while (read.next()) {
                    const QString norm = normalizeKey(read.value(0).toString());
                    const QString color = read.value(1).toString().trimmed();
                    if (norm.isEmpty() || !isValidHexColor(color)) {
                        continue;
                    }
                    ins.addBindValue(norm);
                    ins.addBindValue(color);
                    if (!ins.exec()) {
                        return std::unexpected(formatSqlError("Color migration failed", ins.lastError()));
                    }
                }
            }
            if (auto res = exec("DROP TABLE colors"); !res) {
                return res;
            }
        }
        if (auto res = exec("ALTER TABLE colors_new RENAME TO colors"); !res) {
            return res;
        }

        if (tableExists("playlists")) {
            {
                QSqlQuery read(db());
                if (!read.exec("SELECT id, name FROM playlists ORDER BY id")) {
                    return std::unexpected(formatSqlError("Could not migrate playlists", read.lastError()));
                }
                QSet<QString> usedNorms;
                QSqlQuery ins(db());
                if (!ins.prepare("INSERT INTO playlists_new(id, name, name_norm) VALUES(?, ?, ?)")) {
                    return std::unexpected(
                        formatSqlError("Could not prepare playlist migration", ins.lastError()));
                }
                while (read.next()) {
                    const QString name = uniquePlaylistName(read.value(1).toString(), usedNorms);
                    ins.addBindValue(read.value(0).toLongLong());
                    ins.addBindValue(name);
                    ins.addBindValue(normalizeKey(name));
                    if (!ins.exec()) {
                        return std::unexpected(formatSqlError("Playlist migration failed", ins.lastError()));
                    }
                }
            }
            if (auto res = exec("DROP TABLE playlists"); !res) {
                return res;
            }
        }
        if (auto res = exec("ALTER TABLE playlists_new RENAME TO playlists"); !res) {
            return res;
        }

        if (tableExists("items")) {
            const char* copyItems = "INSERT OR IGNORE INTO items_new(playlist, video, pos)"
                                    " SELECT playlist, video, coalesce(pos, 0) FROM items"
                                    " WHERE playlist IN (SELECT id FROM playlists)"
                                    "   AND video IN (SELECT id FROM videos)";
            if (auto res = exec(copyItems); !res) {
                return res;
            }
            if (auto res = exec("DROP TABLE items"); !res) {
                return res;
            }
        }
        if (auto res = exec("ALTER TABLE items_new RENAME TO items"); !res) {
            return res;
        }

        // Altlasten bereinigen (inkl. alter Trigger aus v0)
        for (const char* dropSql : {"DROP TRIGGER IF EXISTS videos_ai", "DROP TRIGGER IF EXISTS videos_ad",
                                    "DROP TRIGGER IF EXISTS videos_au", "DROP TABLE IF EXISTS fts"}) {
            if (auto res = exec(dropSql); !res) {
                return res;
            }
        }
    } else {
        if (auto res = createSchemaV1Tables(false); !res) {
            return res;
        }
    }

    if (auto res = createIndexesAndFts(upgrading); !res) {
        return res;
    }
    if (auto res = exec("PRAGMA user_version = 1"); !res) {
        return res;
    }
    if (!tx.commit()) {
        return std::unexpected(formatSqlError("Could not finish migration", db().lastError()));
    }
    return {};
}

std::expected<void, QString> Database::migrateToV2() {
    ScopedTransaction tx(db());
    if (!tx.active) {
        return std::unexpected(
            formatSqlError("Could not start migration transaction (v2)", db().lastError()));
    }
    if (auto res = ensureVideoSourceColumns(); !res) {
        return res;
    }
    if (auto res =
            exec("CREATE INDEX IF NOT EXISTS idx_videos_video_id ON videos(video_id) WHERE video_id <> ''");
        !res) {
        return res;
    }
    if (auto res = exec("PRAGMA user_version = 2"); !res) {
        return res;
    }
    if (!tx.commit()) {
        return std::unexpected(formatSqlError("Could not finish migration (v2)", db().lastError()));
    }
    return {};
}

std::expected<void, QString> Database::migrateToV3() {
    ScopedTransaction tx(db());
    if (!tx.active) {
        return std::unexpected(
            formatSqlError("Could not start migration transaction (v3)", db().lastError()));
    }
    if (auto res = exec("CREATE INDEX IF NOT EXISTS idx_videos_watched_imported"
                        " ON videos(watched, imported DESC)");
        !res) {
        return res;
    }
    if (auto res = exec("CREATE INDEX IF NOT EXISTS idx_videos_rating_imported"
                        " ON videos(rating, imported DESC)");
        !res) {
        return res;
    }
    if (auto res = exec("PRAGMA user_version = 3"); !res) {
        return res;
    }
    if (!tx.commit()) {
        return std::unexpected(formatSqlError("Could not finish migration (v3)", db().lastError()));
    }
    return {};
}

std::expected<void, QString> Database::migrateToV4() {
    ScopedTransaction tx(db());
    if (!tx.active) {
        return std::unexpected(
            formatSqlError("Could not start migration transaction (v4)", db().lastError()));
    }
    if (auto res = ensureVideoMissingColumn(); !res) {
        return res;
    }
    if (auto res = exec("CREATE INDEX IF NOT EXISTS idx_videos_file_missing ON videos(file_missing)"); !res) {
        return res;
    }
    if (auto res = exec(QString("PRAGMA user_version = %1").arg(kSchemaVersion)); !res) {
        return res;
    }
    if (!tx.commit()) {
        return std::unexpected(formatSqlError("Could not finish migration (v4)", db().lastError()));
    }
    return {};
}

std::expected<void, QString> Database::pruneOrphanColors() const {
    return exec("DELETE FROM colors WHERE NOT EXISTS(SELECT 1 FROM tags WHERE tags.t_norm = colors.t_norm)");
}
