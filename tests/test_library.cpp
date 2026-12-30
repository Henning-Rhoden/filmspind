#include "database.hpp"
#include "library.hpp"

#include <QDir>
#include <QFile>
#include <QSet>
#include <QSignalSpy>
#include <QSqlDatabase>
#include <QSqlQuery>
#include <QTemporaryDir>
#include <QUrl>
#include <catch2/catch_test_macros.hpp>
#include <limits>

namespace {

struct ScopedPath {
    bool hadOldPath;
    QByteArray oldPath;
    explicit ScopedPath(const QString& prepend)
        : hadOldPath(qEnvironmentVariableIsSet("PATH")), oldPath(qgetenv("PATH")) {
        const QByteArray dirBytes = prepend.toLocal8Bit();
        qputenv("PATH", oldPath.isEmpty() ? dirBytes : (dirBytes + ':' + oldPath));
    }
    ~ScopedPath() {
        if (hadOldPath) {
            qputenv("PATH", oldPath);
        } else {
            qunsetenv("PATH");
        }
    }
};

QString writeFile(const QString& path, const QByteArray& data, bool executable = false) {
    QDir().mkpath(QFileInfo(path).absolutePath());
    QFile f(path);
    REQUIRE(f.open(QIODevice::WriteOnly));
    REQUIRE(f.write(data) == data.size());
    f.close();
    if (executable) {
        REQUIRE(f.setPermissions(QFileDevice::ReadOwner | QFileDevice::WriteOwner | QFileDevice::ExeOwner));
    }
    return path;
}

} // namespace

TEST_CASE("Library Model-Signale, Clamping, Farben, Export und Löschung") {
    QTemporaryDir dir;
    REQUIRE(dir.isValid());
    const QString binDir = dir.filePath("bin");
    writeFile(binDir + "/ffprobe", R"SH(#!/bin/sh
echo '{"format":{"duration":"60","tags":{"title":"Test","artist":"MeinKanal"}},"streams":[{"codec_type":"video","width":1280,"height":720,"avg_frame_rate":"30/1"}]}'
)SH",
              true);
    ScopedPath pathGuard(binDir);

    const QString mediaDir = dir.filePath("videos");
    writeFile(mediaDir + "/clip.MP4", "content-one");

    Library lib;
    REQUIRE(lib.open(dir.filePath("lib.db"), dir.filePath("thumbs")).has_value());
    REQUIRE(lib.totalCount() == 0);
    REQUIRE(lib.stats().startsWith("0 Videos"));

    QSignalSpy busySpy(&lib, &Library::busyChanged);
    QSignalSpy suggestSpy(&lib, &Library::suggest);
    QSignalSpy errSpy(&lib, &Library::error);
    lib.importFolder(QUrl::fromLocalFile(mediaDir));
    REQUIRE(lib.busy());
    REQUIRE(busySpy.wait(5000));
    REQUIRE_FALSE(lib.busy());
    INFO("status=" << lib.status().toStdString());
    if (!errSpy.isEmpty()) {
        INFO("error=" << errSpy.at(0).at(0).toString().toStdString());
    }
    REQUIRE(lib.totalCount() == 1);
    REQUIRE(lib.visibleCount() == 1);
    REQUIRE(lib.stats().startsWith("1 Video ·"));
    REQUIRE(suggestSpy.count() == 1);

    const qint64 id = lib.get(0).value("id").toLongLong();

    // rate() & setWatched() nutzen dataChanged statt modelReset
    QSignalSpy resetSpy(&lib, &Library::modelReset);
    QSignalSpy dataSpy(&lib, &Library::dataChanged);
    REQUIRE(lib.rate(id, 42));
    REQUIRE(lib.get(0).value("rating").toInt() == 5);
    REQUIRE(lib.rate(id, -3));
    REQUIRE(lib.get(0).value("rating").toInt() == 0);
    REQUIRE(lib.setWatched(id, true));
    REQUIRE(lib.get(0).value("watched").toInt() == 1);
    REQUIRE(resetSpy.count() == 0);
    REQUIRE(dataSpy.count() == 3);

    // Umlaut-Farbe ohne modelReset
    REQUIRE(lib.addTag(id, "Über"));
    const int revBefore = lib.colorRevision();
    REQUIRE(lib.setColor("über", "#3fb950"));
    REQUIRE(lib.colorRevision() > revBefore);
    REQUIRE(lib.color("ÜBER") == "#3fb950");
    REQUIRE(resetSpy.count() == 0);

    // Export mit Punkt im Ordnernamen
    const QString dottedDir = dir.filePath("my.backup");
    QDir().mkpath(dottedDir);
    REQUIRE(lib.exportTo(QUrl::fromLocalFile(dottedDir + "/out.json")));
    REQUIRE(QFile::exists(dottedDir + "/out.json"));
    REQUIRE_FALSE(lib.exportTo(QUrl::fromLocalFile(dottedDir + "/ohne_endung")));

    // setFilter mit identischen Werten löst keinen Reset aus
    const QVariantMap emptyFilter{{"channel", ""}, {"tags", ""},   {"any", false}, {"minDur", 0},
                                  {"maxDur", 0},   {"height", 0},  {"watched", 0}, {"rating", 0},
                                  {"days", 0},     {"playlist", 0}};
    lib.setFilter(emptyFilter);
    REQUIRE(resetSpy.count() == 0);

    // tagChannel mit Kommas abgelehnt; tagChannels gibt nur erfolgreiche Kanäle zurück
    REQUIRE_FALSE(lib.tagChannel(", "));
    const QStringList adopted = lib.tagChannels({",,,", "MeinKanal"});
    REQUIRE(adopted == QStringList{"MeinKanal"});

    // PlaylistAddResult unterscheidet Hinzugefügt, Duplikat und Fehler
    REQUIRE(lib.createPlaylist("Favoriten"));
    const qint64 plId = lib.playlists().at(0).toMap().value("id").toLongLong();
    REQUIRE(lib.addToPlaylist(plId, id) == Library::PlaylistAdded);
    REQUIRE(lib.addToPlaylist(plId, id) == Library::PlaylistAlreadyExists);
    REQUIRE(lib.addToPlaylist(999999, id) == Library::PlaylistAddError);

    // playlistFiltered reagiert auf Suche und aktive Filter
    QVariantMap plFilter = emptyFilter;
    plFilter["playlist"] = plId;
    lib.setFilter(plFilter);
    REQUIRE_FALSE(lib.playlistFiltered());
    lib.search("Test", 0);
    REQUIRE(lib.playlistFiltered());
    lib.search("", 0);
    REQUIRE_FALSE(lib.playlistFiltered());
    lib.setFilter(emptyFilter);

    // firstDirectoryUrl liefert QUrl inkl. Sonderzeichen (#, %) ohne Doppelkodierung
    const QString specialDir = dir.filePath("clips #1 100%");
    QDir().mkpath(specialDir);
    const QUrl foundDir =
        lib.firstDirectoryUrl({QUrl::fromLocalFile(mediaDir + "/clip.MP4"), QUrl::fromLocalFile(specialDir)});
    REQUIRE(foundDir.isValid());
    REQUIRE(foundDir.toLocalFile() == specialDir);

    // ":memory:" darf im Dateimanager nicht geöffnet werden
    lib.revealInFileManager(":memory:");

    // deleteVideo nutzt rowsRemoved
    QSignalSpy removeSpy(&lib, &Library::rowsRemoved);
    QSignalSpy videoRemSpy(&lib, &Library::videoRemoved);
    REQUIRE(lib.deleteVideo(id));
    REQUIRE(removeSpy.count() == 1);
    REQUIRE(videoRemSpy.count() == 1);
    REQUIRE(lib.totalCount() == 0);
    REQUIRE(lib.visibleCount() == 0);
}

TEST_CASE("Library Import kann sauber abgebrochen werden ohne Fehler zu zählen") {
    QTemporaryDir dir;
    REQUIRE(dir.isValid());
    const QString binDir = dir.filePath("bin");
    writeFile(binDir + "/ffprobe", R"SH(#!/bin/sh
sleep 3
echo '{"format":{"duration":"10"},"streams":[]}'
)SH",
              true);
    ScopedPath pathGuard(binDir);

    const QString mediaDir = dir.filePath("videos");
    writeFile(mediaDir + "/a.mp4", "aaa");
    writeFile(mediaDir + "/b.mp4", "bbb");

    Library lib;
    REQUIRE(lib.open(dir.filePath("lib.db"), dir.filePath("thumbs")).has_value());

    QSignalSpy busySpy(&lib, &Library::busyChanged);
    QSignalSpy errSpy(&lib, &Library::error);
    lib.importFolder(QUrl::fromLocalFile(mediaDir));
    REQUIRE(lib.busy());
    lib.cancelImport();
    REQUIRE(lib.cancelling());
    while (lib.busy()) {
        REQUIRE(busySpy.wait(3000));
    }
    REQUIRE(errSpy.count() == 0);
    REQUIRE(lib.status().startsWith("Import abgebrochen"));
    REQUIRE(lib.statusKind() == "warning");
}

TEST_CASE("Library: importFolder vor open, failed reopen, move-Overflow und thumbnailUrl-Versionierung") {
    QTemporaryDir dir;
    REQUIRE(dir.isValid());
    const QString mediaDir = dir.filePath("videos");
    REQUIRE(QDir().mkpath(mediaDir));

    // importFolder vor open() meldet Fehler und bleibt inaktiv
    {
        Library unopened;
        QSignalSpy errSpy(&unopened, &Library::error);
        unopened.importFolder(QUrl::fromLocalFile(mediaDir));
        REQUIRE_FALSE(unopened.busy());
        REQUIRE(errSpy.count() == 1);
    }

    const QString binDir = dir.filePath("bin");
    writeFile(binDir + "/ffprobe", R"SH(#!/bin/sh
echo '{"format":{"duration":"10","tags":{"title":"Clip","artist":"Chan"}},"streams":[{"codec_type":"video","width":640,"height":360,"avg_frame_rate":"30/1"}]}'
)SH",
              true);
    ScopedPath pathGuard(binDir);
    writeFile(mediaDir + "/a.mp4", "content-aaa");

    const QString thumbDir = dir.filePath("thumbs #1 50%");
    Library lib;
    REQUIRE(lib.open(dir.filePath("lib.db"), thumbDir).has_value());

    QSignalSpy busySpy(&lib, &Library::busyChanged);
    lib.importFolder(QUrl::fromLocalFile(mediaDir));
    while (lib.busy()) {
        REQUIRE(busySpy.wait(5000));
    }
    REQUIRE(lib.totalCount() == 1);
    REQUIRE(lib.stats().contains("11 B"));

    const QVariantMap row = lib.get(0);
    const qint64 id = row.value("id").toLongLong();
    const QString hash = row.value("hash").toString();

    // move() mit INT_MIN/INT_MAX löst keinen Overflow aus
    REQUIRE(lib.createPlaylist("P"));
    const qint64 plId = lib.playlists().at(0).toMap().value("id").toLongLong();
    REQUIRE(lib.addToPlaylist(plId, id) == Library::PlaylistAdded);
    REQUIRE_FALSE(lib.move(plId, id, std::numeric_limits<int>::min()));
    REQUIRE_FALSE(lib.move(plId, id, std::numeric_limits<int>::max()));

    // thumbnailUrl Cache-Busting inkl. Sonderzeichen (#, %)
    const QString thumbFile = QDir(thumbDir).filePath(hash + ".jpg");
    writeFile(thumbFile, "jpg-v0");
    const QString u0 = lib.thumbnailUrl(hash, "", 0.0);
    REQUIRE_FALSE(u0.contains("?v="));
    REQUIRE(QUrl(u0).toLocalFile() == thumbFile);

    lib.clearThumbnailCache();
    writeFile(thumbFile, "jpg-v1");
    const QString u1 = lib.thumbnailUrl(hash, "", 0.0);
    REQUIRE(u1.endsWith("?v=1-0"));
    REQUIRE(QUrl(u1).toLocalFile() == thumbFile);

    // deleteVideo erhöht per-Hash-Epoche
    REQUIRE(lib.addTag(id, "tag1"));
    REQUIRE(lib.deleteVideo(id));
    writeFile(thumbFile, "jpg-v2");
    const QString u2 = lib.thumbnailUrl(hash, "", 0.0);
    REQUIRE(u2.endsWith("?v=1-1"));
    REQUIRE(QUrl(u2).toLocalFile() == thumbFile);

    // Fehlgeschlagenes erneutes open() leert veralteten Zustand
    REQUIRE(lib.playlists().size() == 1);
    lib.importFolder(QUrl::fromLocalFile(mediaDir));
    while (lib.busy()) {
        REQUIRE(busySpy.wait(5000));
    }
    REQUIRE(lib.totalCount() == 1);
    REQUIRE(lib.addTag(lib.get(0).value("id").toLongLong(), "bleibt"));
    REQUIRE(lib.tags().size() == 1);
    REQUIRE(lib.channels().size() == 1);

    REQUIRE_FALSE(lib.open(dir.path(), thumbDir).has_value());
    REQUIRE(lib.libraryPath().isEmpty());
    REQUIRE(lib.totalCount() == 0);
    REQUIRE(lib.visibleCount() == 0);
    REQUIRE(lib.playlists().isEmpty());
    REQUIRE(lib.tags().isEmpty());
    REQUIRE(lib.channels().isEmpty());

    // Fehlgeschlagenes mkpath() bei open() leert ebenfalls vorherigen Zustand
    REQUIRE(lib.open(dir.filePath("ok2.db"), thumbDir).has_value());
    REQUIRE(lib.createPlaylist("Temp"));
    const QString blocker = dir.filePath("not-a-dir");
    writeFile(blocker, "file");
    REQUIRE_FALSE(lib.open(blocker + "/sub/lib.db", thumbDir).has_value());
    CHECK_FALSE(lib.isOpen());
    CHECK(lib.playlists().isEmpty());
}

TEST_CASE("Library: importProbedMedia und openSourceUrl-Validierung") {
    QTemporaryDir dir;
    REQUIRE(dir.isValid());
    Library lib;

    // Ungeöffnete Bibliothek
    Media m;
    m.path = dir.filePath("a.mp4");
    m.title = "Clip A";
    m.channel = "NeuerKanal";
    m.hash = "aaaa1111bbbb2222";
    m.videoId = "abc12345678";
    m.sourceUrl = "https://www.youtube.com/watch?v=abc12345678";
    m.duration = 42.0;
    const auto closedRes = lib.importProbedMedia(m, 0, false);
    CHECK(closedRes.outcome == Library::SingleImportResult::Outcome::Error);

    REQUIRE(lib.open(dir.filePath("single.db"), dir.filePath("thumbs")).has_value());
    REQUIRE(lib.createPlaylist("Queue"));
    const qint64 plId = lib.playlists().first().toMap().value("id").toLongLong();
    lib.setFilter({{"playlist", plId}});

    QSignalSpy resetSpy(&lib, &QAbstractItemModel::modelReset);
    QSignalSpy suggestSpy(&lib, &Library::suggest);
    const auto added = lib.importProbedMedia(m, plId, false);
    REQUIRE(added.outcome == Library::SingleImportResult::Outcome::Added);
    REQUIRE(added.videoId > 0);
    CHECK(resetSpy.count() == 1); // nur ein reload() trotz aktiver Playlist
    CHECK(suggestSpy.count() == 1);
    CHECK(lib.playlists().first().toMap().value("n").toInt() == 1);

    // Duplikat liefert bestehende videoId
    const auto dup = lib.importProbedMedia(m, 0, false);
    CHECK(dup.outcome == Library::SingleImportResult::Outcome::Duplicate);
    CHECK(dup.videoId == added.videoId);

    // Verschobene Datei liefert bestehende videoId
    Media moved = m;
    moved.path = dir.filePath("a_moved.mp4");
    const auto mv = lib.importProbedMedia(moved, 0, true);
    CHECK(mv.outcome == Library::SingleImportResult::Outcome::Moved);
    CHECK(mv.videoId == added.videoId);

    // Ungültige Playlist-ID meldet Hinweis im Statustext
    Media m2 = m;
    m2.path = dir.filePath("b.mp4");
    m2.hash = "cccc3333dddd4444";
    m2.videoId = "def12345678";
    const auto badPl = lib.importProbedMedia(m2, 999999, false);
    CHECK(badPl.outcome == Library::SingleImportResult::Outcome::Added);
    CHECK(badPl.message.contains("Playlist"));

    // openSourceUrl lehnt leere, unsichere und überlange URLs ab
    QSignalSpy errSpy(&lib, &Library::error);
    lib.openSourceUrl("");
    lib.openSourceUrl("file:///etc/passwd");
    lib.openSourceUrl("https://www.youtube.com/watch?v=" + QString(2100, 'a'));
    CHECK(errSpy.count() == 3);
}

TEST_CASE("Library pagination: matchedCount, hasMore und loadMore", "[library][pagination]") {
    QTemporaryDir dir;
    REQUIRE(dir.isValid());
    const QString dbPath = dir.filePath("lib.db");
    const QString thumbDir = dir.filePath("thumbs");

    {
        Database db;
        REQUIRE(db.open(dbPath).has_value());
        QList<ImportItem> items;
        items.reserve(105);
        for (int i = 0; i < 105; ++i) {
            items.push_back(ImportItem{
                .media = Media{.path = QStringLiteral("/v/%1.mp4").arg(i),
                               .title = QStringLiteral("Video %1").arg(i),
                               .channel = QStringLiteral("Kanal"),
                               .description = QString(),
                               .hash = QStringLiteral("hash-%1").arg(i),
                               .duration = 60.0,
                               .fps = 30.0,
                               .width = 1280,
                               .height = 720,
                               .size = 1024},
                .oldPathMissing = false,
            });
        }
        REQUIRE(db.batchInsert(items).added == 105);
    }

    Library lib;
    REQUIRE(lib.open(dbPath, thumbDir).has_value());
    REQUIRE(lib.pageSize() == 100);
    REQUIRE(lib.rowCount() == 100);
    REQUIRE(lib.matchedCount() == 105);
    REQUIRE(lib.hasMore());

    lib.loadMore();
    REQUIRE(lib.rowCount() == 105);
    REQUIRE(lib.matchedCount() == 105);
    REQUIRE_FALSE(lib.hasMore());
}

TEST_CASE("Library pagination: matchedCount bleibt bei nicht geladenen Zeilen korrekt",
          "[library][pagination]") {
    QTemporaryDir dir;
    REQUIRE(dir.isValid());
    const QString dbPath = dir.filePath("lib.db");
    const QString thumbDir = dir.filePath("thumbs");
    QList<qint64> insertedIds;
    qint64 playlistId = 0;

    {
        Database db;
        REQUIRE(db.open(dbPath).has_value());
        QList<ImportItem> items;
        items.reserve(105);
        for (int i = 0; i < 105; ++i) {
            items.push_back(ImportItem{
                .media = Media{.path = QStringLiteral("/v/%1.mp4").arg(i),
                               .title = QStringLiteral("Video %1").arg(i),
                               .channel = QStringLiteral("Kanal"),
                               .description = QString(),
                               .hash = QStringLiteral("hash-%1").arg(i),
                               .duration = 60.0,
                               .fps = 30.0,
                               .width = 1280,
                               .height = 720,
                               .size = 1024},
                .oldPathMissing = false,
            });
        }
        const auto sum = db.batchInsert(items);
        REQUIRE(sum.added == 105);
        insertedIds = sum.insertedIds;
        const auto pl = db.createPlaylist(QStringLiteral("Gross"));
        REQUIRE(pl.has_value());
        playlistId = *pl;
        for (qint64 id : insertedIds) {
            REQUIRE(db.addToPlaylist(playlistId, id).value_or(false));
        }
    }

    Library lib;
    REQUIRE(lib.open(dbPath, thumbDir).has_value());
    lib.setFilter({{"playlist", playlistId}});
    REQUIRE(lib.rowCount() == 100);
    REQUIRE(lib.matchedCount() == 105);
    REQUIRE(lib.hasMore());

    QSet<qint64> loadedIds;
    for (int i = 0; i < lib.rowCount(); ++i) {
        loadedIds.insert(lib.get(i).value("id").toLongLong());
    }
    QList<qint64> unloadedIds;
    for (qint64 id : insertedIds) {
        if (!loadedIds.contains(id)) {
            unloadedIds.push_back(id);
        }
    }
    REQUIRE(unloadedIds.size() >= 2);

    REQUIRE(lib.removeFromPlaylist(playlistId, unloadedIds.at(0)));
    CHECK(lib.matchedCount() == 104);
    CHECK(lib.rowCount() == 100);
    CHECK(lib.hasMore());

    const int revBefore = lib.thumbnailRevision();
    QSignalSpy thumbSpy(&lib, &Library::thumbnailsChanged);
    REQUIRE(lib.deleteVideo(unloadedIds.at(1)));
    CHECK(lib.matchedCount() == 103);
    CHECK(lib.rowCount() == 100);
    CHECK(lib.hasMore());
    CHECK(lib.thumbnailRevision() > revBefore);
    CHECK(thumbSpy.count() >= 1);

    lib.loadMore();
    CHECK(lib.rowCount() == 103);
    CHECK(lib.matchedCount() == 103);
    CHECK_FALSE(lib.hasMore());
}

TEST_CASE("Library pagination: Seite wird nach Löschen und Playlist-Entfernung aufgefüllt",
          "[library][pagination]") {
    QTemporaryDir dir;
    REQUIRE(dir.isValid());
    const QString dbPath = dir.filePath("lib.db");
    const QString thumbDir = dir.filePath("thumbs");
    qint64 playlistId = 0;

    {
        Database db;
        REQUIRE(db.open(dbPath).has_value());
        QList<ImportItem> items;
        items.reserve(105);
        for (int i = 0; i < 105; ++i) {
            items.push_back(ImportItem{
                .media = Media{.path = QStringLiteral("/v/%1.mp4").arg(i),
                               .title = QStringLiteral("Video %1").arg(i),
                               .channel = QStringLiteral("Kanal"),
                               .description = QString(),
                               .hash = QStringLiteral("hash-%1").arg(i),
                               .duration = 60.0,
                               .fps = 30.0,
                               .width = 1280,
                               .height = 720,
                               .size = 1024},
                .oldPathMissing = false,
            });
        }
        const auto sum = db.batchInsert(items);
        REQUIRE(sum.added == 105);
        const auto pl = db.createPlaylist(QStringLiteral("Gross"));
        REQUIRE(pl.has_value());
        playlistId = *pl;
        for (qint64 id : sum.insertedIds) {
            REQUIRE(db.addToPlaylist(playlistId, id).value_or(false));
        }
    }

    Library lib;
    REQUIRE(lib.open(dbPath, thumbDir).has_value());
    REQUIRE(lib.rowCount() == 100);
    REQUIRE(lib.matchedCount() == 105);
    REQUIRE(lib.hasMore());

    // Geladene Zeile löschen -> nächste Zeile rückt nach
    const qint64 loadedId = lib.get(0).value("id").toLongLong();
    REQUIRE(lib.deleteVideo(loadedId));
    CHECK(lib.rowCount() == 100);
    CHECK(lib.matchedCount() == 104);
    CHECK(lib.hasMore());
    QSet<qint64> idsAfterDelete;
    for (int i = 0; i < lib.rowCount(); ++i) {
        idsAfterDelete.insert(lib.get(i).value("id").toLongLong());
    }
    CHECK(idsAfterDelete.size() == 100);
    CHECK_FALSE(idsAfterDelete.contains(loadedId));

    // Playlist-Entfernung einer geladenen Zeile füllt die Seite ebenfalls auf
    lib.setFilter({{"playlist", playlistId}});
    REQUIRE(lib.rowCount() == 100);
    REQUIRE(lib.matchedCount() == 104);
    REQUIRE(lib.hasMore());
    const qint64 removedId = lib.get(0).value("id").toLongLong();
    REQUIRE(lib.removeFromPlaylist(playlistId, removedId));
    CHECK(lib.rowCount() == 100);
    CHECK(lib.matchedCount() == 103);
    CHECK(lib.hasMore());
    QSet<qint64> idsAfterRemove;
    for (int i = 0; i < lib.rowCount(); ++i) {
        idsAfterRemove.insert(lib.get(i).value("id").toLongLong());
    }
    CHECK(idsAfterRemove.size() == 100);
    CHECK_FALSE(idsAfterRemove.contains(removedId));

    // Verschieben am geladenen Seitenrand lädt die nächste Seite nach
    const qint64 boundaryId = lib.get(99).value("id").toLongLong();
    REQUIRE(lib.move(playlistId, boundaryId, 1));
    CHECK(lib.rowCount() == 103);
    CHECK(lib.matchedCount() == 103);
    CHECK_FALSE(lib.hasMore());
    CHECK(lib.get(100).value("id").toLongLong() == boundaryId);

    // Unbekannte IDs ändern nichts und melden einen Fehler
    const int rowsBefore = lib.rowCount();
    CHECK_FALSE(lib.removeFromPlaylist(playlistId, 999999));
    CHECK_FALSE(lib.rate(999999, 3));
    CHECK_FALSE(lib.setWatched(999999, true));
    CHECK_FALSE(lib.deleteVideo(999999));
    CHECK(lib.rowCount() == rowsBefore);

    lib.loadMore();
    CHECK(lib.rowCount() == 103);
    CHECK(lib.matchedCount() == 103);
    CHECK_FALSE(lib.hasMore());
}

TEST_CASE("Library exportTo meldet Datenbankfehler statt Teil-Export", "[library][export]") {
    QTemporaryDir dir;
    REQUIRE(dir.isValid());
    const QString dbPath = dir.filePath("lib.db");
    {
        Database db;
        REQUIRE(db.open(dbPath).has_value());
        REQUIRE(db.batchInsert({ImportItem{.media = Media{.path = QStringLiteral("/v/one.mp4"),
                                                          .title = QStringLiteral("Eins"),
                                                          .channel = QStringLiteral("Kanal"),
                                                          .description = QString(),
                                                          .hash = QStringLiteral("hash-one"),
                                                          .duration = 60.0,
                                                          .fps = 30.0,
                                                          .width = 1280,
                                                          .height = 720,
                                                          .size = 1024},
                                           .oldPathMissing = false}})
                    .added == 1);
    }

    Library lib;
    REQUIRE(lib.open(dbPath, dir.filePath("thumbs")).has_value());
    REQUIRE(lib.rowCount() == 1);

    {
        QSqlDatabase raw =
            QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), QStringLiteral("export_fail_setup"));
        raw.setDatabaseName(dbPath);
        REQUIRE(raw.open());
        QSqlQuery q(raw);
        REQUIRE(q.exec(QStringLiteral("DROP TABLE tags")));
        raw.close();
    }
    QSqlDatabase::removeDatabase(QStringLiteral("export_fail_setup"));

    QSignalSpy errSpy(&lib, &Library::error);
    const QString outPath = dir.filePath("export.json");
    CHECK_FALSE(lib.exportTo(QUrl::fromLocalFile(outPath)));
    CHECK_FALSE(QFile::exists(outPath));
    CHECK(errSpy.count() == 1);
}

TEST_CASE("Library play markiert Video nach erfolgreichem Öffnen als gesehen", "[library][play][watched]") {
    QTemporaryDir dir;
    REQUIRE(dir.isValid());
    const QString videoPath = writeFile(dir.filePath("clip.mp4"), "video");

    Library lib;
    REQUIRE(lib.open(dir.filePath("lib.db"), dir.filePath("thumbs")).has_value());
    lib.setFilter({{"watched", 2}});

    const auto imported = lib.importProbedMedia(Media{.path = videoPath,
                                                      .title = QStringLiteral("Clip"),
                                                      .channel = QStringLiteral("Kanal"),
                                                      .description = QString(),
                                                      .hash = QStringLiteral("hash-play"),
                                                      .duration = 60.0,
                                                      .fps = 30.0,
                                                      .width = 1280,
                                                      .height = 720,
                                                      .size = 1024});
    REQUIRE(imported.outcome == Library::SingleImportResult::Outcome::Added);
    const qint64 id = imported.videoId;
    REQUIRE(id > 0);
    REQUIRE(lib.unwatchedCount() == 1);
    REQUIRE(lib.visibleCount() == 1);
    QSignalSpy errorSpy(&lib, &Library::error);

    QUrl opened;
    lib.setOpenUrlHandlerForTest([&](const QUrl& url) {
        opened = url;
        return true;
    });
    lib.play(id, videoPath);
    CHECK(opened == QUrl::fromLocalFile(videoPath));
    CHECK(lib.byId(id).value("watched").toInt() == 1);
    CHECK(lib.unwatchedCount() == 0);
    CHECK(lib.visibleCount() == 0);
    CHECK(errorSpy.count() == 0);

    // Bereits gesehen: erneutes Abspielen aktualisiert weder Modell noch Zähler.
    QSignalSpy dataSpy(&lib, &Library::dataChanged);
    QSignalSpy updatedSpy(&lib, &Library::videoUpdated);
    lib.play(id, videoPath);
    CHECK(dataSpy.count() == 0);
    CHECK(updatedSpy.count() == 0);

    // Fehlgeschlagenes Öffnen markiert nicht als gesehen.
    const QString secondPath = writeFile(dir.filePath("second.mp4"), "second");
    const auto second = lib.importProbedMedia(Media{.path = secondPath,
                                                    .title = QStringLiteral("Zwei"),
                                                    .channel = QStringLiteral("Kanal"),
                                                    .description = QString(),
                                                    .hash = QStringLiteral("hash-play-2"),
                                                    .duration = 30.0,
                                                    .fps = 30.0,
                                                    .width = 1280,
                                                    .height = 720,
                                                    .size = 512});
    REQUIRE(second.outcome == Library::SingleImportResult::Outcome::Added);
    REQUIRE(lib.visibleCount() == 1);
    lib.setOpenUrlHandlerForTest([](const QUrl&) { return false; });
    lib.play(second.videoId, secondPath);
    CHECK(lib.byId(second.videoId).value("watched").toInt() == 0);
    CHECK(lib.unwatchedCount() == 1);
    CHECK(lib.visibleCount() == 1);
    CHECK(errorSpy.count() == 1);
}

TEST_CASE("Library Auswahl und Sammelaktionen", "[library][selection][bulk]") {
    QTemporaryDir dir;
    REQUIRE(dir.isValid());
    const QString dbPath = dir.filePath("bulk.db");
    {
        Database db;
        REQUIRE(db.open(dbPath).has_value());
        REQUIRE(db.batchInsert({
                                   ImportItem{.media = Media{.path = QStringLiteral("/v/a.mp4"),
                                                             .title = QStringLiteral("Alpha Eins"),
                                                             .channel = QStringLiteral("Kanal"),
                                                             .description = QString(),
                                                             .hash = QStringLiteral("ha"),
                                                             .duration = 60.0,
                                                             .fps = 30.0,
                                                             .width = 1280,
                                                             .height = 720,
                                                             .size = 1024},
                                              .oldPathMissing = false},
                                   ImportItem{.media = Media{.path = QStringLiteral("/v/b.mp4"),
                                                             .title = QStringLiteral("Beta Zwei"),
                                                             .channel = QStringLiteral("Kanal"),
                                                             .description = QString(),
                                                             .hash = QStringLiteral("hb"),
                                                             .duration = 60.0,
                                                             .fps = 30.0,
                                                             .width = 1280,
                                                             .height = 720,
                                                             .size = 1024},
                                              .oldPathMissing = false},
                                   ImportItem{.media = Media{.path = QStringLiteral("/v/c.mp4"),
                                                             .title = QStringLiteral("Gamma Drei"),
                                                             .channel = QStringLiteral("Kanal"),
                                                             .description = QString(),
                                                             .hash = QStringLiteral("hc"),
                                                             .duration = 60.0,
                                                             .fps = 30.0,
                                                             .width = 1280,
                                                             .height = 720,
                                                             .size = 1024},
                                              .oldPathMissing = false},
                               })
                    .added == 3);
    }

    Library lib;
    REQUIRE(lib.open(dbPath, dir.filePath("thumbs")).has_value());
    REQUIRE(lib.rowCount() == 3);
    REQUIRE(lib.matchedCount() == 3);

    const auto roleNames = lib.roleNames();
    const int selectedRole = roleNames.key(QByteArrayLiteral("selected"), -1);
    REQUIRE(selectedRole >= Qt::UserRole);
    const qint64 id0 = lib.get(0).value("id").toLongLong();
    const qint64 id2 = lib.get(2).value("id").toLongLong();

    QSignalSpy selectionSpy(&lib, &Library::selectionChanged);
    REQUIRE(lib.selectionCount() == 0);
    REQUIRE_FALSE(lib.isSelected(id0));
    REQUIRE_FALSE(lib.data(lib.index(0), selectedRole).toBool());

    lib.toggleSelected(id0);
    REQUIRE(lib.selectionCount() == 1);
    REQUIRE(lib.isSelected(id0));
    REQUIRE(lib.data(lib.index(0), selectedRole).toBool());
    REQUIRE(selectionSpy.count() >= 1);

    lib.setRangeSelected(0, 2, true);
    REQUIRE(lib.selectionCount() == 3);
    lib.setRangeSelected(0, 1, false);
    REQUIRE(lib.selectionCount() == 1);
    REQUIRE(lib.isSelected(id2));

    lib.clearSelection();
    REQUIRE(lib.selectionCount() == 0);
    lib.selectAll();
    REQUIRE(lib.selectionCount() == 3);

    // Filterwechsel leert die Auswahl, damit keine unsichtbaren Videos betroffen sind.
    lib.search("Alpha Eins", 0);
    REQUIRE(lib.selectionCount() == 0);
    lib.selectAll();
    REQUIRE(lib.selectionCount() == 1);
    lib.search("", 0);
    REQUIRE(lib.selectionCount() == 0);
    REQUIRE(lib.rowCount() == 3);

    // Sammelaktionen
    lib.selectAll();
    REQUIRE(lib.bulkSetWatched(true));
    REQUIRE(lib.selectionCount() == 0);
    for (int i = 0; i < lib.rowCount(); ++i) {
        CHECK(lib.get(i).value("watched").toInt() == 1);
    }

    lib.selectAll();
    REQUIRE(lib.bulkRate(4));
    REQUIRE(lib.selectionCount() == 0);
    for (int i = 0; i < lib.rowCount(); ++i) {
        CHECK(lib.get(i).value("rating").toInt() == 4);
    }

    lib.selectAll();
    REQUIRE(lib.bulkAddTag("Batch"));
    REQUIRE(lib.selectionCount() == 0);
    for (int i = 0; i < lib.rowCount(); ++i) {
        CHECK(lib.get(i).value("tags").toString().contains("Batch"));
    }

    REQUIRE(lib.createPlaylist("BatchList"));
    const qint64 playlistId = lib.playlists().first().toMap().value("id").toLongLong();
    lib.selectAll();
    REQUIRE(lib.bulkAddToPlaylist(playlistId) == 3);
    REQUIRE(lib.selectionCount() == 0);
    lib.selectAll();
    REQUIRE(lib.bulkAddToPlaylist(playlistId) == 0);
    lib.selectAll();
    REQUIRE(lib.bulkAddToPlaylist(999999) == -1);
    REQUIRE(lib.selectionCount() == 3);
    lib.clearSelection();

    lib.setFilter({{"playlist", playlistId}});
    REQUIRE(lib.rowCount() == 3);
    lib.selectAll();
    REQUIRE(lib.bulkRemoveFromPlaylist(playlistId));
    REQUIRE(lib.selectionCount() == 0);
    REQUIRE(lib.rowCount() == 0);
    lib.setFilter({});
    REQUIRE(lib.rowCount() == 3);

    lib.clearSelection();
    REQUIRE_FALSE(lib.bulkSetWatched(false));
    REQUIRE_FALSE(lib.bulkRate(3));
    REQUIRE_FALSE(lib.bulkAddTag("Leer"));
    REQUIRE(lib.bulkAddToPlaylist(playlistId) == -1);
    REQUIRE_FALSE(lib.bulkRemoveFromPlaylist(playlistId));
    REQUIRE_FALSE(lib.bulkDelete());

    lib.selectAll();
    QSignalSpy removedSpy(&lib, &Library::videoRemoved);
    REQUIRE(lib.bulkDelete());
    REQUIRE(lib.selectionCount() == 0);
    REQUIRE(removedSpy.count() == 3);
    REQUIRE(lib.totalCount() == 0);
    REQUIRE(lib.rowCount() == 0);
}

TEST_CASE("Library Bestandsprüfung, Play-Status und Undo", "[library][missing][undo]") {
    QTemporaryDir dir;
    REQUIRE(dir.isValid());
    const QString pathA = writeFile(dir.filePath("a.mp4"), "a");
    const QString pathB = writeFile(dir.filePath("b.mp4"), "b");

    Library lib;
    REQUIRE(lib.open(dir.filePath("lib.db"), dir.filePath("thumbs")).has_value());
    const auto a = lib.importProbedMedia(Media{.path = pathA,
                                               .title = QStringLiteral("Alpha"),
                                               .channel = QStringLiteral("Kanal"),
                                               .description = QString(),
                                               .hash = QStringLiteral("hash-a"),
                                               .duration = 60.0,
                                               .fps = 30.0,
                                               .width = 1280,
                                               .height = 720,
                                               .size = 512});
    const auto b = lib.importProbedMedia(Media{.path = pathB,
                                               .title = QStringLiteral("Beta"),
                                               .channel = QStringLiteral("Kanal"),
                                               .description = QString(),
                                               .hash = QStringLiteral("hash-b"),
                                               .duration = 30.0,
                                               .fps = 30.0,
                                               .width = 1280,
                                               .height = 720,
                                               .size = 256});
    REQUIRE(a.outcome == Library::SingleImportResult::Outcome::Added);
    REQUIRE(b.outcome == Library::SingleImportResult::Outcome::Added);
    const qint64 idA = a.videoId;
    const qint64 idB = b.videoId;

    // Fehlgeschlagenes Öffnen markiert die Datei sofort als fehlend.
    QSignalSpy errorSpy(&lib, &Library::error);
    lib.setOpenUrlHandlerForTest([](const QUrl&) { return true; });
    REQUIRE(QFile::remove(pathB));
    lib.play(idB, pathB);
    CHECK(lib.byId(idB).value("missing").toInt() == 1);
    CHECK(lib.byId(idB).value("watched").toInt() == 0);
    CHECK(errorSpy.count() == 1);

    // Erfolgreiches Öffnen setzt den Status zurück und markiert als gesehen.
    writeFile(pathB, "b2");
    lib.play(idB, pathB);
    CHECK(lib.byId(idB).value("missing").toInt() == 0);
    CHECK(lib.byId(idB).value("watched").toInt() == 1);

    // Manuelle Bestandsprüfung und Fehlt-Filter.
    REQUIRE(QFile::remove(pathB));
    lib.checkFiles();
    CHECK(lib.byId(idA).value("missing").toInt() == 0);
    CHECK(lib.byId(idB).value("missing").toInt() == 1);
    CHECK_FALSE(lib.status().isEmpty());
    lib.setFilter({{"missing", 2}});
    CHECK(lib.matchedCount() == 1);
    CHECK(lib.rowCount() == 1);
    CHECK(lib.get(0).value("id").toLongLong() == idB);
    lib.setFilter({});
    CHECK(lib.matchedCount() == 2);

    // Löschen mit Metadaten und anschließendes Wiederherstellen per Undo.
    REQUIRE(lib.rate(idA, 4));
    REQUIRE(lib.setWatched(idA, true));
    REQUIRE(lib.addTag(idA, "Wichtig"));
    REQUIRE(lib.setColor("Wichtig", "#3fb950"));
    REQUIRE(lib.createPlaylist("Liste"));
    const qint64 playlistId = lib.playlists().at(0).toMap().value("id").toLongLong();
    REQUIRE(lib.addToPlaylist(playlistId, idA) == Library::PlaylistAdded);

    QSignalSpy undoSpy(&lib, &Library::undoAvailableChanged);
    CHECK_FALSE(lib.undoAvailable());
    REQUIRE(lib.deleteVideo(idA));
    CHECK(lib.undoAvailable());
    CHECK(undoSpy.count() == 1);
    CHECK(lib.byId(idA).isEmpty());
    REQUIRE(lib.undoDelete());
    CHECK_FALSE(lib.undoAvailable());
    CHECK(undoSpy.count() == 2);
    const auto restored = lib.byId(idA);
    CHECK(restored.value("id").toLongLong() == idA);
    CHECK(restored.value("title").toString() == "Alpha");
    CHECK(restored.value("rating").toInt() == 4);
    CHECK(restored.value("watched").toInt() == 1);
    CHECK(restored.value("tags").toString().contains("Wichtig"));
    CHECK(lib.color("Wichtig") == "#3fb950");
    lib.setFilter({{"playlist", playlistId}});
    CHECK(lib.matchedCount() == 1);
    CHECK(lib.get(0).value("id").toLongLong() == idA);
    lib.setFilter({});
    CHECK(lib.totalCount() == 2);
    CHECK_FALSE(lib.undoDelete());
}
