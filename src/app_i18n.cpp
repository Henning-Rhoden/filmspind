#include "app_i18n.hpp"

#include <QCoreApplication>
#include <QHash>
#include <QLibraryInfo>
#include <QLocale>
#include <QMutex>
#include <QMutexLocker>
#include <QTranslator>
#include <memory>
#include <vector>

namespace {

QString g_language{QStringLiteral("de")};
QMutex g_mutex;
QMutex g_qtTranslatorMutex;
QString g_qtTranslatorLanguage;
std::vector<std::unique_ptr<QTranslator>> g_qtTranslators;

const QHash<QString, QString>& deMap() {
    static const QHash<QString, QString> map = {
        // Library
        {QStringLiteral("1 video"), QStringLiteral("1 Video")},
        {QStringLiteral("%1 videos"), QStringLiteral("%1 Videos")},
        {QStringLiteral("No new video files found."), QStringLiteral("Keine neuen Videodateien gefunden.")},
        {QStringLiteral("0 / %1 files …"), QStringLiteral("0 / %1 Dateien …")},
        {QStringLiteral("%1 / %2 · %3"), QStringLiteral("%1 / %2 · %3")},
        {QStringLiteral("No library open."), QStringLiteral("Keine Bibliothek geöffnet.")},
        {QStringLiteral("No videos in the library."), QStringLiteral("Keine Videos in der Bibliothek.")},
        {QStringLiteral("All %1 files are available."), QStringLiteral("Alle %1 Dateien sind vorhanden.")},
        {QStringLiteral("%1 of %2 files are missing."), QStringLiteral("%1 von %2 Dateien fehlen.")},
        {QStringLiteral("Video restored."), QStringLiteral("Video wiederhergestellt.")},
        {QStringLiteral("%1 videos restored."), QStringLiteral("%1 Videos wiederhergestellt.")},
        {QStringLiteral("Import failed."), QStringLiteral("Import fehlgeschlagen.")},
        {QStringLiteral("Downloaded and imported (playlist unavailable)"),
         QStringLiteral("Heruntergeladen und importiert (Playlist nicht verfügbar)")},
        {QStringLiteral("Downloaded and imported"), QStringLiteral("Heruntergeladen und importiert")},
        {QStringLiteral("Existing video updated"), QStringLiteral("Vorhandenes Video aktualisiert")},
        {QStringLiteral("File already in the library"), QStringLiteral("Datei bereits in der Bibliothek")},
        {QStringLiteral("Searching files …"), QStringLiteral("Suche Dateien …")},
        {QStringLiteral("Cancelling import …"), QStringLiteral("Import wird abgebrochen …")},
        {QStringLiteral("%1 new"), QStringLiteral("%1 neu")},
        {QStringLiteral("%1 moved"), QStringLiteral("%1 verschoben")},
        {QStringLiteral("1 duplicate"), QStringLiteral("1 Duplikat")},
        {QStringLiteral("%1 duplicates"), QStringLiteral("%1 Duplikate")},
        {QStringLiteral("%1 errors"), QStringLiteral("%1 Fehler")},
        {QStringLiteral("Import cancelled"), QStringLiteral("Import abgebrochen")},
        {QStringLiteral("Import finished"), QStringLiteral("Import fertig")},
        {QStringLiteral("%1 (%2 checked): %3"), QStringLiteral("%1 (%2 geprüft): %3")},
        {QStringLiteral("Playlist created: "), QStringLiteral("Playlist erstellt: ")},
        {QStringLiteral("Playlist renamed: "), QStringLiteral("Playlist umbenannt: ")},
        {QStringLiteral("Playlist deleted."), QStringLiteral("Playlist gelöscht.")},
        {QStringLiteral("Added to playlist."), QStringLiteral("Zur Playlist hinzugefügt.")},
        {QStringLiteral("Video is already in this playlist."),
         QStringLiteral("Video ist bereits in dieser Playlist.")},
        {QStringLiteral("Removed from playlist."), QStringLiteral("Aus Playlist entfernt.")},
        {QStringLiteral("Removed from library (file kept on disk)."),
         QStringLiteral("Video aus der Bibliothek entfernt (Datei bleibt erhalten).")},
        {QStringLiteral("Marked %1 videos as watched."), QStringLiteral("%1 Videos als gesehen markiert.")},
        {QStringLiteral("Marked %1 videos as unwatched."),
         QStringLiteral("%1 Videos als ungesehen markiert.")},
        {QStringLiteral("Cleared rating for %1 videos."),
         QStringLiteral("Bewertung für %1 Videos entfernt.")},
        {QStringLiteral("Rated %1 videos with %2 stars."),
         QStringLiteral("%1 Videos mit %2 Sternen bewertet.")},
        {QStringLiteral("Added tag to %1 videos."), QStringLiteral("Tag zu %1 Videos hinzugefügt.")},
        {QStringLiteral("Added %1 videos to playlist."),
         QStringLiteral("%1 Videos zur Playlist hinzugefügt.")},
        {QStringLiteral("Removed %1 videos from playlist."),
         QStringLiteral("%1 Videos aus der Playlist entfernt.")},
        {QStringLiteral("Removed %1 videos from library (files kept on disk)."),
         QStringLiteral("%1 Videos aus der Bibliothek entfernt (Dateien bleiben erhalten).")},
        {QStringLiteral("Copied to clipboard."), QStringLiteral("In die Zwischenablage kopiert.")},
        {QStringLiteral("Thumbnail cache cleared."), QStringLiteral("Thumbnail-Cache geleert.")},
        {QStringLiteral("Exported: %1 %2 → %3"), QStringLiteral("Exportiert: %1 %2 → %3")},
        {QStringLiteral("1 file could not be read:"),
         QStringLiteral("1 Datei konnte nicht eingelesen werden:")},
        {QStringLiteral("%1 files could not be read:"),
         QStringLiteral("%1 Dateien konnten nicht eingelesen werden:")},
        {QStringLiteral("… and %1 more."), QStringLiteral("… und %1 weitere.")},
        {QStringLiteral("%1 database errors while saving."),
         QStringLiteral("%1 Datenbankfehler beim Speichern.")},
        {QStringLiteral("Selected folder does not exist: "),
         QStringLiteral("Ausgewählter Ordner existiert nicht: ")},
        {QStringLiteral("entry"), QStringLiteral("Eintrag")},
        {QStringLiteral("entries"), QStringLiteral("Einträge")},
        {QStringLiteral("Could not open: "), QStringLiteral("Konnte nicht geöffnet werden: ")},
        {QStringLiteral("File not readable: "), QStringLiteral("Datei nicht lesbar: ")},
        {QStringLiteral("Invalid or unsafe source URL."),
         QStringLiteral("Ungültige oder unsichere Quell-URL.")},
        {QStringLiteral("Could not open link in browser."),
         QStringLiteral("Link konnte nicht im Browser geöffnet werden.")},
        {QStringLiteral("Could not open folder: "), QStringLiteral("Ordner konnte nicht geöffnet werden: ")},

        // Downloader / yt-dlp util
        {QStringLiteral(
             "Please enter a valid YouTube video URL (https://youtube.com/watch?v=… or https://youtu.be/…)."),
         QStringLiteral("Bitte eine gültige YouTube-Video-URL (https://youtube.com/watch?v=… oder "
                        "https://youtu.be/…) eingeben.")},
        {QStringLiteral("Only secure YouTube URLs with https:// are supported."),
         QStringLiteral("Nur sichere YouTube-URLs mit https:// werden unterstützt.")},
        {QStringLiteral("Only single YouTube videos are supported (no playlists)."),
         QStringLiteral("Nur einzelne YouTube-Videos werden unterstützt (keine Playlists).")},
        {QStringLiteral("Only YouTube links (youtube.com / youtu.be) are supported."),
         QStringLiteral("Es werden nur YouTube-Links (youtube.com / youtu.be) unterstützt.")},
        {QStringLiteral("No valid YouTube video ID found in the URL."),
         QStringLiteral("Keine gültige YouTube-Video-ID in der URL gefunden.")},
        {QStringLiteral("Full HD (1080p)"), QStringLiteral("Full HD (1080p)")},
        {QStringLiteral("HD (720p)"), QStringLiteral("HD (720p)")},
        {QStringLiteral("SD (480p)"), QStringLiteral("SD (480p)")},
        {QStringLiteral("MP4-compatible"), QStringLiteral("MP4-kompatibel")},
        {QStringLiteral("Best quality"), QStringLiteral("Beste Qualität")},
        {QStringLiteral("Queued"), QStringLiteral("Wartet")},
        {QStringLiteral("Downloading"), QStringLiteral("Lädt")},
        {QStringLiteral("Processing"), QStringLiteral("Verarbeitet")},
        {QStringLiteral("Importing"), QStringLiteral("Importiert")},
        {QStringLiteral("Done"), QStringLiteral("Fertig")},
        {QStringLiteral("Already present"), QStringLiteral("Vorhanden")},
        {QStringLiteral("Cancelled"), QStringLiteral("Abgebrochen")},
        {QStringLiteral("Failed"), QStringLiteral("Fehler")},
        {QStringLiteral("Downloading "), QStringLiteral("Lädt ")},
        {QStringLiteral("Downloading …"), QStringLiteral("Lädt …")},
        {QStringLiteral("1 download waiting"), QStringLiteral("1 Download wartet")},
        {QStringLiteral("%1 downloads waiting"), QStringLiteral("%1 Downloads warten")},
        {QStringLiteral("Timed out while updating yt-dlp."),
         QStringLiteral("Zeitüberschreitung beim Aktualisieren von yt-dlp.")},
        {QStringLiteral("Timed out while fetching the yt-dlp update."),
         QStringLiteral("Zeitüberschreitung beim Laden des yt-dlp-Updates.")},
        {QStringLiteral("Invalid expected SHA-256 checksum."),
         QStringLiteral("Ungültige erwartete SHA-256-Prüfsumme.")},
        {QStringLiteral("Temporary update file is missing."),
         QStringLiteral("Temporäre Update-Datei fehlt.")},
        {QStringLiteral("Update cancelled."), QStringLiteral("Aktualisierung abgebrochen.")},
        {QStringLiteral("SHA-256 checksum mismatch – update discarded."),
         QStringLiteral("SHA-256-Prüfsumme stimmt nicht überein – Update verworfen.")},
        {QStringLiteral("Could not set execute permissions."),
         QStringLiteral("Ausführungsrechte konnten nicht gesetzt werden.")},
        {QStringLiteral("New yt-dlp is not executable (Python 3.11+ required)."),
         QStringLiteral("Neues yt-dlp ist nicht ausführbar (Python 3.11+ erforderlich).")},
        {QStringLiteral("Could not create destination folder: "),
         QStringLiteral("Zielordner konnte nicht erstellt werden: ")},
        {QStringLiteral("Could not move yt-dlp to the destination."),
         QStringLiteral("yt-dlp konnte nicht an den Zielort verschoben werden.")},
        {QStringLiteral("Could not replace existing yt-dlp."),
         QStringLiteral("Vorhandenes yt-dlp konnte nicht ersetzt werden.")},
        {QStringLiteral("yt-dlp is not available."), QStringLiteral("yt-dlp ist nicht verfügbar.")},
        {QStringLiteral("Merging video & audio …"), QStringLiteral("Fügt Video & Audio zusammen …")},
        {QStringLiteral("Library is no longer open."), QStringLiteral("Bibliothek ist nicht mehr geöffnet.")},
        {QStringLiteral("Reset to system/package yt-dlp version."),
         QStringLiteral("Auf System-/Paket-Version von yt-dlp zurückgesetzt.")},
        {QStringLiteral("Could not create yt-dlp folder: "),
         QStringLiteral("Ordner für yt-dlp konnte nicht erstellt werden: ")},
        {QStringLiteral("Checking latest yt-dlp version …"),
         QStringLiteral("Prüfe neueste yt-dlp-Version …")},
        {QStringLiteral("HTTPS/TLS is not available (Qt TLS plugin or OpenSSL missing)."),
         QStringLiteral("HTTPS/TLS ist nicht verfügbar (Qt-TLS-Plugin oder OpenSSL fehlt).")},
        {QStringLiteral("Invalid update URL."), QStringLiteral("Ungültige Update-URL.")},
        {QStringLiteral("Release check failed: "), QStringLiteral("Release-Prüfung fehlgeschlagen: ")},
        {QStringLiteral("Fetching checksum for yt-dlp %1 …"),
         QStringLiteral("Lade Prüfsumme für yt-dlp %1 …")},
        {QStringLiteral("Disallowed redirect while fetching checksum."),
         QStringLiteral("Unerlaubte Weiterleitung beim Laden der Prüfsumme.")},
        {QStringLiteral("Too many redirects while fetching checksum."),
         QStringLiteral("Zu viele Weiterleitungen beim Laden der Prüfsumme.")},
        {QStringLiteral("Could not fetch checksum: "),
         QStringLiteral("Prüfsumme konnte nicht geladen werden: ")},
        {QStringLiteral("Checksum file is unexpectedly large."),
         QStringLiteral("Prüfsummendatei ist unerwartet groß.")},
        {QStringLiteral("No valid SHA-256 entry for yt-dlp found."),
         QStringLiteral("Kein gültiger SHA-256-Eintrag für yt-dlp gefunden.")},
        {QStringLiteral("Could not create yt-dlp destination folder."),
         QStringLiteral("Zielordner für yt-dlp konnte nicht erstellt werden.")},
        {QStringLiteral("Could not create temporary update file."),
         QStringLiteral("Temporäre Update-Datei konnte nicht angelegt werden.")},
        {QStringLiteral("Could not open temporary update file."),
         QStringLiteral("Temporäre Update-Datei konnte nicht geöffnet werden.")},
        {QStringLiteral("Downloaded yt-dlp file is too large."),
         QStringLiteral("Heruntergeladene yt-dlp-Datei ist zu groß.")},
        {QStringLiteral("Downloaded yt-dlp file is incomplete."),
         QStringLiteral("Heruntergeladene yt-dlp-Datei ist unvollständig.")},
        {QStringLiteral("Verifying SHA-256 checksum …"), QStringLiteral("Prüfe SHA-256-Prüfsumme …")},
        {QStringLiteral("yt-dlp %1 verified and installed."),
         QStringLiteral("yt-dlp %1 geprüft und installiert.")},
        {QStringLiteral("No valid target folder set."),
         QStringLiteral("Kein gültiger Zielordner festgelegt.")},
        {QStringLiteral("YouTube video [%1]"), QStringLiteral("YouTube-Video [%1]")},
        {QStringLiteral("Added to queue"), QStringLiteral("Zur Warteschlange hinzugefügt")},
        {QStringLiteral("Download failed (exit code %1)."),
         QStringLiteral("Download fehlgeschlagen (Exit-Code %1).")},
        {QStringLiteral("yt-dlp update failed (code %1)."),
         QStringLiteral("yt-dlp-Update fehlgeschlagen (Code %1).")},
        {QStringLiteral("Download failed: "), QStringLiteral("Download fehlgeschlagen: ")},
        {QStringLiteral("Cancelling …"), QStringLiteral("Wird abgebrochen …")},
        {QStringLiteral("This video is already in the queue."),
         QStringLiteral("Dieses Video befindet sich bereits in der Warteschlange.")},
        {QStringLiteral("Waiting in queue"), QStringLiteral("Wartet in der Warteschlange")},
        {QStringLiteral("Already in the library: "), QStringLiteral("Bereits in der Bibliothek: ")},
        {QStringLiteral("Already present in the library"),
         QStringLiteral("Bereits in der Bibliothek vorhanden")},
        {QStringLiteral("Importing into the library …"),
         QStringLiteral("Wird in die Bibliothek importiert …")},
        {QStringLiteral("Downloaded file could not be found in the target folder."),
         QStringLiteral("Heruntergeladene Datei konnte nicht im Zielordner gefunden werden.")},
        {QStringLiteral("Please wait until the yt-dlp update has finished."),
         QStringLiteral("Bitte warten, bis die yt-dlp-Aktualisierung abgeschlossen ist.")},
        {QStringLiteral("Updating yt-dlp …"), QStringLiteral("Aktualisiere yt-dlp …")},
        {QStringLiteral("yt-dlp was updated successfully."),
         QStringLiteral("yt-dlp wurde erfolgreich aktualisiert.")},
        {QStringLiteral("yt-dlp was not found. Please click “Get yt-dlp” above."),
         QStringLiteral("yt-dlp wurde nicht gefunden. Bitte oben auf „yt-dlp laden“ klicken.")},
        {QStringLiteral("ffprobe was not found. Please install ffmpeg."),
         QStringLiteral("ffprobe wurde nicht gefunden. Bitte ffmpeg installieren.")},
        {QStringLiteral("Target path is not a folder: "), QStringLiteral("Zielpfad ist kein Ordner: ")},
        {QStringLiteral("Could not create target folder: "),
         QStringLiteral("Zielordner konnte nicht erstellt werden: ")},
        {QStringLiteral("Could not create target folder."),
         QStringLiteral("Zielordner konnte nicht erstellt werden.")},
        {QStringLiteral("Could not start yt-dlp."), QStringLiteral("yt-dlp konnte nicht gestartet werden.")},
        {QStringLiteral("Please wait for or cancel active downloads first."),
         QStringLiteral("Bitte zuerst laufende Downloads abwarten oder abbrechen.")},
        {QStringLiteral("Could not remove managed yt-dlp."),
         QStringLiteral("Benutzerverwaltetes yt-dlp konnte nicht entfernt werden.")},
        {QStringLiteral("Managed yt-dlp removed (no system version found)."),
         QStringLiteral("Benutzerverwaltetes yt-dlp entfernt (keine System-Version gefunden).")},
        {QStringLiteral("HTTPS/TLS is not enabled in this Qt installation."),
         QStringLiteral("HTTPS/TLS ist in dieser Qt-Installation nicht aktiviert.")},
        {QStringLiteral("Could not determine the latest yt-dlp version."),
         QStringLiteral("Neueste yt-dlp-Version konnte nicht ermittelt werden.")},
        {QStringLiteral("Too many redirects during download."),
         QStringLiteral("Zu viele Weiterleitungen beim Download.")},
        {QStringLiteral("Could not write yt-dlp to disk."),
         QStringLiteral("yt-dlp konnte nicht auf die Festplatte geschrieben werden.")},
        {QStringLiteral("Starting yt-dlp …"), QStringLiteral("Starte yt-dlp …")},
        {QStringLiteral("Downloading yt-dlp %1 …"), QStringLiteral("Lade yt-dlp %1 …")},
        {QStringLiteral("Downloading yt-dlp %1 (%2) …"), QStringLiteral("Lade yt-dlp %1 (%2) …")},

        // Database / media (error contexts)
        {QStringLiteral("Could not prepare database query"),
         QStringLiteral("Datenbankabfrage konnte nicht vorbereitet werden")},
        {QStringLiteral("Database error"), QStringLiteral("Datenbankfehler")},
        {QStringLiteral("Could not open database"), QStringLiteral("Datenbank konnte nicht geöffnet werden")},
        {QStringLiteral("Could not read schema version"),
         QStringLiteral("Schema-Version konnte nicht gelesen werden")},
        {QStringLiteral("Could not read database schema"),
         QStringLiteral("Datenbankschema konnte nicht gelesen werden")},
        {QStringLiteral("Could not start migration transaction"),
         QStringLiteral("Migrationstransaktion konnte nicht gestartet werden")},
        {QStringLiteral("Could not migrate tags"), QStringLiteral("Tags konnten nicht migriert werden")},
        {QStringLiteral("Could not prepare tag migration"),
         QStringLiteral("Tag-Migration konnte nicht vorbereitet werden")},
        {QStringLiteral("Tag migration failed"), QStringLiteral("Tag-Migration fehlgeschlagen")},
        {QStringLiteral("Could not migrate colors"), QStringLiteral("Farben konnten nicht migriert werden")},
        {QStringLiteral("Could not prepare color migration"),
         QStringLiteral("Farb-Migration konnte nicht vorbereitet werden")},
        {QStringLiteral("Color migration failed"), QStringLiteral("Farb-Migration fehlgeschlagen")},
        {QStringLiteral("Could not migrate playlists"),
         QStringLiteral("Playlists konnten nicht migriert werden")},
        {QStringLiteral("Could not prepare playlist migration"),
         QStringLiteral("Playlist-Migration konnte nicht vorbereitet werden")},
        {QStringLiteral("Playlist migration failed"), QStringLiteral("Playlist-Migration fehlgeschlagen")},
        {QStringLiteral("Could not finish migration"),
         QStringLiteral("Migration konnte nicht abgeschlossen werden")},
        {QStringLiteral("Could not start migration transaction (v2)"),
         QStringLiteral("Migrationstransaktion (v2) konnte nicht gestartet werden")},
        {QStringLiteral("Could not finish migration (v2)"),
         QStringLiteral("Migration (v2) konnte nicht abgeschlossen werden")},
        {QStringLiteral("Could not start migration transaction (v3)"),
         QStringLiteral("Migrationstransaktion (v3) konnte nicht gestartet werden")},
        {QStringLiteral("Could not finish migration (v3)"),
         QStringLiteral("Migration (v3) konnte nicht abgeschlossen werden")},
        {QStringLiteral("Could not prepare search"), QStringLiteral("Suche konnte nicht vorbereitet werden")},
        {QStringLiteral("Could not create playlist"),
         QStringLiteral("Playlist konnte nicht angelegt werden")},
        {QStringLiteral("Could not delete tag"), QStringLiteral("Tag konnte nicht gelöscht werden")},
        {QStringLiteral("Could not add video to playlist"),
         QStringLiteral("Video konnte nicht zur Playlist hinzugefügt werden")},
        {QStringLiteral("SQLite driver (QSQLITE) is not available."),
         QStringLiteral("SQLite-Treiber (QSQLITE) ist nicht verfügbar.")},
        {QStringLiteral("Invalid database schema version (%1)."),
         QStringLiteral("Ungültige Datenbank-Schema-Version (%1).")},
        {QStringLiteral("Database schema (version %1) is newer than this Filmspind version (supports %2)."),
         QStringLiteral(
             "Datenbank-Schema (Version %1) ist neuer als diese Filmspind-Version (unterstützt %2).")},
        {QStringLiteral("Database schema is incomplete (missing table: %1)."),
         QStringLiteral("Datenbank-Schema ist unvollständig (fehlende Tabelle: %1).")},
        {QStringLiteral("Tags must not contain commas."),
         QStringLiteral("Tags dürfen kein Komma enthalten.")},
        {QStringLiteral("Channel name does not yield a valid tag."),
         QStringLiteral("Kanalname ergibt keinen gültigen Tag.")},
        {QStringLiteral("Invalid color value: "), QStringLiteral("Ungültiger Farbwert: ")},
        {QStringLiteral("Search failed"), QStringLiteral("Suche fehlgeschlagen")},
        {QStringLiteral("Video query failed"), QStringLiteral("Video-Abfrage fehlgeschlagen")},
        {QStringLiteral("Could not load video"), QStringLiteral("Video konnte nicht geladen werden")},
        {QStringLiteral("Could not restore video"),
         QStringLiteral("Video konnte nicht wiederhergestellt werden")},
        {QStringLiteral("Could not start migration transaction (v4)"),
         QStringLiteral("Migrations-Transaktion konnte nicht gestartet werden (v4)")},
        {QStringLiteral("Could not finish migration (v4)"),
         QStringLiteral("Migration konnte nicht abgeschlossen werden (v4)")},
        {QStringLiteral("Could not compute statistics"),
         QStringLiteral("Statistik konnte nicht berechnet werden")},
        {QStringLiteral("Could not load timeline"), QStringLiteral("Zeitreihe konnte nicht geladen werden")},
        {QStringLiteral("Could not load list"), QStringLiteral("Liste konnte nicht geladen werden")},
        {QStringLiteral("Import transaction failed"), QStringLiteral("Import-Transaktion fehlgeschlagen")},
        {QStringLiteral("Import query failed"), QStringLiteral("Import-Abfrage fehlgeschlagen")},
        {QStringLiteral("Path update query failed"), QStringLiteral("Pfad-Update-Abfrage fehlgeschlagen")},
        {QStringLiteral("Could not save video"), QStringLiteral("Video konnte nicht gespeichert werden")},
        {QStringLiteral("Could not save tag"), QStringLiteral("Tag konnte nicht gespeichert werden")},
        {QStringLiteral("Could not update path"), QStringLiteral("Pfad konnte nicht aktualisiert werden")},
        {QStringLiteral("Could not save import batch"),
         QStringLiteral("Import-Batch konnte nicht gespeichert werden")},
        {QStringLiteral("Transaction failed"), QStringLiteral("Transaktion fehlgeschlagen")},
        {QStringLiteral("Could not remove video"), QStringLiteral("Video konnte nicht entfernt werden")},
        {QStringLiteral("Channel tag failed"), QStringLiteral("Kanal-Tag fehlgeschlagen")},
        {QStringLiteral("Could not tag channel"), QStringLiteral("Kanal konnte nicht getaggt werden")},
        {QStringLiteral("Could not save order"),
         QStringLiteral("Reihenfolge konnte nicht gespeichert werden")},
        {QStringLiteral("Foreign key check failed"), QStringLiteral("Foreign-Key-Prüfung fehlgeschlagen")},
        {QStringLiteral("Playlist check failed"), QStringLiteral("Playlist-Prüfung fehlgeschlagen")},
        {QStringLiteral("ffprobe could not be started: "),
         QStringLiteral("ffprobe konnte nicht gestartet werden: ")},
        {QStringLiteral("ffprobe timed out: "), QStringLiteral("ffprobe-Zeitüberschreitung: ")},
        {QStringLiteral("ffprobe failed: "), QStringLiteral("ffprobe fehlgeschlagen: ")},
        {QStringLiteral("Invalid ffprobe output: "), QStringLiteral("Ungültige ffprobe-Ausgabe: ")},
        {QStringLiteral("Unsupported export format: "), QStringLiteral("Nicht unterstütztes Exportformat: ")},
        {QStringLiteral("(no extension)"), QStringLiteral("(keine Endung)")},

        {QStringLiteral("Could not remove tag"), QStringLiteral("Tag konnte nicht entfernt werden")},
        {QStringLiteral("Could not rename tag"), QStringLiteral("Tag konnte nicht umbenannt werden")},
        {QStringLiteral("Could not rename playlist"),
         QStringLiteral("Playlist konnte nicht umbenannt werden")},
        {QStringLiteral("Playlist entry failed"), QStringLiteral("Playlist-Eintrag fehlgeschlagen")},
        {QStringLiteral("Could not read playlist"), QStringLiteral("Playlist konnte nicht gelesen werden")},
        {QStringLiteral("Could not load colors"), QStringLiteral("Farben konnten nicht geladen werden")},
        {QStringLiteral("Could not load tag keys"),
         QStringLiteral("Tag-Schlüssel konnten nicht geladen werden")},
        {QStringLiteral("Could not load known paths"),
         QStringLiteral("Bekannte Pfade konnten nicht geladen werden")},
        {QStringLiteral("Could not load known hashes"),
         QStringLiteral("Bekannte Hashes konnten nicht geladen werden")},
        {QStringLiteral("Video was not found."), QStringLiteral("Video wurde nicht gefunden.")},
        {QStringLiteral("Video was not found in this playlist."),
         QStringLiteral("Video wurde in dieser Playlist nicht gefunden.")},
        {QStringLiteral("Could not remove video from playlist"),
         QStringLiteral("Video konnte nicht aus der Playlist entfernt werden")},
        {QStringLiteral("Foreign key integrity violation detected."),
         QStringLiteral("Foreign-Key-Integritätsverletzung erkannt.")},

        // Extended error / status messages
        {QStringLiteral("Unknown list type: "), QStringLiteral("Unbekannter Listentyp: ")},
        {QStringLiteral("Tag must not be empty."), QStringLiteral("Tag darf nicht leer sein.")},
        {QStringLiteral("Tag name must not be empty."), QStringLiteral("Tag-Name darf nicht leer sein.")},
        {QStringLiteral("Playlist name must not be empty."),
         QStringLiteral("Playlist-Name darf nicht leer sein.")},
        {QStringLiteral("This playlist already exists: "),
         QStringLiteral("Diese Playlist gibt es bereits: ")},
        {QStringLiteral("Playlist was not found."), QStringLiteral("Playlist wurde nicht gefunden.")},
        {QStringLiteral("Could not create data directory: "),
         QStringLiteral("Datenverzeichnis konnte nicht erstellt werden: ")},
        {QStringLiteral("Export failed: "), QStringLiteral("Export fehlgeschlagen: ")},
        {QStringLiteral("Could not load videos for export: "),
         QStringLiteral("Videos für den Export konnten nicht geladen werden: ")},
        {QStringLiteral("No file path available."), QStringLiteral("Kein Dateipfad vorhanden.")},
        {QStringLiteral("File not found: "), QStringLiteral("Datei nicht gefunden: ")},
        {QStringLiteral("Folder not found: "), QStringLiteral("Ordner nicht gefunden: ")},
        {QStringLiteral("yt-dlp is already up to date."), QStringLiteral("yt-dlp ist bereits aktuell.")},
        {QStringLiteral("yt-dlp %1 is already up to date."),
         QStringLiteral("yt-dlp %1 ist bereits aktuell.")},
        {QStringLiteral("Disallowed redirect while fetching yt-dlp."),
         QStringLiteral("Unerlaubte Weiterleitung beim Laden von yt-dlp.")},

        // Main
        {QStringLiteral("Could not open database:\n\n"),
         QStringLiteral("Datenbank konnte nicht geöffnet werden:\n\n")},
    };
    return map;
}

} // namespace

namespace AppI18n {

void setLanguage(const QString& language) {
    const QString lang = language.trimmed().toLower();
    const QString normalized =
        (lang == QLatin1StringView("en")) ? QStringLiteral("en") : QStringLiteral("de");
    bool changed = false;
    {
        QMutexLocker lock(&g_mutex);
        if (g_language != normalized) {
            g_language = normalized;
            changed = true;
        }
    }
    if (changed) {
        installQtTranslations();
    }
}

void installQtTranslations() {
    QCoreApplication* app = QCoreApplication::instance();
    if (!app) {
        return;
    }
    QMutexLocker lock(&g_qtTranslatorMutex);
    const QString lang = language();
    if (g_qtTranslatorLanguage == lang) {
        return;
    }
    for (const auto& translator : g_qtTranslators) {
        app->removeTranslator(translator.get());
    }
    g_qtTranslators.clear();
    const QString path = QLibraryInfo::path(QLibraryInfo::TranslationsPath);
    const QLocale appLocale(lang == QLatin1StringView("de") ? QLocale::German : QLocale::English);
    for (const char* catalog : {"qtbase", "qtdeclarative", "qtquickcontrols2", "qtquickdialogs2"}) {
        auto translator = std::make_unique<QTranslator>();
        if (translator->load(appLocale, QLatin1StringView(catalog), "_", path)) {
            app->installTranslator(translator.get());
            g_qtTranslators.push_back(std::move(translator));
        }
    }
    g_qtTranslatorLanguage = lang;
}

QString language() {
    QMutexLocker lock(&g_mutex);
    return g_language;
}

bool isGerman() { return language() == QLatin1StringView("de"); }

QString tr(const char* englishSource) { return tr(QString::fromUtf8(englishSource)); }

QString tr(const QString& englishSource) {
    if (!isGerman()) {
        return englishSource;
    }
    const auto& map = deMap();
    const auto it = map.constFind(englishSource);
    return (it != map.cend()) ? it.value() : englishSource;
}

} // namespace AppI18n
