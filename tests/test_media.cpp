#include "media.hpp"

#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTemporaryDir>
#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>
#include <chrono>
#include <limits>
#include <stop_token>
#include <thread>

namespace {

struct ScopedFakeFfprobe {
    QTemporaryDir binDir;
    bool hadOldPath;
    QByteArray oldPath;

    explicit ScopedFakeFfprobe(const QByteArray& scriptBody)
        : hadOldPath(qEnvironmentVariableIsSet("PATH")), oldPath(qgetenv("PATH")) {
        REQUIRE(binDir.isValid());
        const QString scriptPath = binDir.filePath("ffprobe");
        QFile f(scriptPath);
        REQUIRE(f.open(QIODevice::WriteOnly));
        f.write("#!/bin/sh\n");
        f.write(scriptBody);
        f.close();
        REQUIRE(f.setPermissions(QFileDevice::ReadOwner | QFileDevice::WriteOwner | QFileDevice::ExeOwner));
        const QByteArray dirBytes = binDir.path().toLocal8Bit();
        qputenv("PATH", oldPath.isEmpty() ? dirBytes : (dirBytes + ':' + oldPath));
    }

    ~ScopedFakeFfprobe() {
        if (hadOldPath) {
            qputenv("PATH", oldPath);
        } else {
            qunsetenv("PATH");
        }
    }
};

QString writeFile(const QString& path, const QByteArray& data) {
    QDir().mkpath(QFileInfo(path).absolutePath());
    QFile f(path);
    REQUIRE(f.open(QIODevice::WriteOnly));
    REQUIRE(f.write(data) == data.size());
    f.close();
    return path;
}

} // namespace

TEST_CASE("ftsQuery maskiert Anführungszeichen, Whitespace und Nullbytes") {
    REQUIRE(ftsQuery("qt  cpp") == "\"qt\"* \"cpp\"*");
    REQUIRE(ftsQuery("\t\n ") == "");
    REQUIRE(ftsQuery("a\"b") == "\"a\"\"b\"*");
    REQUIRE(ftsQuery(QString::fromLatin1("hi\0there", 8)) == "\"hithere\"*");
    REQUIRE(ftsQuery("  ").isEmpty());
}

TEST_CASE("normalizeKey behandelt Umlaute und Unicode-Normalisierung gleich") {
    REQUIRE(normalizeKey("  Über  ") == normalizeKey("über"));
    REQUIRE(normalizeKey("LINUX") == "linux");
    // NFD 'u' + combining diaeresis vs NFC 'ü'
    const QString nfd = QStringLiteral("u\u0308ber");
    const QString nfc = QStringLiteral("über");
    REQUIRE(normalizeKey(nfd) == normalizeKey(nfc));
}

TEST_CASE("sha256 berechnet bekannten Hash, fehlt sauber und beachtet stop_token") {
    REQUIRE(sha256("/nicht/vorhanden").isEmpty());

    QTemporaryDir dir;
    REQUIRE(dir.isValid());
    const QString abc = writeFile(dir.filePath("abc.bin"), "abc");
    REQUIRE(sha256(abc) == "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");

    const QString empty = writeFile(dir.filePath("empty.bin"), "");
    REQUIRE(sha256(empty) == "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855");

    std::stop_source src;
    src.request_stop();
    REQUIRE(sha256(abc, src.get_token()).isEmpty());
}

TEST_CASE("probe überspringt attached_pic, dreht Rotation, liest Tags und sidecar") {
    QTemporaryDir dir;
    REQUIRE(dir.isValid());
    const QString video = writeFile(dir.filePath("mein.video.mp4"), "video-bytes");
    writeFile(
        dir.filePath("mein.video.info.json"),
        R"({"title": "Sidecar Titel", "channel": "", "uploader": "UploaderName", "description": "  "})");

    ScopedFakeFfprobe fake(R"SH(
cat << 'JSON'
{
  "format": {
    "duration": "123.45",
    "tags": {
      "TITLE": "Container Titel",
      "ARTIST": "Container Kanal",
      "DESCRIPTION": "Container Beschreibung"
    }
  },
  "streams": [
    {
      "codec_type": "video",
      "width": 320,
      "height": 180,
      "avg_frame_rate": "0/0",
      "disposition": { "attached_pic": 1 }
    },
    {
      "codec_type": "video",
      "width": 1920,
      "height": 1080,
      "avg_frame_rate": "0/0",
      "r_frame_rate": "60000/1001",
      "tags": { "rotate": "90" },
      "disposition": { "attached_pic": 0 }
    }
  ]
}
JSON
)SH");

    auto res = probe(video);
    REQUIRE(res.has_value());
    REQUIRE(res->title == "Sidecar Titel");
    REQUIRE(res->channel == "UploaderName");               // leerer "channel" fällt auf "uploader" zurück
    REQUIRE(res->description == "Container Beschreibung"); // Whitespace-only fällt auf Container zurück
    REQUIRE(res->width == 1080);                           // wegen 90°-Rotation getauscht
    REQUIRE(res->height == 1920);
    REQUIRE(res->fps == Catch::Approx(59.94).margin(0.01));
    REQUIRE(res->duration == Catch::Approx(123.45));
    REQUIRE(res->size == 11);
    REQUIRE_FALSE(res->hash.isEmpty());
}

TEST_CASE("probe nutzt Dateinamen als Titel-Fallback und ignoriert kaputte info.json") {
    QTemporaryDir dir;
    REQUIRE(dir.isValid());
    const QString video = writeFile(dir.filePath("fallback.name.mkv"), "abc");
    writeFile(dir.filePath("fallback.name.info.json"), "{ kaputt");

    ScopedFakeFfprobe fake(R"SH(echo '{"format":{"duration":"10"},"streams":[]}')SH");
    auto res = probe(video);
    REQUIRE(res.has_value());
    REQUIRE(res->title == "fallback.name");
}

TEST_CASE("probe meldet Fehler, Timeout und reagiert auf stop_token") {
    QTemporaryDir dir;
    REQUIRE(dir.isValid());
    const QString video = writeFile(dir.filePath("v.mp4"), "abc");

    SECTION("Exit-Code != 0 mit stderr") {
        ScopedFakeFfprobe fake("echo 'corrupt stream' >&2; exit 1\n");
        auto res = probe(video);
        REQUIRE_FALSE(res.has_value());
        REQUIRE(res.error().kind == ProbeErrorKind::Failed);
        REQUIRE(res.error().message.contains("corrupt stream"));
    }

    SECTION("Ungültiges JSON") {
        ScopedFakeFfprobe fake("echo 'not json'\n");
        auto res = probe(video);
        REQUIRE_FALSE(res.has_value());
        REQUIRE(res.error().kind == ProbeErrorKind::InvalidOutput);
    }

    SECTION("Timeout") {
        ScopedFakeFfprobe fake("sleep 5\n");
        auto res = probe(video, {}, 150);
        REQUIRE_FALSE(res.has_value());
        REQUIRE(res.error().kind == ProbeErrorKind::Timeout);
    }

    SECTION("Abbruch per stop_token während ffprobe läuft") {
        ScopedFakeFfprobe fake("sleep 5\n");
        std::stop_source src;
        std::jthread stopper([&] {
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
            src.request_stop();
        });
        const auto start = std::chrono::steady_clock::now();
        auto res = probe(video, src.get_token(), 5000);
        const auto elapsed =
            std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - start);
        REQUIRE_FALSE(res.has_value());
        REQUIRE(res.error().kind == ProbeErrorKind::Cancelled);
        REQUIRE(elapsed.count() < 1500);
    }
}

TEST_CASE("serialize unterstützt JSON, M3U/M3U8, CSV und lehnt unbekannte Formate ab") {
    const QList<QVariantMap> rows{{
        {"title", "=1+1\nZeile"},
        {"channel", "+evil"},
        {"duration", 95.6},
        {"width", 1920},
        {"height", 1080},
        {"fps", 30.0},
        {"size", 4096},
        {"rating", 4},
        {"watched", 1},
        {"imported", "2026-12-01 10:00:00"},
        {"tags", "cpp, qt"},
        {"description", "-desc, \"quoted\""},
        {"path", "/tmp/a\nb.mp4"},
    }};

    SECTION("M3U") {
        auto bytes = serialize(rows, "m3u");
        REQUIRE(bytes.has_value());
        const QString text = QString::fromUtf8(*bytes);
        REQUIRE(text.startsWith("#EXTM3U\n#EXTENC:UTF-8\n"));
        REQUIRE(text.contains("#EXTINF:96,=1+1 Zeile\n/tmp/ab.mp4\n"));
        REQUIRE(serialize(rows, "M3U8").has_value());
    }

    SECTION("JSON") {
        auto bytes = serialize(rows, "json");
        REQUIRE(bytes.has_value());
        const QJsonArray arr = QJsonDocument::fromJson(*bytes).array();
        REQUIRE(arr.size() == 1);
        const QJsonObject obj = arr[0].toObject();
        REQUIRE(obj["watched"].isBool());
        REQUIRE(obj["watched"].toBool() == true);
        REQUIRE(obj["tags"].isArray());
        REQUIRE(obj["tags"].toArray().size() == 2);
        REQUIRE(obj["size"].toInt() == 4096);
    }

    SECTION("CSV") {
        auto bytes = serialize(rows, "csv");
        REQUIRE(bytes.has_value());
        const QString text = QString::fromUtf8(*bytes);
        REQUIRE(text.contains("\r\n"));
        REQUIRE(text.contains("\"'=1+1\nZeile\""));
        REQUIRE(text.contains("\"'+evil\""));
        REQUIRE(text.contains("\"'-desc, \"\"quoted\"\"\""));

        const QList<QVariantMap> extra{{{"title", "@cmd"},
                                        {"channel", "\ttab"},
                                        {"description", "\rcr"},
                                        {"path", "  =1+1"},
                                        {"tags", QString::fromUtf8("\xE2\x80\x8B=1+1")}}};
        const QString extraCsv = QString::fromUtf8(*serialize(extra, "csv"));
        REQUIRE(extraCsv.contains("\"'@cmd\""));
        REQUIRE(extraCsv.contains("\"'\ttab\""));
        REQUIRE(extraCsv.contains("\"'\rcr\""));
        REQUIRE(extraCsv.contains("\"'  =1+1\""));
        REQUIRE(extraCsv.contains(QString::fromUtf8("\"'\xE2\x80\x8B=1+1\"")));
    }

    SECTION("Unbekanntes Format") {
        REQUIRE_FALSE(serialize(rows, "xml").has_value());
        REQUIRE_FALSE(serialize(rows, "").has_value());
    }

    SECTION("CSV escaped führendes Newline und M3U behandelt NaN/Inf") {
        const QList<QVariantMap> edge{{
            {"title", "\ninjected"},
            {"duration", std::numeric_limits<double>::quiet_NaN()},
            {"path", "/tmp/nan.mp4"},
        }};
        const QString csv = QString::fromUtf8(*serialize(edge, "csv"));
        REQUIRE(csv.contains("\"'\ninjected\""));

        const QString m3uNan = QString::fromUtf8(*serialize(edge, "m3u"));
        REQUIRE(m3uNan.contains("#EXTINF:0,"));

        QList<QVariantMap> infRow = edge;
        infRow[0]["duration"] = std::numeric_limits<double>::infinity();
        REQUIRE(QString::fromUtf8(*serialize(infRow, "m3u")).contains("#EXTINF:0,"));

        QList<QVariantMap> hugeRow = edge;
        hugeRow[0]["duration"] = 1e100;
        REQUIRE(QString::fromUtf8(*serialize(hugeRow, "m3u")).contains("#EXTINF:1000000000000,"));

        QList<QVariantMap> negRow = edge;
        negRow[0]["duration"] = -42.0;
        REQUIRE(QString::fromUtf8(*serialize(negRow, "m3u")).contains("#EXTINF:0,"));
    }
}

TEST_CASE("probe lehnt nicht-endliche Werte und riesige info.json sauber ab") {
    QTemporaryDir dir;
    REQUIRE(dir.isValid());
    REQUIRE(sha256(dir.path()).isEmpty());

    const QString video = writeFile(dir.filePath("v.mp4"), "abc");

    // NaN/Inf in duration & frame rate + negative Maße + INT_MIN Rotation (kein UB)
    ScopedFakeFfprobe fake(R"SH(
echo '{"format":{"duration":"inf"},"streams":[{"codec_type":"video","width":-640,"height":-360,"avg_frame_rate":"1e309/1","tags":{"rotate":"-2147483648"}}]}'
)SH");
    SECTION("Nicht-endliche Werte und negative Abmessungen") {
        auto res = probe(video);
        REQUIRE(res.has_value());
        REQUIRE(res->duration == 0.0);
        REQUIRE(res->fps == 0.0);
        REQUIRE(res->width == 0);
        REQUIRE(res->height == 0);
    }

    SECTION("Verzeichnis als .info.json wird ignoriert") {
        REQUIRE(QDir(dir.path()).mkdir("v.info.json"));
        auto res = probe(video);
        REQUIRE(res.has_value());
        REQUIRE(res->title == "v");
    }

    SECTION("Übergroße .info.json (> 16 MiB) wird ignoriert") {
        QFile big(dir.filePath("v.info.json"));
        REQUIRE(big.open(QIODevice::WriteOnly));
        REQUIRE(big.resize((16LL * 1024 * 1024) + 16));
        big.close();
        auto res = probe(video);
        REQUIRE(res.has_value());
        REQUIRE(res->title == "v");
    }

    SECTION(".info.json übernimmt YouTube video_id und prüft https:// source_url") {
        QFile side(dir.filePath("v.info.json"));
        REQUIRE(side.open(QIODevice::WriteOnly | QIODevice::Truncate));
        side.write(
            R"({"id":"dQw4w9WgXcQ","extractor_key":"Youtube","title":"YT","webpage_url":"https://www.youtube.com/watch?v=dQw4w9WgXcQ"})");
        side.close();
        auto res = probe(video);
        REQUIRE(res.has_value());
        CHECK(res->videoId == "dQw4w9WgXcQ");
        CHECK(res->sourceUrl == "https://www.youtube.com/watch?v=dQw4w9WgXcQ");

        // Fremder Extractor setzt keine YouTube-video_id; file:// URL wird verworfen
        REQUIRE(side.open(QIODevice::WriteOnly | QIODevice::Truncate));
        side.write(R"({"id":"dQw4w9WgXcQ","extractor_key":"Vimeo","webpage_url":"file:///etc/passwd"})");
        side.close();
        auto res2 = probe(video);
        REQUIRE(res2.has_value());
        CHECK(res2->videoId.isEmpty());
        CHECK(res2->sourceUrl.isEmpty());

        // Angehängter Zeilenumbruch in video_id wird durch \A...\z abgewiesen
        REQUIRE(side.open(QIODevice::WriteOnly | QIODevice::Truncate));
        side.write(R"({"id":"dQw4w9WgXcQ\n","extractor_key":"Youtube","title":"YT"})");
        side.close();
        auto res3 = probe(video);
        REQUIRE(res3.has_value());
        CHECK(res3->videoId.isEmpty());
    }
}
