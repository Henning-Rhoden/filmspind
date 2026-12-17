#include "app_i18n.hpp"
#include "downloader.hpp"
#include "library.hpp"
#include "yt_dlp_util.hpp"

#include <QDir>
#include <QFile>
#include <QRegularExpression>
#include <QSet>
#include <QString>
#include <QStringList>
#include <catch2/catch_test_macros.hpp>

namespace {

QSet<QString> translationKeysFromSource(const QString& path) {
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        return {};
    }
    const QString text = QString::fromUtf8(file.readAll());
    static const QRegularExpression re(
        QStringLiteral(R"re(\{\s*QStringLiteral\(\s*"((?:[^"\\]|\\.)*)"\s*\)\s*,)re"));
    QSet<QString> keys;
    auto it = re.globalMatch(text);
    while (it.hasNext()) {
        keys.insert(it.next().captured(1));
    }
    return keys;
}

QSet<QString> usedSourceStrings(const QString& path) {
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        return {};
    }
    const QString text = QString::fromUtf8(file.readAll());
    static const QRegularExpression re(QStringLiteral(
        R"re(\b(?:AppI18n::tr|trLib|trDl|trDownloader|formatSqlError)\(\s*(?:QStringLiteral\(\s*)?"((?:[^"\\]|\\.)*)")re"));
    QSet<QString> used;
    auto it = re.globalMatch(text);
    while (it.hasNext()) {
        used.insert(it.next().captured(1));
    }
    return used;
}

struct ScopedLanguage {
    QString previous;
    explicit ScopedLanguage(const QString& lang) : previous(AppI18n::language()) {
        AppI18n::setLanguage(lang);
    }
    ~ScopedLanguage() { AppI18n::setLanguage(previous); }
};

struct Sample {
    const char* en;
    const char* de;
};

// Representative subset that must stay in sync with app_i18n.cpp
constexpr Sample kSamples[] = {
    {"No library open.", "Keine Bibliothek geöffnet."},
    {"Import failed.", "Import fehlgeschlagen."},
    {"Searching files …", "Suche Dateien …"},
    {"Playlist deleted.", "Playlist gelöscht."},
    {"Added to queue", "Zur Warteschlange hinzugefügt"},
    {"Cancelled", "Abgebrochen"},
    {"Best quality", "Beste Qualität"},
    {"Downloading …", "Lädt …"},
    {"Could not open database:\n\n", "Datenbank konnte nicht geöffnet werden:\n\n"},
    {"Only single YouTube videos are supported (no playlists).",
     "Nur einzelne YouTube-Videos werden unterstützt (keine Playlists)."},
    {"yt-dlp is not available.", "yt-dlp ist nicht verfügbar."},
    {"Waiting in queue", "Wartet in der Warteschlange"},
    {"1 duplicate", "1 Duplikat"},
    {"%1 duplicates", "%1 Duplikate"},
    {"Import finished", "Import fertig"},
    {"Import cancelled", "Import abgebrochen"},
    {"Unknown list type: ", "Unbekannter Listentyp: "},
    {"Tag must not be empty.", "Tag darf nicht leer sein."},
    {"Playlist name must not be empty.", "Playlist-Name darf nicht leer sein."},
    {"This playlist already exists: ", "Diese Playlist gibt es bereits: "},
    {"Playlist was not found.", "Playlist wurde nicht gefunden."},
    {"Could not create data directory: ", "Datenverzeichnis konnte nicht erstellt werden: "},
    {"Export failed: ", "Export fehlgeschlagen: "},
    {"No file path available.", "Kein Dateipfad vorhanden."},
    {"File not found: ", "Datei nicht gefunden: "},
    {"File not readable: ", "Datei nicht lesbar: "},
    {"Folder not found: ", "Ordner nicht gefunden: "},
    {"YouTube video [%1]", "YouTube-Video [%1]"},
    {"yt-dlp is already up to date.", "yt-dlp ist bereits aktuell."},
    {"Disallowed redirect while fetching yt-dlp.", "Unerlaubte Weiterleitung beim Laden von yt-dlp."},
};

} // namespace

TEST_CASE("AppI18n language switching", "[i18n]") {
    ScopedLanguage restore(AppI18n::language());

    AppI18n::setLanguage(QStringLiteral("en"));
    CHECK(AppI18n::language() == QStringLiteral("en"));
    CHECK_FALSE(AppI18n::isGerman());

    AppI18n::setLanguage(QStringLiteral("de"));
    CHECK(AppI18n::language() == QStringLiteral("de"));
    CHECK(AppI18n::isGerman());

    // Unknown / empty values fall back to German
    AppI18n::setLanguage(QStringLiteral("fr"));
    CHECK(AppI18n::language() == QStringLiteral("de"));
    AppI18n::setLanguage(QString());
    CHECK(AppI18n::language() == QStringLiteral("de"));

    // Case / whitespace normalization
    AppI18n::setLanguage(QStringLiteral(" EN "));
    CHECK(AppI18n::language() == QStringLiteral("en"));
}

TEST_CASE("AppI18n sample dictionary DE/EN", "[i18n]") {
    ScopedLanguage restore(AppI18n::language());

    for (const Sample& s : kSamples) {
        AppI18n::setLanguage(QStringLiteral("en"));
        CHECK(AppI18n::tr(s.en) == QString::fromUtf8(s.en));

        AppI18n::setLanguage(QStringLiteral("de"));
        CHECK(AppI18n::tr(s.en) == QString::fromUtf8(s.de));
    }
}

TEST_CASE("AppI18n unknown English source stays English", "[i18n]") {
    ScopedLanguage restore(AppI18n::language());
    const QString mystery = QStringLiteral("___filmspind_missing_key_xyz___");

    AppI18n::setLanguage(QStringLiteral("de"));
    CHECK(AppI18n::tr(mystery) == mystery);

    AppI18n::setLanguage(QStringLiteral("en"));
    CHECK(AppI18n::tr(mystery) == mystery);
}

TEST_CASE("Downloader status labels follow AppI18n", "[i18n][downloader]") {
    ScopedLanguage restore(AppI18n::language());

    AppI18n::setLanguage(QStringLiteral("en"));
    CHECK(Downloader::labelForStatus(Downloader::Queued) == QStringLiteral("Queued"));
    CHECK(Downloader::labelForStatus(Downloader::Failed) == QStringLiteral("Failed"));
    CHECK(Downloader::labelForQuality(QStringLiteral("best")) == QStringLiteral("Best quality"));
    CHECK(Downloader::labelForQuality(QStringLiteral("mp4")) == QStringLiteral("MP4-compatible"));

    AppI18n::setLanguage(QStringLiteral("de"));
    CHECK(Downloader::labelForStatus(Downloader::Queued) == QStringLiteral("Wartet"));
    CHECK(Downloader::labelForStatus(Downloader::Failed) == QStringLiteral("Fehler"));
    CHECK(Downloader::labelForQuality(QStringLiteral("best")) == QStringLiteral("Beste Qualität"));
    CHECK(Downloader::labelForQuality(QStringLiteral("mp4")) == QStringLiteral("MP4-kompatibel"));
}

TEST_CASE("YouTube URL errors follow AppI18n language", "[i18n][downloader]") {
    ScopedLanguage restore(AppI18n::language());

    AppI18n::setLanguage(QStringLiteral("en"));
    const auto enPl =
        Downloader::parseYouTubeUrl(QStringLiteral("https://www.youtube.com/playlist?list=PL1"));
    REQUIRE_FALSE(enPl.has_value());
    CHECK(enPl.error().contains(QStringLiteral("playlist"), Qt::CaseInsensitive));
    CHECK_FALSE(enPl.error().contains(QStringLiteral("Playlists"))); // German form

    AppI18n::setLanguage(QStringLiteral("de"));
    const auto dePl =
        Downloader::parseYouTubeUrl(QStringLiteral("https://www.youtube.com/playlist?list=PL1"));
    REQUIRE_FALSE(dePl.has_value());
    CHECK(dePl.error().contains(QStringLiteral("Playlists")));
    CHECK(dePl.error().contains(QStringLiteral("einzelne"), Qt::CaseInsensitive));
}

TEST_CASE("Library setUiLanguage updates AppI18n", "[i18n][library]") {
    ScopedLanguage restore(AppI18n::language());
    Library lib;

    lib.setUiLanguage(QStringLiteral("en"));
    CHECK(AppI18n::language() == QStringLiteral("en"));
    CHECK(AppI18n::tr("Playlist deleted.") == QStringLiteral("Playlist deleted."));

    lib.setUiLanguage(QStringLiteral("de"));
    CHECK(AppI18n::language() == QStringLiteral("de"));
    CHECK(AppI18n::tr("Playlist deleted.") == QStringLiteral("Playlist gelöscht."));
}

TEST_CASE("Format placeholders survive translation", "[i18n]") {
    ScopedLanguage restore(AppI18n::language());

    AppI18n::setLanguage(QStringLiteral("en"));
    CHECK(AppI18n::tr("%1 duplicates").arg(3) == QStringLiteral("3 duplicates"));
    CHECK(AppI18n::tr("yt-dlp %1 verified and installed.")
              .arg(QStringLiteral("2026.12.12"))
              .contains(QStringLiteral("2026.12.12")));

    AppI18n::setLanguage(QStringLiteral("de"));
    CHECK(AppI18n::tr("%1 duplicates").arg(3) == QStringLiteral("3 Duplikate"));
    CHECK(AppI18n::tr("yt-dlp %1 verified and installed.")
              .arg(QStringLiteral("2026.12.12"))
              .contains(QStringLiteral("2026.12.12")));
    CHECK(AppI18n::tr("yt-dlp %1 verified and installed.")
              .arg(QStringLiteral("2026.12.12"))
              .contains(QStringLiteral("geprüft")));
}

TEST_CASE("YtDlpUtil helpers: ANSI stripping and localized percent formatting", "[i18n][yt_dlp_util]") {
    ScopedLanguage restore(AppI18n::language());

    CHECK(YtDlpUtil::stripAnsiAndControl(QStringLiteral("\x1b[31mHallo\x1b[0m\n  Welt")) ==
          QStringLiteral("Hallo Welt"));
    CHECK(YtDlpUtil::stripAnsiAndControl(QStringLiteral("  plain  ")) == QStringLiteral("plain"));
    CHECK(YtDlpUtil::stripAnsiAndControl(QStringLiteral("Hallo\x07\x7fWelt")) == QStringLiteral("HalloWelt"));

    AppI18n::setLanguage(QStringLiteral("de"));
    CHECK(YtDlpUtil::formatPercent(0.5) == QStringLiteral("50 %"));
    CHECK(YtDlpUtil::formatPercent(-1.0) == QStringLiteral("0 %"));
    CHECK(YtDlpUtil::formatPercent(2.0) == QStringLiteral("100 %"));

    AppI18n::setLanguage(QStringLiteral("en"));
    CHECK(YtDlpUtil::formatPercent(0.5) == QStringLiteral("50%"));
}

TEST_CASE("AppI18n deckt alle C++-Texte ab", "[i18n]") {
    const QString sourceDir = QStringLiteral(FILMSPIND_SOURCE_DIR);
    const QString i18nPath = sourceDir + QStringLiteral("/src/app_i18n.cpp");
    const QSet<QString> keys = translationKeysFromSource(i18nPath);
    REQUIRE_FALSE(keys.isEmpty());

    const QString srcDir = sourceDir + QStringLiteral("/src");
    const QStringList files = QDir(srcDir).entryList({QStringLiteral("*.cpp")}, QDir::Files);
    REQUIRE_FALSE(files.isEmpty());

    QStringList missing;
    for (const QString& name : files) {
        const QSet<QString> used = usedSourceStrings(srcDir + QStringLiteral("/") + name);
        for (const QString& key : used) {
            if (!keys.contains(key)) {
                missing << (name + QStringLiteral(": ") + key);
            }
        }
    }
    if (!missing.isEmpty()) {
        INFO("Fehlende Übersetzungen:\\n" << missing.join('\n').toStdString());
    }
    CHECK(missing.isEmpty());
}
