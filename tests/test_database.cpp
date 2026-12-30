#include "database.hpp"

#include <QDir>
#include <QFile>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QTemporaryDir>
#include <catch2/catch_test_macros.hpp>
#include <unistd.h>

namespace {

ImportItem makeItem(const QString& path, const QString& hash, const QString& title,
                    const QString& channel = "Kanal", double duration = 120.0, int height = 1080,
                    bool oldMissing = false) {
    return ImportItem{
        .media = Media{.path = path,
                       .title = title,
                       .channel = channel,
                       .description = "Café Beschreibung",
                       .hash = hash,
                       .duration = duration,
                       .fps = 30.0,
                       .width = height * 16 / 9,
                       .height = height,
                       .size = 1024},
        .oldPathMissing = oldMissing,
    };
}

} // namespace

TEST_CASE("Database migriert v0-Schema inklusive Umlaut-Tags und Playlist-Konflikten") {
    QTemporaryDir dir;
    REQUIRE(dir.isValid());
    const QString dbPath = dir.filePath("legacy.db");

    {
        QSqlDatabase legacy = QSqlDatabase::addDatabase("QSQLITE", "legacy_setup");
        legacy.setDatabaseName(dbPath);
        REQUIRE(legacy.open());
        QSqlQuery q(legacy);
        for (const char* sql : {
                 "CREATE TABLE videos(id INTEGER PRIMARY KEY, path TEXT UNIQUE, hash TEXT UNIQUE,"
                 " title TEXT, channel TEXT, description TEXT, duration REAL, width INT, height INT,"
                 " fps REAL, size INT, rating INT DEFAULT 0, watched INT DEFAULT 0,"
                 " imported TEXT DEFAULT CURRENT_TIMESTAMP)",
                 "CREATE TABLE tags(video INT, t TEXT COLLATE NOCASE, UNIQUE(video,t))",
                 "CREATE TABLE colors(t TEXT PRIMARY KEY, color TEXT)",
                 "CREATE TABLE playlists(id INTEGER PRIMARY KEY, name TEXT UNIQUE)",
                 "CREATE TABLE items(playlist INT, video INT, pos INT, UNIQUE(playlist,video))",
                 "INSERT INTO videos(id,path,hash,title,channel,description) "
                 "VALUES(1,'/a.mp4','h1','Alt','K','D')",
                 "INSERT INTO tags VALUES(1, 'Über'), (1, 'über'), (999, 'verwaist'), (1, '  ')",
                 "INSERT INTO colors VALUES('ÜBER', '#3fb950'), ('kaputt', 'keinhex')",
                 "INSERT INTO playlists VALUES(1, 'Fav'), (2, 'fav')",
                 "INSERT INTO items VALUES(1, 1, 1), (99, 1, 0), (1, 999, 2)",
             }) {
            REQUIRE(q.exec(sql));
        }
        legacy.close();
    }
    QSqlDatabase::removeDatabase("legacy_setup");

    Database db;
    REQUIRE(db.open(dbPath).has_value());
    REQUIRE(db.checkIntegrity().has_value());

    // Doppelter Umlaut-Tag wurde dedupliziert, verwaiste & leere entfernt
    auto tags = db.list("tags");
    REQUIRE(tags.has_value());
    REQUIRE(tags->size() == 1);
    REQUIRE(tags->at(0).toMap().value("n").toInt() == 1);

    // Farbe wurde migriert & normalisiert, ungültige verworfen
    const auto colors = db.loadColors();
    REQUIRE(colors.has_value());
    REQUIRE(colors->value(normalizeKey("über")) == "#3fb950");
    REQUIRE_FALSE(colors->contains("kaputt"));

    // Playlist Case-Konflikt aufgelöst
    auto lists = db.list("playlists");
    REQUIRE(lists.has_value());
    REQUIRE(lists->size() == 2);
    REQUIRE(lists->at(0).toMap().value("name") == "Fav");
    REQUIRE(lists->at(1).toMap().value("name") == "fav (2)");

    // FTS wurde neu aufgebaut
    VideoFilter f;
    f.text = "Alt";
    auto rows = db.queryVideos(f);
    REQUIRE(rows.has_value());
    REQUIRE(rows->size() == 1);
}

TEST_CASE("Database lehnt zu neue Schema-Version ab") {
    QTemporaryDir dir;
    const QString dbPath = dir.filePath("future.db");
    {
        QSqlDatabase c = QSqlDatabase::addDatabase("QSQLITE", "future_setup");
        c.setDatabaseName(dbPath);
        REQUIRE(c.open());
        QSqlQuery q(c);
        REQUIRE(q.exec("PRAGMA user_version = 99"));
        c.close();
    }
    QSqlDatabase::removeDatabase("future_setup");

    Database db;
    auto res = db.open(dbPath);
    REQUIRE_FALSE(res.has_value());
    REQUIRE(res.error().contains("99"));
}

TEST_CASE("Database Suche, Umlaut-Tags, Filter und FTS5-Integrität") {
    Database db;
    REQUIRE(db.open(":memory:").has_value());

    const auto sum = db.batchInsert({
        makeItem("/1.mp4", "h1", "Qt Tutorial", "Alpha", 180, 1080),
        makeItem("/2.mp4", "h2", "Rust Guide", "Beta", 900, 720),
        makeItem("/3.mp4", "h3", "Film Lang", "Alpha", 2000, 2160),
    });
    REQUIRE(sum.added == 3);
    REQUIRE(sum.duplicates == 0);

    // Duplikat & verschobene Datei
    const auto dup = db.batchInsert({
        makeItem("/copy.mp4", "h1", "Copy", "Alpha", 180, 1080, false),
        makeItem("/moved2.mp4", "h2", "Moved", "Beta", 900, 720, true),
    });
    REQUIRE(dup.duplicates == 1);
    REQUIRE(dup.moved == 1);
    REQUIRE(db.videoById(2)->value("path") == "/moved2.mp4");

    REQUIRE(db.addTag(1, "Über").has_value());
    REQUIRE(db.addTag(1, "C++").has_value());
    REQUIRE(db.addTag(2, "über").has_value());
    REQUIRE_FALSE(db.addTag(1, "a,b").has_value());
    REQUIRE_FALSE(db.addTag(1, "   ").has_value());

    // Tab/Newline darf keinen FTS5-Fehler auslösen
    VideoFilter tabFilter;
    tabFilter.text = "\t  \n";
    auto tabRows = db.queryVideos(tabFilter);
    REQUIRE(tabRows.has_value());
    REQUIRE(tabRows->size() == 3);

    // Diakritik-insensitive Suche
    VideoFilter dia;
    dia.text = "cafe";
    REQUIRE(db.queryVideos(dia)->size() == 3);

    // #tag mit Umlaut case-insensitive
    VideoFilter hashTag;
    hashTag.text = "\t#ÜBER";
    REQUIRE(db.queryVideos(hashTag)->size() == 2);

    // Tag-Filter UND vs ODER
    VideoFilter tagAnd;
    tagAnd.tags = "über, c++";
    tagAnd.anyTag = false;
    REQUIRE(db.queryVideos(tagAnd)->size() == 1);

    tagAnd.anyTag = true;
    REQUIRE(db.queryVideos(tagAnd)->size() == 2);

    // Dauer & Auflösung
    VideoFilter dur;
    dur.minDur = 300;
    dur.maxDur = 1200;
    REQUIRE(db.queryVideos(dur)->size() == 1);
    REQUIRE(db.queryVideos(dur)->at(0).value("id") == 2);

    VideoFilter res4k;
    res4k.height = 2160;
    REQUIRE(db.queryVideos(res4k)->size() == 1);

    // Bewertung inkl. Unbewertet (-1) und Gesehen
    REQUIRE(db.setRating(1, 5).has_value());
    REQUIRE(db.setRating(2, 99).has_value()); // wird auf 5 geclampt
    REQUIRE(db.videoById(2)->value("rating").toInt() == 5);
    REQUIRE(db.setWatched(1, true).has_value());
    REQUIRE_FALSE(db.setRating(999999, 3).has_value());
    REQUIRE_FALSE(db.setWatched(999999, true).has_value());

    VideoFilter unrated;
    unrated.rating = -1;
    REQUIRE(db.queryVideos(unrated)->size() == 1);
    REQUIRE(db.queryVideos(unrated)->at(0).value("id") == 3);

    VideoFilter seen;
    seen.watched = 1;
    REQUIRE(db.queryVideos(seen)->size() == 1);
    seen.watched = 2;
    REQUIRE(db.queryVideos(seen)->size() == 2);

    // Tag umbenennen & zusammenführen + Farbe behalten + Orphan-Cleanup
    REQUIRE(db.setColor("über", "#3fb950").has_value());
    REQUIRE_FALSE(db.setColor("über", "rot").has_value());
    REQUIRE_FALSE(db.setColor("über", "#3fb950cc").has_value()); // strikt #RRGGBB
    // Nicht existierendes Quell-Tag ändert Schreibweise des bestehenden Ziel-Tags nicht
    const auto tagsBefore = db.list("tags").value();
    REQUIRE(db.renameTag("gibt-es-nicht", "UEBER-NEU").has_value());
    REQUIRE(db.renameTag("gibt-es-nicht", "ÜBER").has_value());
    REQUIRE(db.list("tags").value() == tagsBefore);
    REQUIRE(db.renameTag("über", "c++").has_value());
    auto mergedTags = db.list("tags");
    REQUIRE(mergedTags->size() == 1);
    REQUIRE(mergedTags->at(0).toMap().value("n").toInt() == 2);
    const auto loadedColors = db.loadColors();
    REQUIRE(loadedColors.has_value());
    REQUIRE(loadedColors->value("c++") == "#3fb950");

    REQUIRE(db.deleteTag("c++").has_value());
    REQUIRE(db.list("tags")->isEmpty());
    const auto emptyColors = db.loadColors();
    REQUIRE(emptyColors.has_value());
    REQUIRE(emptyColors->isEmpty());

    // tagChannel lehnt nur Kommas ab
    REQUIRE_FALSE(db.tagChannel(",,,").has_value());
    auto tagged = db.tagChannel("Alpha");
    REQUIRE(tagged.has_value());
    REQUIRE(*tagged == 2);

    // Video löschen + FTS5-Integritätsprüfung
    REQUIRE(db.deleteVideo(1).has_value());
    REQUIRE_FALSE(db.deleteVideo(1).has_value());
    REQUIRE(db.checkIntegrity().has_value());
    VideoFilter afterDel;
    afterDel.text = "Qt";
    REQUIRE(db.queryVideos(afterDel)->isEmpty());
}

TEST_CASE("Database Playlists, Reihenfolge, FK-Cascade und 12-Monats-Timeline") {
    Database db;
    REQUIRE(db.open(":memory:").has_value());
    REQUIRE(db.list("timeline")->isEmpty());

    REQUIRE(db.batchInsert({
                               makeItem("/1.mp4", "h1", "Eins"),
                               makeItem("/2.mp4", "h2", "Zwei"),
                           })
                .added == 2);

    // Lückenlose 12-Monats-Timeline
    auto tl = db.list("timeline");
    REQUIRE(tl.has_value());
    REQUIRE(tl->size() == 12);
    REQUIRE(tl->last().toMap().value("n").toInt() == 2);

    auto pl = db.createPlaylist("Später");
    REQUIRE(pl.has_value());
    REQUIRE_FALSE(db.createPlaylist("später").has_value());
    REQUIRE_FALSE(db.createPlaylist("   ").has_value());

    REQUIRE(db.renamePlaylist(*pl, "Wichtig").has_value());
    // Leere Playlist hat Zähler 0
    REQUIRE(db.list("playlists")->at(0).toMap().value("n").toInt() == 0);

    REQUIRE(db.addToPlaylist(*pl, 1).value() == true);
    REQUIRE(db.addToPlaylist(*pl, 1).value() == false); // Duplikat
    REQUIRE(db.addToPlaylist(*pl, 2).value() == true);
    REQUIRE_FALSE(db.removeFromPlaylist(*pl, 999999).has_value());
    REQUIRE(db.list("playlists")->at(0).toMap().value("n").toInt() == 2);

    // topRatedCount zählt Bewertungen >= 4
    REQUIRE(db.stats()->topRatedCount == 0);
    REQUIRE(db.setRating(1, 3).has_value());
    REQUIRE(db.stats()->topRatedCount == 0);
    REQUIRE(db.setRating(1, 4).has_value());
    REQUIRE(db.setRating(2, 5).has_value());
    REQUIRE(db.stats()->topRatedCount == 2);

    REQUIRE(db.moveInPlaylist(*pl, 2, -1).value() == true);
    REQUIRE(db.moveInPlaylist(*pl, 2, -1).value() == false); // schon vorn

    VideoFilter pf;
    pf.playlist = *pl;
    auto rows = db.queryVideos(pf);
    REQUIRE(rows->size() == 2);
    REQUIRE(rows->at(0).value("id") == 2);
    REQUIRE(rows->at(1).value("id") == 1);

    // Video löschen räumt Playlist-Eintrag per FK-Cascade auf und aktualisiert Zähler
    REQUIRE(db.deleteVideo(2).has_value());
    REQUIRE(db.queryVideos(pf)->size() == 1);
    REQUIRE(db.list("playlists")->at(0).toMap().value("n").toInt() == 1);
    REQUIRE(db.stats()->topRatedCount == 1);
    REQUIRE(db.checkIntegrity().has_value());

    REQUIRE(db.deletePlaylist(*pl).has_value());
    REQUIRE(db.list("playlists")->isEmpty());
    REQUIRE(db.stats()->count == 1); // Video bleibt erhalten
}

TEST_CASE("Database erneutes Öffnen ohne DDL, leere totalSize und fehlende Tabelle") {
    QTemporaryDir dir;
    REQUIRE(dir.isValid());
    const QString path = dir.filePath("reopen.db");

    {
        Database db;
        REQUIRE(db.open(path).has_value());
        auto st = db.stats();
        REQUIRE(st.has_value());
        REQUIRE(st->count == 0);
        REQUIRE(st->totalSize == 0);
        db.close();

        // Bereits migrierte DB erneut öffnen
        REQUIRE(db.open(path).has_value());
        REQUIRE(db.stats()->totalSize == 0);
    }

    // Verzeichnis statt Datei schlägt sauber fehl
    Database bad;
    REQUIRE_FALSE(bad.open(dir.path()).has_value());
}

TEST_CASE("Database Schema-Härtung, Read-only-Verzeichnis, FK-Fehler und batchInsert") {
    QTemporaryDir dir;
    REQUIRE(dir.isValid());

    SECTION("Negatives user_version wird abgelehnt") {
        const QString path = dir.filePath("neg.db");
        {
            QSqlDatabase raw = QSqlDatabase::addDatabase("QSQLITE", "neg_ver_setup");
            raw.setDatabaseName(path);
            REQUIRE(raw.open());
            QSqlQuery q(raw);
            REQUIRE(q.exec("PRAGMA user_version = -1"));
        }
        QSqlDatabase::removeDatabase("neg_ver_setup");

        Database db;
        auto res = db.open(path);
        REQUIRE_FALSE(res.has_value());
        REQUIRE(res.error().contains("-1"));
    }

    SECTION("Fehlende v1-Kerntabelle wird gemeldet; fehlendes fts wird neu aufgebaut") {
        const QString path = dir.filePath("broken.db");
        {
            Database db;
            REQUIRE(db.open(path).has_value());
            const auto sum = db.batchInsert({makeItem("/v/alpha.mp4", "h1", "Nordlicht")});
            REQUIRE(sum.added == 1);
        }
        // fts entfernen -> open() baut fts neu auf
        {
            QSqlDatabase raw = QSqlDatabase::addDatabase("QSQLITE", "drop_fts_setup");
            raw.setDatabaseName(path);
            REQUIRE(raw.open());
            QSqlQuery q(raw);
            REQUIRE(q.exec("DROP TABLE fts"));
        }
        QSqlDatabase::removeDatabase("drop_fts_setup");
        {
            Database db;
            REQUIRE(db.open(path).has_value());
            VideoFilter f;
            f.text = "Nordlicht";
            auto rows = db.queryVideos(f);
            REQUIRE(rows.has_value());
            REQUIRE(rows->size() == 1);
        }
        // Kerntabelle tags entfernen -> Fehler
        {
            QSqlDatabase raw = QSqlDatabase::addDatabase("QSQLITE", "drop_tags_setup");
            raw.setDatabaseName(path);
            REQUIRE(raw.open());
            QSqlQuery q(raw);
            REQUIRE(q.exec("DROP TABLE tags"));
        }
        QSqlDatabase::removeDatabase("drop_tags_setup");
        {
            Database db;
            auto res = db.open(path);
            REQUIRE_FALSE(res.has_value());
            REQUIRE(res.error().contains("tags"));
        }
    }

    SECTION("v0-Migration entfernt Kommas aus Tags") {
        const QString path = dir.filePath("comma.db");
        {
            QSqlDatabase raw = QSqlDatabase::addDatabase("QSQLITE", "comma_v0_setup");
            raw.setDatabaseName(path);
            REQUIRE(raw.open());
            QSqlQuery q(raw);
            for (const char* sql : {
                     "CREATE TABLE videos(id INTEGER PRIMARY KEY, path TEXT UNIQUE, hash TEXT UNIQUE,"
                     " title TEXT, channel TEXT, description TEXT, duration REAL, width INT,"
                     " height INT, fps REAL, size INT, rating INT DEFAULT 0, watched INT DEFAULT 0,"
                     " imported TEXT DEFAULT CURRENT_TIMESTAMP)",
                     "CREATE TABLE tags(video INT, t TEXT)",
                     "INSERT INTO videos(id, path, hash, title) VALUES(1, '/v/1.mp4', 'h1', 'T')",
                     "INSERT INTO tags(video, t) VALUES(1, 'a, b'), (1, ',,,')",
                 }) {
                REQUIRE(q.exec(sql));
            }
        }
        QSqlDatabase::removeDatabase("comma_v0_setup");
        Database db;
        REQUIRE(db.open(path).has_value());
        const auto t = db.list("tags");
        REQUIRE(t.has_value());
        REQUIRE(t->size() == 1);
        REQUIRE(t->at(0).toMap().value("name").toString() == "a b");
    }

    SECTION("batchInsert: unveränderter Pfad kein moved, ungetrimmter Kanal, FK-Fehler, renamePlaylist") {
        Database db;
        REQUIRE(db.open(":memory:").has_value());
        const QString rawChannel = "  RandKanal  ";
        const auto s1 = db.batchInsert({makeItem("/v/a.mp4", "h1", "Titel", rawChannel)});
        REQUIRE(s1.added == 1);
        REQUIRE(s1.newChannels == QStringList{rawChannel});
        REQUIRE(db.tagChannel(rawChannel).value() == 1);

        // Identischer Pfad mit oldPathMissing=true zählt nicht als moved
        const auto s2 = db.batchInsert({makeItem("/v/a.mp4", "h1", "Titel", rawChannel, 120.0, 1080, true)});
        REQUIRE(s2.moved == 0);

        // FK-Fehler bei nicht existierendem Video wird nicht verschluckt
        REQUIRE_FALSE(db.addTag(999999, "linux").has_value());

        // renamePlaylist mit unbekannter ID meldet Fehler
        REQUIRE_FALSE(db.renamePlaylist(999999, "Neu").has_value());
    }

    SECTION("Schreibgeschütztes Verzeichnis mit DELETE-Journal-DB öffnet ohne WAL-Fehler") {
        if (::geteuid() != 0) {
            const QString roDir = dir.filePath("ro");
            REQUIRE(QDir().mkpath(roDir));
            const QString path = roDir + "/ro.db";
            {
                Database db;
                REQUIRE(db.open(path).has_value());
                REQUIRE(db.batchInsert({makeItem("/v/1.mp4", "h1", "ReadOnly")}).added == 1);
            }
            {
                QSqlDatabase raw = QSqlDatabase::addDatabase("QSQLITE", "ro_delete_mode");
                raw.setDatabaseName(path);
                REQUIRE(raw.open());
                QSqlQuery q(raw);
                REQUIRE(q.exec("PRAGMA journal_mode = DELETE"));
            }
            QSqlDatabase::removeDatabase("ro_delete_mode");

            struct RestorePerms {
                QString d;
                QString f;
                ~RestorePerms() {
                    QFile::setPermissions(d, QFileDevice::ReadOwner | QFileDevice::WriteOwner |
                                                 QFileDevice::ExeOwner);
                    QFile::setPermissions(f, QFileDevice::ReadOwner | QFileDevice::WriteOwner);
                }
            } guard{roDir, path};

            // Datei selbst bleibt 0644, nur Verzeichnis ist 0555
            REQUIRE(QFile::setPermissions(roDir, QFileDevice::ReadOwner | QFileDevice::ExeOwner));
            Database db;
            REQUIRE(db.open(path).has_value());
            REQUIRE(db.stats()->count == 1);
        }
    }
}

TEST_CASE("Database migriert v1-Schema sauber auf aktuelles Schema mit video_id und source_url") {
    QTemporaryDir dir;
    REQUIRE(dir.isValid());
    const QString path = dir.filePath("v1.db");

    {
        QSqlDatabase raw = QSqlDatabase::addDatabase("QSQLITE", "v1_setup");
        raw.setDatabaseName(path);
        REQUIRE(raw.open());
        QSqlQuery q(raw);
        for (const char* sql : {
                 "CREATE TABLE videos(id INTEGER PRIMARY KEY, path TEXT NOT NULL UNIQUE,"
                 " hash TEXT NOT NULL UNIQUE, title TEXT NOT NULL DEFAULT '',"
                 " channel TEXT NOT NULL DEFAULT '', description TEXT NOT NULL DEFAULT '',"
                 " duration REAL NOT NULL DEFAULT 0, width INTEGER NOT NULL DEFAULT 0,"
                 " height INTEGER NOT NULL DEFAULT 0, fps REAL NOT NULL DEFAULT 0,"
                 " size INTEGER NOT NULL DEFAULT 0, rating INTEGER NOT NULL DEFAULT 0,"
                 " watched INTEGER NOT NULL DEFAULT 0, imported TEXT NOT NULL DEFAULT CURRENT_TIMESTAMP)",
                 "CREATE TABLE tags(video INTEGER NOT NULL, t TEXT NOT NULL, t_norm TEXT NOT NULL, "
                 "UNIQUE(video,t_norm))",
                 "CREATE TABLE colors(t_norm TEXT PRIMARY KEY, color TEXT NOT NULL)",
                 "CREATE TABLE playlists(id INTEGER PRIMARY KEY, name TEXT NOT NULL, name_norm TEXT NOT NULL "
                 "UNIQUE)",
                 "CREATE TABLE items(playlist INTEGER NOT NULL, video INTEGER NOT NULL, pos INTEGER NOT "
                 "NULL, UNIQUE(playlist,video))",
                 "INSERT INTO videos(id, path, hash, title) VALUES(1, '/alt.mp4', 'h_alt', 'Alt-Video')",
                 "PRAGMA user_version = 1",
             }) {
            REQUIRE(q.exec(sql));
        }
    }
    QSqlDatabase::removeDatabase("v1_setup");

    Database db;
    REQUIRE(db.open(path).has_value());
    REQUIRE(db.checkIntegrity().has_value());

    const auto oldRow = db.videoById(1);
    REQUIRE(oldRow.has_value());
    CHECK(oldRow->value("title").toString() == "Alt-Video");
    CHECK(oldRow->value("video_id").toString().isEmpty());
    CHECK(oldRow->value("source_url").toString().isEmpty());

    ImportItem yt = makeItem("/neu.mp4", "h_neu", "YouTube Clip", "Kanal");
    yt.media.videoId = "abcDEF12_-9";
    yt.media.sourceUrl = "https://www.youtube.com/watch?v=abcDEF12_-9";
    const auto sum = db.batchInsert({yt});
    REQUIRE(sum.added == 1);
    REQUIRE(sum.insertedIds.size() == 1);

    const auto foundTitle = db.titleByVideoId("abcDEF12_-9");
    REQUIRE(foundTitle.has_value());
    CHECK(*foundTitle == "YouTube Clip");
    const auto missingTitle = db.titleByVideoId("unbekannt");
    REQUIRE(missingTitle.has_value());
    CHECK(missingTitle->isEmpty());
    const auto foundId = db.idByHash("h_neu");
    REQUIRE(foundId.has_value());
    CHECK(*foundId == sum.insertedIds.first());
    const auto missingId = db.idByHash("fehlt");
    REQUIRE(missingId.has_value());
    CHECK(*missingId == 0);
    // Hex-Farben mit ungültigen Zeichen/Zeilenumbruch werden abgewiesen
    CHECK(db.setColor("x", "#3fb950").has_value());
    CHECK_FALSE(db.setColor("x", "#3fb950\n!").has_value());

    // user_version ist jetzt aktuell
    db.close();
    {
        QSqlDatabase check = QSqlDatabase::addDatabase("QSQLITE", "v2_check");
        check.setDatabaseName(path);
        REQUIRE(check.open());
        QSqlQuery q(check);
        REQUIRE(q.exec("PRAGMA user_version"));
        REQUIRE(q.next());
        CHECK(q.value(0).toInt() == Database::kSchemaVersion);
        CHECK(q.value(0).toInt() == 4);
    }
    QSqlDatabase::removeDatabase("v2_check");
}

TEST_CASE("Database migriert v2-Schema auf v3 mit Filter-Indizes", "[database][migration]") {
    QTemporaryDir dir;
    REQUIRE(dir.isValid());
    const QString path = dir.filePath("v2.db");

    {
        Database db;
        REQUIRE(db.open(path).has_value());
    }
    {
        QSqlDatabase raw = QSqlDatabase::addDatabase("QSQLITE", "v2_downgrade");
        raw.setDatabaseName(path);
        REQUIRE(raw.open());
        QSqlQuery q(raw);
        REQUIRE(q.exec("DROP INDEX idx_videos_watched_imported"));
        REQUIRE(q.exec("DROP INDEX idx_videos_rating_imported"));
        REQUIRE(q.exec("PRAGMA user_version = 2"));
    }
    QSqlDatabase::removeDatabase("v2_downgrade");

    {
        Database db;
        REQUIRE(db.open(path).has_value());
        REQUIRE(db.checkIntegrity().has_value());
    }
    {
        QSqlDatabase check = QSqlDatabase::addDatabase("QSQLITE", "v3_check");
        check.setDatabaseName(path);
        REQUIRE(check.open());
        QSqlQuery q(check);
        REQUIRE(q.exec("PRAGMA user_version"));
        REQUIRE(q.next());
        CHECK(q.value(0).toInt() == Database::kSchemaVersion);
        CHECK(q.value(0).toInt() == 4);
        REQUIRE(q.exec("SELECT count(*) FROM sqlite_master WHERE type='index' AND name IN"
                       " ('idx_videos_watched_imported', 'idx_videos_rating_imported')"));
        REQUIRE(q.next());
        CHECK(q.value(0).toInt() == 2);
    }
    QSqlDatabase::removeDatabase("v3_check");
}

TEST_CASE("Database Pagination: queryVideos limit/offset und countVideos", "[database][pagination]") {
    Database db;
    REQUIRE(db.open(":memory:").has_value());

    QList<ImportItem> items;
    items.reserve(105);
    for (int i = 0; i < 105; ++i) {
        items.push_back(makeItem(QStringLiteral("/v/%1.mp4").arg(i), QStringLiteral("hash-%1").arg(i),
                                 QStringLiteral("Video %1").arg(i),
                                 i % 2 == 0 ? QStringLiteral("Alpha") : QStringLiteral("Beta")));
    }
    const auto sum = db.batchInsert(items);
    REQUIRE(sum.added == 105);

    VideoFilter all;
    const auto count = db.countVideos(all);
    REQUIRE(count.has_value());
    REQUIRE(*count == 105);

    int total = 0;
    const auto first = db.queryVideos(all, 100, 0, &total);
    REQUIRE(first.has_value());
    REQUIRE(first->size() == 100);
    CHECK(total == 105);
    const auto second = db.queryVideos(all, 100, 100);
    REQUIRE(second.has_value());
    REQUIRE(second->size() == 5);
    REQUIRE(first->at(0).value("id") != second->at(0).value("id"));

    VideoFilter alpha;
    alpha.text = QStringLiteral("Alpha");
    const auto alphaCount = db.countVideos(alpha);
    REQUIRE(alphaCount.has_value());
    REQUIRE(*alphaCount == 53);
    total = 0;
    const auto alphaPage = db.queryVideos(alpha, 10, 0, &total);
    REQUIRE(alphaPage.has_value());
    REQUIRE(alphaPage->size() == 10);
    CHECK(total == 53);

    VideoFilter missing;
    missing.text = QStringLiteral("GibtEsNicht");
    total = 0;
    const auto empty = db.queryVideos(missing, 10, 0, &total);
    REQUIRE(empty.has_value());
    REQUIRE(empty->isEmpty());
    CHECK(total == 0);
}

TEST_CASE("Database batchInsert: getauschte Datei am gleichen Pfad bleibt Duplikat",
          "[database][batchInsert]") {
    Database db;
    REQUIRE(db.open(":memory:").has_value());
    REQUIRE(db.batchInsert({makeItem("/v/same.mp4", "hash-alt", "Alter Titel")}).added == 1);

    const auto second = db.batchInsert({makeItem("/v/same.mp4", "hash-neu", "Neuer Titel")});
    CHECK(second.added == 0);
    CHECK(second.duplicates == 1);
    CHECK(second.moved == 0);
    CHECK(second.errors == 0);

    VideoFilter all;
    const auto rows = db.queryVideos(all);
    REQUIRE(rows.has_value());
    REQUIRE(rows->size() == 1);
    CHECK(rows->at(0).value("title").toString() == QStringLiteral("Alter Titel"));
    CHECK(rows->at(0).value("hash").toString() == QStringLiteral("hash-alt"));
}

TEST_CASE("Database Leshelfer melden Fehler bei geschlossener Bibliothek", "[database]") {
    Database db;
    CHECK_FALSE(db.loadColors().has_value());
    CHECK_FALSE(db.existingTagKeys().has_value());
    CHECK_FALSE(db.knownPaths().has_value());
    CHECK_FALSE(db.knownHashes().has_value());
    CHECK_FALSE(db.titleByVideoId(QStringLiteral("abc")).has_value());
    CHECK_FALSE(db.idByHash(QStringLiteral("hash")).has_value());
    CHECK(db.titleByVideoId(QString()).value_or(QStringLiteral("x")).isEmpty());
    CHECK(db.idByHash(QString()).value_or(-1) == 0);
}

TEST_CASE("Database Batch-Aktionen sind transaktional", "[database][bulk]") {
    Database db;
    REQUIRE(db.open(":memory:").has_value());
    const auto summary = db.batchInsert({
        makeItem("/v/a.mp4", "ha", "Alpha Eins"),
        makeItem("/v/b.mp4", "hb", "Beta Zwei"),
        makeItem("/v/c.mp4", "hc", "Gamma Drei"),
    });
    REQUIRE(summary.added == 3);
    REQUIRE(summary.insertedIds.size() == 3);
    const qint64 idA = summary.insertedIds.at(0);
    const qint64 idB = summary.insertedIds.at(1);
    const qint64 idC = summary.insertedIds.at(2);

    REQUIRE(db.setRating({idA, idB}, 5).value() == 2);
    CHECK(db.videoById(idA)->value("rating").toInt() == 5);
    CHECK(db.videoById(idB)->value("rating").toInt() == 5);
    CHECK(db.videoById(idC)->value("rating").toInt() == 0);
    CHECK_FALSE(db.setRating({idA, 999999}, 1).has_value());
    CHECK(db.videoById(idA)->value("rating").toInt() == 5);

    REQUIRE(db.setWatched({idA, idB}, true).value() == 2);
    CHECK(db.videoById(idA)->value("watched").toInt() == 1);
    CHECK(db.videoById(idB)->value("watched").toInt() == 1);
    CHECK_FALSE(db.setWatched({idA, 999999}, false).has_value());
    CHECK(db.videoById(idA)->value("watched").toInt() == 1);

    REQUIRE(db.addTag({idA, idB, idC}, "Batch").value() == 3);
    CHECK(db.addTag({idA, idB}, "Batch").value() == 0);
    CHECK_FALSE(db.addTag({idA}, "a,b").has_value());
    CHECK_FALSE(db.addTag({idA, 999999}, "Anders").has_value());

    const auto list = db.createPlaylist("BatchList");
    REQUIRE(list.has_value());
    CHECK(db.addToPlaylist(*list, {idA, idB, idC}).value() == 3);
    CHECK(db.addToPlaylist(*list, {idA, idB}).value() == 0);
    CHECK_FALSE(db.addToPlaylist(*list, {idA, 999999}).has_value());
    CHECK_FALSE(db.addToPlaylist(999999, {idA}).has_value());
    CHECK(db.removeFromPlaylist(*list, {idA, idB}).value() == 2);
    CHECK_FALSE(db.removeFromPlaylist(*list, {idA}).has_value());

    const auto hashes = db.deleteVideos({idA, idB});
    REQUIRE(hashes.has_value());
    REQUIRE(hashes->size() == 2);
    CHECK(hashes->contains("ha"));
    CHECK(hashes->contains("hb"));
    CHECK(db.videoById(idA)->isEmpty());
    CHECK(db.videoById(idB)->isEmpty());
    CHECK_FALSE(db.deleteVideos({idA}).has_value());
    CHECK(db.checkIntegrity().has_value());
}

TEST_CASE("Database Datei-Status, Missing-Filter und Lösch-Snapshot", "[database][missing][undo]") {
    Database db;
    REQUIRE(db.open(":memory:").has_value());
    const auto summary = db.batchInsert({
        makeItem("/v/a.mp4", "ha", "Alpha Eins"),
        makeItem("/v/b.mp4", "hb", "Beta Zwei"),
    });
    REQUIRE(summary.added == 2);
    const qint64 idA = summary.insertedIds.at(0);
    const qint64 idB = summary.insertedIds.at(1);

    // Datei-Status setzen und filtern
    REQUIRE(db.setFileMissing({{idA, true}, {idB, false}}).value() == 1);
    CHECK(db.videoById(idA)->value("missing").toInt() == 1);
    CHECK(db.videoById(idB)->value("missing").toInt() == 0);

    VideoFilter missingFilter;
    missingFilter.missing = 2;
    auto missingRows = db.queryVideos(missingFilter);
    REQUIRE(missingRows.has_value());
    REQUIRE(missingRows->size() == 1);
    CHECK(missingRows->at(0).value("id").toLongLong() == idA);

    VideoFilter presentFilter;
    presentFilter.missing = 1;
    auto presentRows = db.queryVideos(presentFilter);
    REQUIRE(presentRows.has_value());
    REQUIRE(presentRows->size() == 1);
    CHECK(presentRows->at(0).value("id").toLongLong() == idB);

    // Verschieben hebt den Fehlt-Status auf
    const auto moved =
        db.batchInsert({makeItem("/v/a-neu.mp4", "ha", "Alpha Eins", "Kanal", 120.0, 1080, true)});
    REQUIRE(moved.moved == 1);
    CHECK(db.videoById(idA)->value("path").toString() == "/v/a-neu.mp4");
    CHECK(db.videoById(idA)->value("missing").toInt() == 0);

    // Snapshot mit Metadaten, Farbe, Playlist und Fehlt-Status
    REQUIRE(db.setFileMissing({{idA, true}}).value() == 1);
    REQUIRE(db.setRating({idA}, 4).has_value());
    REQUIRE(db.setWatched({idA}, true).has_value());
    REQUIRE(db.addTag(idA, "Wichtig").has_value());
    REQUIRE(db.setColor("Wichtig", "#3fb950").has_value());
    const auto playlist = db.createPlaylist("Merkliste");
    REQUIRE(playlist.has_value());
    REQUIRE(db.addToPlaylist(*playlist, {idA, idB}).value() == 2);

    const auto snapshot = db.snapshotForDelete({idA});
    REQUIRE(snapshot.has_value());
    REQUIRE(snapshot->videos.size() == 1);
    CHECK(snapshot->tags.value(idA).contains("Wichtig"));
    REQUIRE(db.deleteVideo(idA).has_value());
    CHECK(db.videoById(idA)->isEmpty());

    REQUIRE(db.restoreDeleteSnapshot(*snapshot).has_value());
    const auto restored = db.videoById(idA);
    REQUIRE(restored.has_value());
    REQUIRE_FALSE(restored->isEmpty());
    CHECK(restored->value("id").toLongLong() == idA);
    CHECK(restored->value("path").toString() == "/v/a-neu.mp4");
    CHECK(restored->value("title").toString() == "Alpha Eins");
    CHECK(restored->value("rating").toInt() == 4);
    CHECK(restored->value("watched").toInt() == 1);
    CHECK(restored->value("missing").toInt() == 1);
    CHECK(restored->value("tags").toString().contains("Wichtig"));
    const auto colors = db.loadColors();
    REQUIRE(colors.has_value());
    CHECK(colors->value(normalizeKey("Wichtig")) == "#3fb950");

    VideoFilter playlistFilter;
    playlistFilter.playlist = *playlist;
    auto playlistRows = db.queryVideos(playlistFilter);
    REQUIRE(playlistRows.has_value());
    CHECK(playlistRows->size() == 2);
    CHECK(db.checkIntegrity().has_value());
}
