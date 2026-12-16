#include "thumbnails.hpp"

#include <QColor>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QImage>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QUrl>
#include <catch2/catch_test_macros.hpp>
#include <cstdlib>

TEST_CASE("ThumbnailCache: scales PNG sidecar into cache and emits ready", "[thumbnails]") {
    QTemporaryDir dir;
    REQUIRE(dir.isValid());
    const QString cacheDir = dir.filePath("cache");

    const QString video = dir.filePath("movie.mp4");
    QFile vf(video);
    REQUIRE(vf.open(QIODevice::WriteOnly));
    vf.write("dummy");
    vf.close();

    // 1280x720 PNG sidecar should be scaled down to max 480x270 JPEG
    QImage big(1280, 720, QImage::Format_RGB32);
    big.fill(QColor("#3388cc"));
    REQUIRE(big.save(dir.filePath("movie.png"), "PNG"));

    ThumbnailCache cache;
    cache.setCacheDir(cacheDir);
    CHECK(cache.cacheDir() == cacheDir);

    const QString hash = QStringLiteral("0123456789abcdef0123456789abcdef");
    QSignalSpy spy(&cache, &ThumbnailCache::ready);

    // First call queues generation and returns empty string
    CHECK(cache.request(hash, video, 120.0).isEmpty());
    REQUIRE(spy.wait(5000));
    CHECK(spy.count() == 1);
    CHECK(spy.at(0).at(0).toString() == hash);

    // Second call returns file:// URL immediately
    const QString url = cache.request(hash, video, 120.0);
    REQUIRE(url.startsWith(QStringLiteral("file://")));
    const QString local = QUrl(url).toLocalFile();
    REQUIRE(QFile::exists(local));

    QImage loaded(local);
    REQUIRE_FALSE(loaded.isNull());
    CHECK(loaded.width() == 480);
    CHECK(loaded.height() == 270);

    // Removing deletes the cached JPEG
    cache.remove(hash);
    CHECK_FALSE(QFile::exists(local));
}

TEST_CASE("ThumbnailCache: rejects unsafe hashes and handles missing sidecar", "[thumbnails]") {
    QTemporaryDir dir;
    REQUIRE(dir.isValid());

    ThumbnailCache cache;
    // Empty cacheDir returns empty
    CHECK(cache.request(QStringLiteral("abcdef0123456789"), dir.filePath("a.mp4"), 10.0).isEmpty());

    cache.setCacheDir(dir.filePath("cache"));
    CHECK(cache.request(QStringLiteral("../evil"), dir.filePath("a.mp4"), 10.0).isEmpty());
    CHECK(cache.request(QStringLiteral("foo/bar"), dir.filePath("a.mp4"), 10.0).isEmpty());
    CHECK(cache.request(QString(), dir.filePath("a.mp4"), 10.0).isEmpty());
}

TEST_CASE("ThumbnailCache: supports JPG sidecar and clear()", "[thumbnails]") {
    QTemporaryDir dir;
    REQUIRE(dir.isValid());
    const QString cacheDir = dir.filePath("cache");

    const QString video = dir.filePath("clip.mkv");
    QFile vf(video);
    REQUIRE(vf.open(QIODevice::WriteOnly));
    vf.write("dummy");
    vf.close();

    QImage img(640, 360, QImage::Format_RGB32);
    img.fill(QColor("#22aa66"));
    REQUIRE(img.save(dir.filePath("clip.jpg"), "JPEG", 90));

    ThumbnailCache cache;
    cache.setCacheDir(cacheDir);
    CHECK(cache.stats().count == 0);
    CHECK(cache.stats().bytes == 0);
    const QString hash = QStringLiteral("fedcba9876543210");
    QSignalSpy spy(&cache, &ThumbnailCache::ready);

    CHECK(cache.request(hash, video, 45.0).isEmpty());
    REQUIRE(spy.wait(5000));

    const QString url = cache.request(hash, video, 45.0);
    REQUIRE(url.startsWith(QStringLiteral("file://")));
    const QString local = QUrl(url).toLocalFile();
    REQUIRE(QFile::exists(local));

    const auto st = cache.stats();
    CHECK(st.count == 1);
    CHECK(st.bytes > 0);

    cache.clear();
    CHECK_FALSE(QFile::exists(local));
    CHECK(cache.stats().count == 0);
    CHECK(cache.stats().bytes == 0);

    // clear() räumt auch verwaiste .jpg.part-Dateien auf
    const QString stray = QDir(cacheDir).filePath("deadbeef.jpg.part");
    QFile sf(stray);
    REQUIRE(sf.open(QIODevice::WriteOnly));
    sf.write("partial");
    sf.close();
    CHECK(cache.stats().count == 0);
    cache.clear();
    CHECK_FALSE(QFile::exists(stray));
}

TEST_CASE("ThumbnailCache: clear() suppresses stale queued jobs", "[thumbnails]") {
    QTemporaryDir dir;
    REQUIRE(dir.isValid());
    const QString cacheDir = dir.filePath("cache");

    const QString video = dir.filePath("clip.mp4");
    QFile vf(video);
    REQUIRE(vf.open(QIODevice::WriteOnly));
    vf.write("dummy");
    vf.close();

    QImage img(640, 360, QImage::Format_RGB32);
    img.fill(QColor("#cc4422"));
    REQUIRE(img.save(dir.filePath("clip.png"), "PNG"));

    ThumbnailCache cache;
    cache.setCacheDir(cacheDir);
    const QString hash = QStringLiteral("1122334455667788");
    CHECK(cache.request(hash, video, 10.0).isEmpty());
    cache.clear();
    // Nach clear() darf kein Thumbnail im Cache liegen
    QSignalSpy spy(&cache, &ThumbnailCache::ready);
    spy.wait(200);
    CHECK(cache.stats().count == 0);
}

TEST_CASE("ThumbnailCache: Verzeichnis-Sidecar, Alpha-Compositing, relativer Pfad und %-CacheDir",
          "[thumbnails]") {
    QTemporaryDir dir;
    REQUIRE(dir.isValid());

    SECTION("setCacheDir normalisiert relative Pfade absolut") {
        const QString oldCwd = QDir::currentPath();
        struct RestoreCwd {
            QString p;
            ~RestoreCwd() { QDir::setCurrent(p); }
        } guard{oldCwd};
        REQUIRE(QDir::setCurrent(dir.path()));
        ThumbnailCache cache;
        cache.setCacheDir("rel/thumbs");
        CHECK(QDir::isAbsolutePath(cache.cacheDir()));
        CHECK(cache.cacheDir() == dir.filePath("rel/thumbs"));
    }

    SECTION("Verzeichnis als .png-Sidecar wird übersprungen") {
        const QString video = dir.filePath("clip.mp4");
        QFile vf(video);
        REQUIRE(vf.open(QIODevice::WriteOnly));
        vf.write("dummy");
        vf.close();
        REQUIRE(QDir(dir.path()).mkdir("clip.png"));

        QImage fallback(160, 90, QImage::Format_RGB32);
        fallback.fill(QColor("#11aa55"));
        REQUIRE(fallback.save(dir.filePath("clip.jpg"), "JPEG", 95));

        ThumbnailCache cache;
        cache.setCacheDir(dir.filePath("cache"));
        QSignalSpy spy(&cache, &ThumbnailCache::ready);
        REQUIRE(cache.request("aaaa1111bbbb2222", video, 10.0).isEmpty());
        REQUIRE(spy.wait(5000));
        const QString local = QUrl(cache.request("aaaa1111bbbb2222", video, 10.0)).toLocalFile();
        REQUIRE(QFileInfo(local).isFile());
    }

    SECTION("Transparentes PNG-Sidecar wird auf #141a22 komponiert") {
        const QString video = dir.filePath("alpha.mp4");
        QFile vf(video);
        REQUIRE(vf.open(QIODevice::WriteOnly));
        vf.write("dummy");
        vf.close();

        QImage transparent(160, 90, QImage::Format_ARGB32);
        transparent.fill(Qt::transparent);
        REQUIRE(transparent.save(dir.filePath("alpha.png"), "PNG"));

        ThumbnailCache cache;
        cache.setCacheDir(dir.filePath("cache"));
        QSignalSpy spy(&cache, &ThumbnailCache::ready);
        REQUIRE(cache.request("cccc3333dddd4444", video, 10.0).isEmpty());
        REQUIRE(spy.wait(5000));
        QImage out(QUrl(cache.request("cccc3333dddd4444", video, 10.0)).toLocalFile());
        REQUIRE_FALSE(out.isNull());
        const QColor px = out.pixelColor(out.width() / 2, out.height() / 2);
        CHECK(std::abs(px.red() - 0x14) <= 6);
        CHECK(std::abs(px.green() - 0x1a) <= 6);
        CHECK(std::abs(px.blue() - 0x22) <= 6);
    }

    SECTION("ffmpeg nutzt -nostdin und -f mjpeg bei Prozentzeichen im Cache-Pfad") {
        const QString binDir = dir.filePath("bin");
        REQUIRE(QDir().mkpath(binDir));
        const QString sample = dir.filePath("sample.jpg");
        QImage img(160, 90, QImage::Format_RGB32);
        img.fill(QColor("#336699"));
        REQUIRE(img.save(sample, "JPEG", 90));

        const QString argsFile = dir.filePath("args.txt");
        const QString script = binDir + "/ffmpeg";
        QFile sf(script);
        REQUIRE(sf.open(QIODevice::WriteOnly));
        sf.write("#!/bin/sh\nset -eu\n");
        sf.write("printf '%s\\n' \"$@\" > \"" + argsFile.toUtf8() + "\"\n");
        sf.write("last=''\nfor a in \"$@\"; do last=\"$a\"; done\n");
        sf.write("cp \"" + sample.toUtf8() + "\" \"$last\"\n");
        sf.close();
        REQUIRE(sf.setPermissions(QFileDevice::ReadOwner | QFileDevice::WriteOwner | QFileDevice::ExeOwner));

        const bool hadPath = qEnvironmentVariableIsSet("PATH");
        const QByteArray oldPath = qgetenv("PATH");
        struct RestorePath {
            bool had;
            QByteArray val;
            ~RestorePath() {
                if (had) {
                    qputenv("PATH", val);
                } else {
                    qunsetenv("PATH");
                }
            }
        } pathGuard{hadPath, oldPath};
        qputenv("PATH", binDir.toLocal8Bit() + ':' + oldPath);

        const QString video = dir.filePath("nosidecar.mp4");
        QFile vf(video);
        REQUIRE(vf.open(QIODevice::WriteOnly));
        vf.write("dummy");
        vf.close();

        const QString pctCache = dir.filePath("cache 100%03d #1");
        ThumbnailCache cache;
        cache.setCacheDir(pctCache);
        QSignalSpy spy(&cache, &ThumbnailCache::ready);
        REQUIRE(cache.request("eeee5555ffff6666", video, 12.0).isEmpty());
        REQUIRE(spy.wait(5000));

        const QString url = cache.request("eeee5555ffff6666", video, 12.0);
        REQUIRE(QUrl(url).toLocalFile() == QDir(pctCache).filePath("eeee5555ffff6666.jpg"));
        REQUIRE(QFileInfo(QUrl(url).toLocalFile()).isFile());

        QFile af(argsFile);
        REQUIRE(af.open(QIODevice::ReadOnly));
        const QStringList args = QString::fromUtf8(af.readAll()).split('\n', Qt::SkipEmptyParts);
        CHECK(args.contains("-nostdin"));
        const qsizetype fIdx = args.indexOf("-f");
        REQUIRE(fIdx >= 0);
        REQUIRE(fIdx + 1 < args.size());
        CHECK(args[fIdx + 1] == "mjpeg");

        // Defektes .webp-Sidecar fällt auf gültiges .jpg-Sidecar zurück
        const QString vBoth = dir.filePath("corrupt_both.mp4");
        QFile vb(vBoth);
        REQUIRE(vb.open(QIODevice::WriteOnly));
        vb.write("dummy");
        vb.close();
        QFile badWebp(dir.filePath("corrupt_both.webp"));
        REQUIRE(badWebp.open(QIODevice::WriteOnly));
        badWebp.write("not-a-valid-webp");
        badWebp.close();
        REQUIRE(QFile::copy(sample, dir.filePath("corrupt_both.jpg")));
        QFile::remove(argsFile);
        QSignalSpy spyBoth(&cache, &ThumbnailCache::ready);
        REQUIRE(cache.request("1111222233334444", vBoth, 10.0).isEmpty());
        REQUIRE(spyBoth.wait(5000));
        CHECK_FALSE(QFile::exists(argsFile)); // jpg-Sidecar verwendet, kein ffmpeg

        // Defektes .webp-Sidecar ohne weiteres Sidecar fällt auf ffmpeg zurück
        const QString vOnly = dir.filePath("corrupt_only.mp4");
        QFile vo(vOnly);
        REQUIRE(vo.open(QIODevice::WriteOnly));
        vo.write("dummy");
        vo.close();
        QFile badWebp2(dir.filePath("corrupt_only.webp"));
        REQUIRE(badWebp2.open(QIODevice::WriteOnly));
        badWebp2.write("not-a-valid-webp");
        badWebp2.close();
        QSignalSpy spyOnly(&cache, &ThumbnailCache::ready);
        REQUIRE(cache.request("5555666677778888", vOnly, 10.0).isEmpty());
        REQUIRE(spyOnly.wait(5000));
        CHECK(QFile::exists(argsFile)); // ffmpeg als Fallback genutzt
    }
}
