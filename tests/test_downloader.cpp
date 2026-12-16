#include "downloader.hpp"
#include "library.hpp"
#include "media.hpp"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>
#include <QUrl>
#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>
#include <unistd.h>

namespace {

struct ScopedPathReplace {
    bool hadOldPath;
    QByteArray oldPath;
    explicit ScopedPathReplace(const QString& prepend)
        : hadOldPath(qEnvironmentVariableIsSet("PATH")), oldPath(qgetenv("PATH")) {
        const QByteArray dirBytes = prepend.toLocal8Bit();
        qputenv("PATH", oldPath.isEmpty() ? dirBytes : (dirBytes + ':' + oldPath));
    }
    ~ScopedPathReplace() {
        if (hadOldPath) {
            qputenv("PATH", oldPath);
        } else {
            qunsetenv("PATH");
        }
    }
};

QString writeScript(const QString& path, const QByteArray& data,
                    QFileDevice::Permissions perms = QFileDevice::ReadOwner | QFileDevice::WriteOwner |
                                                     QFileDevice::ExeOwner) {
    QDir().mkpath(QFileInfo(path).absolutePath());
    QFile f(path);
    REQUIRE(f.open(QIODevice::WriteOnly | QIODevice::Truncate));
    REQUIRE(f.write(data) == data.size());
    f.close();
    REQUIRE(f.setPermissions(perms));
    return path;
}

QString writeFakeFfprobe(const QString& binDir) {
    return writeScript(binDir + "/ffprobe", R"SH(#!/bin/sh
echo '{"format":{"duration":"95.5","tags":{"title":"Fallback Titel","artist":"FallbackKanal"}},"streams":[{"codec_type":"video","width":1920,"height":1080,"avg_frame_rate":"30/1"}]}'
)SH");
}

} // namespace

TEST_CASE("Downloader: URL-Validierung, Kanonisierung, Fortschritt und Prüfsumme") {
    SECTION("Gültige YouTube-URLs werden kanonisiert") {
        const auto a =
            Downloader::parseYouTubeUrl("https://www.youtube.com/watch?v=dQw4w9WgXcQ&list=PL123&si=abc");
        REQUIRE(a.has_value());
        CHECK(a->videoId == "dQw4w9WgXcQ");
        CHECK(a->canonicalUrl == "https://www.youtube.com/watch?v=dQw4w9WgXcQ");

        const auto b = Downloader::parseYouTubeUrl("  https://youtu.be/abcDEF12_-9?t=42  ");
        REQUIRE(b.has_value());
        CHECK(b->videoId == "abcDEF12_-9");
        CHECK(b->canonicalUrl == "https://www.youtube.com/watch?v=abcDEF12_-9");

        const auto c = Downloader::parseYouTubeUrl("https://m.youtube.com/shorts/12345678901");
        REQUIRE(c.has_value());
        CHECK(c->videoId == "12345678901");

        const auto d = Downloader::parseYouTubeUrl("https://music.youtube.com/watch?v=12345678901");
        REQUIRE(d.has_value());
        CHECK(d->videoId == "12345678901");

        const auto e = Downloader::parseYouTubeUrl("https://youtube.com/live/12345678901");
        REQUIRE(e.has_value());
        CHECK(e->videoId == "12345678901");

        const auto f = Downloader::parseYouTubeUrl("https://www.youtube.com/embed/12345678901");
        REQUIRE(f.has_value());
        CHECK(f->videoId == "12345678901");
    }

    SECTION("Unsichere, fremde und Playlist-URLs werden abgelehnt") {
        CHECK_FALSE(Downloader::parseYouTubeUrl("").has_value());
        CHECK_FALSE(Downloader::parseYouTubeUrl("--exec=id").has_value());
        CHECK_FALSE(Downloader::parseYouTubeUrl("http://www.youtube.com/watch?v=dQw4w9WgXcQ").has_value());
        CHECK_FALSE(Downloader::parseYouTubeUrl("file:///etc/passwd").has_value());
        CHECK_FALSE(Downloader::parseYouTubeUrl("javascript:alert(1)").has_value());
        CHECK_FALSE(
            Downloader::parseYouTubeUrl("https://user:pass@youtube.com/watch?v=dQw4w9WgXcQ").has_value());
        CHECK_FALSE(Downloader::parseYouTubeUrl("https://youtube.com:8443/watch?v=dQw4w9WgXcQ").has_value());
        CHECK_FALSE(Downloader::parseYouTubeUrl("https://evil-youtube.com/watch?v=dQw4w9WgXcQ").has_value());
        CHECK_FALSE(Downloader::parseYouTubeUrl("https://example.com/watch?v=dQw4w9WgXcQ").has_value());
        CHECK_FALSE(Downloader::parseYouTubeUrl("https://www.youtube.com/watch?v=zuKurz").has_value());
        CHECK_FALSE(Downloader::parseYouTubeUrl("https://youtu.be/dQw4w9WgXcQ/extra").has_value());
        CHECK_FALSE(
            Downloader::parseYouTubeUrl("https://www.youtube.com/watch?v=dQw4w9WgXcQ%0A").has_value());
        CHECK_FALSE(Downloader::parseYouTubeUrl("https://youtu.be/dQw4w9WgXcQ%0A").has_value());
        CHECK_FALSE(Downloader::parseYouTubeUrl("https://www.youtube.com/shorts/dQw4w9WgXc%2F").has_value());
        CHECK_FALSE(Downloader::parseYouTubeUrl("https://www.youtube.com/shorts/dQw4w9WgXc%20").has_value());
        CHECK_FALSE(Downloader::parseYouTubeUrl("https://www.youtube.com/shorts/dQw4w9WgXcQ%0A").has_value());

        const auto pl = Downloader::parseYouTubeUrl("https://www.youtube.com/playlist?list=PL12345");
        REQUIRE_FALSE(pl.has_value());
        CHECK(pl.error().contains(QStringLiteral("playlist"), Qt::CaseInsensitive));
    }

    SECTION("Qualitäts-Normalisierung und Formate") {
        CHECK(Downloader::normalizeQuality("1080") == "1080");
        CHECK(Downloader::normalizeQuality("  MP4 ") == "mp4");
        CHECK(Downloader::normalizeQuality("unbekannt") == "best");
        CHECK(Downloader::formatSpecForQuality("720").contains("720"));
        CHECK(Downloader::formatSpecForQuality("mp4").contains("mp4"));
    }

    SECTION("Fortschrittszeilen inkl. '|' im Titel") {
        const auto s = Downloader::parseProgressLine(
            "FILMSPIND_PROG: 50.0%|500|1000|NA|2.50MiB/s|00:12|Teil 1 | Teil 2");
        REQUIRE(s.has_value());
        CHECK(s->progress == Catch::Approx(0.5));
        CHECK(s->speed == "2.50MiB/s");
        CHECK(s->eta == "00:12");
        CHECK(s->title == "Teil 1 | Teil 2");

        const auto sPct = Downloader::parseProgressLine("FILMSPIND_PROG:  64.5%|NA|NA|NA|NA|NA|NA");
        REQUIRE(sPct.has_value());
        CHECK(sPct->progress == Catch::Approx(0.645));
        CHECK(sPct->speed.isEmpty());
        CHECK(sPct->title.isEmpty());

        CHECK_FALSE(Downloader::parseProgressLine("andere zeile").has_value());
        CHECK_FALSE(Downloader::parseProgressLine("FILMSPIND_PROG:zu|wenig|felder").has_value());

        const auto sInf = Downloader::parseProgressLine("FILMSPIND_PROG:NA|inf|inf|NA|NA|NA|NA");
        REQUIRE(sInf.has_value());
        CHECK(sInf->progress == Catch::Approx(-1.0));
        const auto sNan = Downloader::parseProgressLine("FILMSPIND_PROG:NA|nan|100|NA|NA|NA|NA");
        REQUIRE(sNan.has_value());
        CHECK(sNan->progress == Catch::Approx(-1.0));
    }

    SECTION("SHA2-256SUMS, Release-Tags und Update-URL-Allowlist") {
        const QByteArray sums =
            "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa  yt-dlp.exe\n"
            "64DC23FCD1838B1C085D20B4E60C63ADD7D8847F93348F58F28DC91DDF9A07CF  yt-dlp\r\n"
            "bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb *yt-dlp.tar.gz\n";
        const auto h = Downloader::parseSha256Sums(sums, "yt-dlp");
        REQUIRE(h.has_value());
        CHECK(*h == "64dc23fcd1838b1c085d20b4e60c63add7d8847f93348f58f28dc91ddf9a07cf");
        CHECK_FALSE(Downloader::parseSha256Sums(sums, "nichtda").has_value());
        CHECK_FALSE(Downloader::parseSha256Sums("kurz  yt-dlp\n", "yt-dlp").has_value());

        CHECK(Downloader::isAllowedUpdateUrl(QUrl("https://github.com/yt-dlp/yt-dlp/releases/latest")));
        CHECK(Downloader::isAllowedUpdateUrl(QUrl("https://release-assets.githubusercontent.com/abc")));
        CHECK(Downloader::isAllowedUpdateUrl(QUrl("https://objects.githubusercontent.com/abc")));
        CHECK_FALSE(Downloader::isAllowedUpdateUrl(QUrl("http://github.com/yt-dlp/yt-dlp/releases/latest")));
        CHECK_FALSE(Downloader::isAllowedUpdateUrl(QUrl("https://github.com/other/repo/releases/latest")));
        CHECK_FALSE(Downloader::isAllowedUpdateUrl(QUrl("https://evil.example/yt-dlp")));
        CHECK_FALSE(Downloader::isAllowedUpdateUrl(
            QUrl("https://github.com/yt-dlp/yt-dlp/../../other/repo/releases/latest")));
        CHECK_FALSE(Downloader::isAllowedUpdateUrl(
            QUrl("https://github.com/yt-dlp/yt-dlp/%2e%2e/%2e%2e/other/repo")));
        CHECK_FALSE(
            Downloader::isAllowedUpdateUrl(QUrl("https://github.com/yt-dlp/yt-dlp/releases%2flatest")));

        const auto tag = Downloader::parseReleaseTagFromLocation(
            QUrl("https://github.com/yt-dlp/yt-dlp/releases/tag/2026.12.12"));
        REQUIRE(tag.has_value());
        CHECK(*tag == "2026.12.12");
        CHECK_FALSE(Downloader::parseReleaseTagFromLocation(
                        QUrl("https://github.com/yt-dlp/yt-dlp/releases/tag/v1-evil"))
                        .has_value());
        CHECK_FALSE(Downloader::parseReleaseTagFromLocation(
                        QUrl("https://github.com/yt-dlp/yt-dlp/releases/tag/2026.12.12%0A"))
                        .has_value());
        CHECK_FALSE(Downloader::parseReleaseTagFromLocation(
                        QUrl("https://github.com/other/yt-dlp/releases/tag/2026.12.12"))
                        .has_value());
    }
}

TEST_CASE("Downloader: Download, Einzeldatei-Import, Playlist-Zuordnung und Vorab-Duplikat") {
    QTemporaryDir dir;
    REQUIRE(dir.isValid());
    const QString binDir = dir.filePath("bin");
    const QString dlDir = dir.filePath("downloads");
    writeFakeFfprobe(binDir);

    const QString argsLog = dir.filePath("ytdlp_args.log");
    const QString script = QString(R"SH(#!/bin/sh
if [ "$1" = "--version" ]; then
    echo "2026.12.12"
    exit 0
fi
printf '%s\n' "$@" > "%1"
out_dir="."
while [ $# -gt 0 ]; do
    if [ "$1" = "--paths" ]; then
        out_dir="$2"
        shift 2
        continue
    fi
    shift
done
mkdir -p "$out_dir"
video="$out_dir/Mein Video [vid12345678].mp4"
printf 'fake-video-bytes' > "$video"
cat > "$out_dir/Mein Video [vid12345678].info.json" <<'JSON'
{"id":"vid12345678","extractor_key":"Youtube","title":"Mein Video","channel":"TestKanal","description":"Hallo Welt","webpage_url":"https://www.youtube.com/watch?v=vid12345678"}
JSON
echo "FILMSPIND_PROG: 42.0%|420|1000|NA|3.1MiB/s|00:05|Mein Video"
echo "FILMSPIND_FILE:$video"
)SH")
                               .arg(argsLog);
    writeScript(binDir + "/yt-dlp", script.toUtf8());
    ScopedPathReplace pathGuard(binDir);

    Library lib;
    REQUIRE(lib.open(dir.filePath("lib.db"), dir.filePath("thumbs")).has_value());
    REQUIRE(lib.createPlaylist("Später ansehen"));
    const qint64 plId = lib.playlists().first().toMap().value("id").toLongLong();

    Downloader dl(&lib);
    dl.setManagedBinDir(dir.filePath("managed"));
    dl.setDownloadDir(dlDir);
    dl.refreshTools();
    REQUIRE(QTest::qWaitFor([&] { return dl.ytDlpVersion() == "2026.12.12"; }, 3000));
    CHECK(dl.ytDlpAvailable());
    CHECK_FALSE(dl.ytDlpManaged());

    QSignalSpy doneSpy(&dl, &Downloader::downloadFinished);
    const QVariantMap enq = dl.enqueue("https://youtu.be/vid12345678?si=xyz", "1080", dlDir, plId);
    REQUIRE(enq.value("ok").toBool());
    REQUIRE(doneSpy.wait(5000));
    CHECK(doneSpy.at(0).at(2).toBool()); // added == true
    CHECK_FALSE(dl.busy());

    // Prüfen, dass '--' vor der kanonischen URL übergeben wurde
    QFile logFile(argsLog);
    REQUIRE(logFile.open(QIODevice::ReadOnly));
    const QStringList logged = QString::fromUtf8(logFile.readAll()).split('\n', Qt::SkipEmptyParts);
    const qsizetype ddIdx = logged.indexOf("--");
    REQUIRE(ddIdx >= 0);
    REQUIRE(ddIdx + 1 < logged.size());
    CHECK(logged.at(ddIdx + 1) == "https://www.youtube.com/watch?v=vid12345678");
    CHECK(logged.contains("--no-playlist"));
    CHECK(logged.contains("--no-simulate"));
    CHECK(logged.contains("--no-quiet"));
    CHECK(logged.contains("--progress"));

    // Nicht-lokale Download-Ordner-URLs werden ignoriert
    const QString prevDir = dl.downloadDir();
    dl.setDownloadDirUrl(QUrl("https://example.com/nope"));
    CHECK(dl.downloadDir() == prevDir);

    // Video wurde direkt importiert inkl. video_id, source_url und Playlist
    REQUIRE(lib.totalCount() == 1);
    const QVariantMap row = lib.get(0);
    CHECK(row.value("title").toString() == "Mein Video");
    CHECK(row.value("video_id").toString() == "vid12345678");
    CHECK(row.value("source_url").toString() == "https://www.youtube.com/watch?v=vid12345678");
    CHECK(lib.playlists().first().toMap().value("n").toInt() == 1);

    // Vorab-Duplikaterkennung verhindert erneuten Download
    const QVariantMap dup = dl.enqueue("https://www.youtube.com/watch?v=vid12345678");
    CHECK_FALSE(dup.value("ok").toBool());
    CHECK(dup.value("kind").toString() == "warning");
    CHECK(dup.value("message").toString().contains("Mein Video"));
    CHECK(dl.count() == 2);
    CHECK(dl.data(dl.index(1), Downloader::StatusRole).toInt() == Downloader::Duplicate);

    // Erledigte leeren
    dl.clearFinished();
    CHECK(dl.count() == 0);
}

TEST_CASE("Downloader: Abbruch eines laufenden Downloads und Pfad-Traversal-Schutz") {
    QTemporaryDir dir;
    REQUIRE(dir.isValid());
    const QString binDir = dir.filePath("bin");
    const QString dlDir = dir.filePath("downloads");
    writeFakeFfprobe(binDir);

    writeScript(binDir + "/yt-dlp", R"SH(#!/bin/sh
echo "FILMSPIND_PROG: 10.0%|100|1000|NA|1MiB/s|01:00|Langer Clip"
sleep 30
)SH");
    ScopedPathReplace pathGuard(binDir);

    Library lib;
    REQUIRE(lib.open(dir.filePath("lib.db"), dir.filePath("thumbs")).has_value());

    Downloader dl(&lib);
    dl.setManagedBinDir(dir.filePath("managed"));
    const QVariantMap enq = dl.enqueue("https://youtu.be/cancel12345", "best", dlDir);
    REQUIRE(enq.value("ok").toBool());
    const int itemId = enq.value("id").toInt();
    REQUIRE(QTest::qWaitFor(
        [&] { return dl.data(dl.index(0), Downloader::TitleRole).toString() == "Langer Clip"; }, 5000));

    dl.cancelItem(itemId);
    REQUIRE(QTest::qWaitFor(
        [&] { return dl.data(dl.index(0), Downloader::StatusRole).toInt() == Downloader::Cancelled; }, 5000));
    CHECK_FALSE(dl.busy());
    CHECK(lib.totalCount() == 0);

    // Traversal-Schutz: Ausgabe außerhalb des Zielordners wird verworfen
    const QString outside = dir.filePath("outside.mp4");
    writeScript(outside, "nope", QFileDevice::ReadOwner | QFileDevice::WriteOwner);
    const QString evil = QString("#!/bin/sh\necho 'FILMSPIND_FILE:%1'\n").arg(outside);
    writeScript(binDir + "/yt-dlp", evil.toUtf8());

    QSignalSpy doneSpy(&dl, &Downloader::downloadFinished);
    const QVariantMap enq2 = dl.enqueue("https://youtu.be/trav1234567", "best", dlDir);
    REQUIRE(enq2.value("ok").toBool());
    REQUIRE(doneSpy.wait(5000));
    CHECK_FALSE(doneSpy.at(0).at(2).toBool());
    CHECK(lib.totalCount() == 0);
}

TEST_CASE("Downloader: Hybrides yt-dlp-Update (yt-dlp --update, SHA-256-Fallback und Zurücksetzen)") {
    QTemporaryDir dir;
    REQUIRE(dir.isValid());
    const QString binDir = dir.filePath("bin");
    const QString managedDir = dir.filePath("managed");

    SECTION("Beschreibbares yt-dlp führt --update direkt aus") {
        const QString marker = dir.filePath("updated.flag");
        const QString script = QString(R"SH(#!/bin/sh
if [ "$1" = "--update" ]; then
    touch "%1"
    echo "Updated yt-dlp to 2026.12.15"
    exit 0
fi
if [ -f "%1" ]; then
    echo "2026.12.15"
else
    echo "2026.12.01"
fi
)SH")
                                   .arg(marker);
        writeScript(binDir + "/yt-dlp", script.toUtf8());
        ScopedPathReplace pathGuard(binDir);

        Library lib;
        Downloader dl(&lib);
        dl.setManagedBinDir(managedDir);
        dl.refreshTools();
        REQUIRE(QTest::qWaitFor([&] { return dl.ytDlpVersion() == "2026.12.01"; }, 3000));
        CHECK(dl.ytDlpWritable());

        QSignalSpy updSpy(&dl, &Downloader::updateFinished);
        dl.updateYtDlp();
        REQUIRE(updSpy.wait(5000));
        CHECK(updSpy.at(0).at(0).toBool());
        CHECK(QFile::exists(marker));
        CHECK_FALSE(dl.ytDlpManaged());
        REQUIRE(QTest::qWaitFor([&] { return dl.ytDlpVersion() == "2026.12.15"; }, 3000));
    }

    SECTION("Paketmanager-Meldung wechselt auf SHA-256-geprüftes User-Binary und lässt sich zurücksetzen") {
        writeScript(binDir + "/yt-dlp", R"SH(#!/bin/sh
if [ "$1" = "--update" ]; then
    echo "ERROR: You installed yt-dlp with apt or using the package from your distribution. Please update using that."
    exit 2
fi
echo "2025.01.01"
)SH");
        ScopedPathReplace pathGuard(binDir);

        Library lib;
        Downloader dl(&lib);
        dl.setManagedBinDir(managedDir);

        // Erst falsche Prüfsumme -> wird verworfen
        dl.setUpdateFetcherForTest([](const QString& targetBinDir, Downloader::UpdateFetchCallback done) {
            const QString tmp = targetBinDir + "/bad.tmp";
            writeScript(tmp, "#!/bin/sh\necho 2026.12.12\n");
            done(FetchedYtDlpRelease{
                .tag = "2026.12.12",
                .tempFilePath = tmp,
                .expectedSha256 = QString(64, '0'),
            });
        });

        QSignalSpy failSpy(&dl, &Downloader::updateFinished);
        dl.updateYtDlp();
        REQUIRE(QTest::qWaitFor([&] { return failSpy.count() == 1; }, 5000));
        CHECK_FALSE(failSpy.at(0).at(0).toBool());
        CHECK(failSpy.at(0).at(1).toString().contains("SHA-256"));
        CHECK_FALSE(dl.ytDlpManaged());
        CHECK_FALSE(QFile::exists(managedDir + "/bad.tmp"));

        // Dann gültige Prüfsumme -> atomar installiert
        dl.setUpdateFetcherForTest([](const QString& targetBinDir, Downloader::UpdateFetchCallback done) {
            const QString tmp = targetBinDir + "/good.tmp";
            writeScript(tmp, "#!/bin/sh\necho 2026.12.12\n");
            done(FetchedYtDlpRelease{
                .tag = "2026.12.12",
                .tempFilePath = tmp,
                .expectedSha256 = sha256(tmp),
            });
        });

        QSignalSpy okSpy(&dl, &Downloader::updateFinished);
        dl.updateYtDlp();
        REQUIRE(QTest::qWaitFor([&] { return okSpy.count() == 1; }, 5000));
        CHECK(okSpy.at(0).at(0).toBool());
        CHECK(dl.ytDlpManaged());
        CHECK(dl.ytDlpVersion() == "2026.12.12");
        CHECK(QFile::exists(managedDir + "/yt-dlp"));

        // Zurücksetzen entfernt User-Binary und kehrt zur System-Version zurück
        dl.resetManagedYtDlp();
        CHECK_FALSE(dl.ytDlpManaged());
        CHECK_FALSE(QFile::exists(managedDir + "/yt-dlp"));
        REQUIRE(QTest::qWaitFor([&] { return dl.ytDlpVersion() == "2025.01.01"; }, 3000));

        // Nicht ausführbares (fehlschlagendes) Binary wird vor dem Ersetzen abgelehnt
        dl.setUpdateFetcherForTest([](const QString& targetBinDir, Downloader::UpdateFetchCallback done) {
            const QString tmp = targetBinDir + "/broken.tmp";
            writeScript(tmp, "#!/bin/sh\nexit 1\n");
            done(FetchedYtDlpRelease{
                .tag = "2026.12.12",
                .tempFilePath = tmp,
                .expectedSha256 = sha256(tmp),
            });
        });
        QSignalSpy brokenSpy(&dl, &Downloader::updateFinished);
        dl.updateYtDlp();
        REQUIRE(QTest::qWaitFor([&] { return brokenSpy.count() == 1; }, 5000));
        CHECK_FALSE(brokenSpy.at(0).at(0).toBool());
        CHECK_FALSE(dl.ytDlpManaged());
        CHECK_FALSE(QFile::exists(managedDir + "/broken.tmp"));
    }

    SECTION("Schreibgeschütztes System-yt-dlp nutzt direkt den verwalteten Fallback") {
        if (::geteuid() == 0) {
            SKIP("Als root sind schreibgeschützte Dateirechte nicht wirksam.");
        }
        const QString roBin = dir.filePath("ro-bin");
        writeScript(roBin + "/yt-dlp", "#!/bin/sh\necho 2025.06.01\n",
                    QFileDevice::ReadOwner | QFileDevice::ExeOwner);
        struct Restore {
            QString f;
            ~Restore() {
                QFile::setPermissions(f, QFileDevice::ReadOwner | QFileDevice::WriteOwner |
                                             QFileDevice::ExeOwner);
            }
        } restore{roBin + "/yt-dlp"};
        ScopedPathReplace pathGuard(roBin);

        Library lib;
        Downloader dl(&lib);
        dl.setManagedBinDir(managedDir);
        dl.refreshTools();
        REQUIRE(QTest::qWaitFor([&] { return dl.ytDlpVersion() == "2025.06.01"; }, 3000));
        CHECK_FALSE(dl.ytDlpWritable());

        bool fetcherCalled = false;
        dl.setUpdateFetcherForTest([&](const QString& targetBinDir, Downloader::UpdateFetchCallback done) {
            fetcherCalled = true;
            const QString tmp = targetBinDir + "/ro-good.tmp";
            writeScript(tmp, "#!/bin/sh\necho 2026.12.12\n");
            done(FetchedYtDlpRelease{
                .tag = "2026.12.12",
                .tempFilePath = tmp,
                .expectedSha256 = sha256(tmp),
            });
        });
        QSignalSpy okSpy(&dl, &Downloader::updateFinished);
        dl.updateYtDlp();
        REQUIRE(QTest::qWaitFor([&] { return okSpy.count() == 1; }, 5000));
        CHECK(fetcherCalled);
        CHECK(okSpy.at(0).at(0).toBool());
        CHECK(dl.ytDlpManaged());
    }
}

TEST_CASE(
    "Downloader: Doppeltes retryItem, Merging-Status, startNext-Duplikat und reset ohne System-Binary") {
    QTemporaryDir dir;
    REQUIRE(dir.isValid());
    const QString binDir = dir.filePath("bin");
    const QString dlDir = dir.filePath("downloads");
    writeFakeFfprobe(binDir);

    // Fake-yt-dlp: wartet bei gate-Datei, gibt [Merger] aus und schreibt Datei (mit führendem Leerzeichen?
    // nein, normaler relativer Name)
    const QString gate = dir.filePath("gate");
    const QString script = QString(R"SH(#!/bin/sh
if [ "$1" = "--version" ]; then
    echo "2026.12.12"
    exit 0
fi
out_dir="."
while [ $# -gt 0 ]; do
    if [ "$1" = "--paths" ]; then
        out_dir="$2"
        shift 2
        continue
    fi
    shift
done
while [ -f "%1" ]; do
    sleep 0.05
done
echo "[Merger] Merging formats into \"clip.mp4\""
printf 'clip-bytes' > "$out_dir/clip.mp4"
echo "FILMSPIND_FILE:clip.mp4"
)SH")
                               .arg(gate);
    writeScript(binDir + "/yt-dlp", script.toUtf8());
    ScopedPathReplace pathGuard(binDir);

    QFile gf(gate);
    REQUIRE(gf.open(QIODevice::WriteOnly));
    gf.write("hold");
    gf.close();

    Library lib;
    REQUIRE(lib.open(dir.filePath("lib.db"), dir.filePath("thumbs")).has_value());
    Downloader dl(&lib);
    dl.setManagedBinDir(dir.filePath("managed"));
    dl.setDownloadDir(dlDir);
    dl.refreshTools();
    REQUIRE(QTest::qWaitFor([&] { return dl.ytDlpVersion() == "2026.12.12"; }, 3000));

    // 1. Zwei Videos einreihen: erstes blockiert an gate, zweites wird abgebrochen
    const int id1 = dl.enqueue("https://youtu.be/aaa11111111").value("id").toInt();
    const int id2 = dl.enqueue("https://youtu.be/bbb22222222").value("id").toInt();
    REQUIRE(id1 > 0);
    REQUIRE(id2 > 0);
    dl.cancelItem(id2);
    // Zweites Video erneut einreihen (neuer Eintrag id3 ist aktiv in Warteschlange)
    const int id3 = dl.enqueue("https://youtu.be/bbb22222222").value("id").toInt();
    REQUIRE(id3 > id2);
    // retryItem auf id2 darf keinen zweiten aktiven Eintrag für bbb22222222 erzeugen
    dl.retryItem(id2);
    CHECK(dl.data(dl.index(1), Downloader::StatusRole).toInt() == Downloader::Cancelled);
    CHECK(dl.activeCount() == 2);

    // Zwischenzeitlich importiertes bbb22222222 wird von startNext als Duplicate übersprungen
    Media pre;
    pre.path = dir.filePath("pre.mp4");
    pre.title = "Schon da";
    pre.hash = "deadbeef00001111";
    pre.videoId = "bbb22222222";
    pre.duration = 10.0;
    REQUIRE(lib.importProbedMedia(pre, 0, false).outcome == Library::SingleImportResult::Outcome::Added);

    QFile::remove(gate);
    REQUIRE(QTest::qWaitFor([&] { return !dl.busy(); }, 5000));
    CHECK(dl.data(dl.index(0), Downloader::StatusRole).toInt() == Downloader::Done);
    CHECK(dl.data(dl.index(2), Downloader::StatusRole).toInt() == Downloader::Duplicate);
    CHECK(dl.data(dl.index(2), Downloader::TitleRole).toString() == "Schon da");

    // resetManagedYtDlp ohne System-yt-dlp meldet fehlende System-Version
    QFile::remove(binDir + "/yt-dlp");
    const QString emptyBin = dir.filePath("empty-bin");
    REQUIRE(QDir().mkpath(emptyBin));
    const QByteArray savedPath = qgetenv("PATH");
    qputenv("PATH", emptyBin.toLocal8Bit());
    struct RestoreSaved {
        QByteArray p;
        ~RestoreSaved() { qputenv("PATH", p); }
    } rs{savedPath};
    const QString managedPath = dir.filePath("managed/yt-dlp");
    writeScript(managedPath, "#!/bin/sh\necho 2026.12.12\n");
    dl.refreshTools();
    REQUIRE(QTest::qWaitFor([&] { return dl.ytDlpManaged(); }, 3000));
    QSignalSpy resetSpy(&dl, &Downloader::updateFinished);
    dl.resetManagedYtDlp();
    REQUIRE(resetSpy.count() == 1);
    CHECK(resetSpy.at(0).at(1).toString().contains(QStringLiteral("system"), Qt::CaseInsensitive));
    CHECK_FALSE(dl.ytDlpAvailable());
    CHECK(dl.ytDlpVersion().isEmpty());
}
