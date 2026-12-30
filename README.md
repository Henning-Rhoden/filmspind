<p align="right"><strong>Deutsch</strong> | <a href="README.en.md">English</a></p>

<p align="center">
  <img src="packaging/io.github.filmspind.Filmspind.svg" alt="Filmspind Logo" width="88" height="88">
</p>

<h1 align="center">Filmspind</h1>

<p align="center">
  <strong>Lokales Medienarchiv für heruntergeladene Videos unter Linux.</strong><br>
  Schnell, vollständig lokal und ohne API-Schlüssel – mit optionaler Download-Warteschlange über <code>yt-dlp</code>, entwickelt in C++23 und Qt 6 / QML.
</p>

<p align="center">
  <a href="CHANGELOG.md">Version 0.8.0</a> · <a href="LICENSE">Lizenz GPL-3.0-or-later</a> · Plattform Linux · Qt 6.8+
</p>

<p align="center">
  <a href="https://github.com/Henning-Rhoden/filmspind/releases/latest">Download</a>
  · <a href="https://github.com/Henning-Rhoden/filmspind">GitHub-Repository</a>
  · <a href="https://github.com/Henning-Rhoden/filmspind/issues">Issues</a>
  · <a href="CONTRIBUTING.md">Mitwirken</a>
  · <a href="CHANGELOG.md">Changelog</a>
</p>

---

## Inhalt

- [Überblick](#überblick)
- [Schnellstart](#schnellstart)
- [Funktionen](#funktionen)
- [Screenshots](#screenshots)
- [Tastenkürzel](#tastenkürzel)
- [Speicherpfade (XDG)](#speicherpfade-xdg)
- [Voraussetzungen](#voraussetzungen)
- [Entwicklung](#entwicklung)
- [Projektstruktur](#projektstruktur)
- [Autor und Lizenz](#autor-und-lizenz)

---

## Überblick

Filmspind indexiert lokal gespeicherte Videodateien (z. B. aus `yt-dlp`) in einer kompakten SQLite-Datenbank mit Volltextsuche, flexiblen Filtern, farbigen Tags, lokalen Playlists, Bewertungen, Statistiken und gecachten Vorschaubildern. Zusätzlich gibt es eine **optionale Hintergrund-Warteschlange** für berechtigte YouTube-Einzelvideos über `yt-dlp`, inklusive Vorab-Duplikaterkennung und `yt-dlp`-Updater.

Ohne gestarteten Download oder Update arbeitet Filmspind vollständig offline. Originale Videodateien werden beim Entfernen aus der Bibliothek niemals von der Festplatte gelöscht.

> **Hinweis:** Die Oberfläche ist in den Einstellungen auf Deutsch oder Englisch umschaltbar. Standard ist die Systemsprache. Alle Dialoge, Tooltips, Leerzustände, Fehlermeldungen und C++-Statusmeldungen folgen dieser Einstellung über `L10n` und `AppI18n`; auch die Qt-Standarddialoge werden beim Sprachwechsel neu geladen.

---

## Schnellstart

1. **Herunterladen:** Auf der [Release-Seite](https://github.com/Henning-Rhoden/filmspind/releases/latest) liegen AppImage, Linux-Binary und Flatpak-Datei bereit. Das AppImage bringt Qt und `ffprobe` mit; die Flatpak-Datei braucht `org.kde.Platform//6.11` von Flathub.
2. **Oder selbst bauen:** [Voraussetzungen](#voraussetzungen) prüfen (Linux, Qt 6.8+ und `ffprobe`), Repository klonen und Release-Build starten:

   ```sh
   git clone https://github.com/Henning-Rhoden/filmspind.git
   cd filmspind
   cmake --preset release
   cmake --build --preset release
   ./build-release/filmspind
   ```

3. Video-Ordner per Dialog (`Ctrl+I`) oder Drag & Drop importieren.
4. Optional: `yt-dlp` im Download-Dialog (`Ctrl+D`) installieren oder aktualisieren und Einzelvideos herunterladen.

Weitere Build-, Test- und Paketierungsbefehle stehen im Abschnitt [Entwicklung](#entwicklung).

---

## Funktionen

### Bibliothek & Import

- **Rekursiver Ordner-Import:** per Dialog oder Drag & Drop, mit Batch-Commits, Fortschrittsanzeige und Abbruch. Symlink-Schleifen werden vermieden.
- **Metadaten:** stammen aus `yt-dlp`-`.info.json`-Sidecars und `ffprobe`, inklusive YouTube-`video_id` und `source_url`.
- **Duplikaterkennung:** vorhandene Videos werden vor dem Download anhand der Video-ID erkannt; identische lokale Dateien per SHA-256 (1-MiB-Streaming).
- **Verschieben & Wechselmedien:** verschobene Dateien werden automatisch nachgezogen; abgezogene Wechselmedien sind abgesichert.
- **Originale bleiben erhalten:** Entfernen aus der Bibliothek löscht keine Videodatei von der Festplatte.
- **Fehlende Dateien erkennen:** *Bestand prüfen* in der Sidebar vergleicht die Bibliothek mit dem Dateisystem; fehlende Dateien erhalten auf Karte, Listenzeile und im Detaildialog ein Warn-Badge und lassen sich über den Filter *Dateistatus* gezielt anzeigen. Ein fehlgeschlagener Wiedergabeversuch markiert die Datei sofort als fehlend.
- **Löschen rückgängig machen:** Nach dem Entfernen einzelner oder mehrerer Videos erscheint ein Toast mit **Rückgängig** (9 s); alternativ stellt `Ctrl+Z` die gelöschten Einträge inklusive Bewertung, Tags, Farben, Playlist-Positionen und Dateistatus wieder her.

### Suche, Filter & Ansicht

- **Volltextsuche:** SQLite FTS5, diakritik-insensitiv, Prefix-Suche und `#tag`-Syntax, mit Debounce und `Esc`-Reset.
- **Filter-Panel:** animiert mit Zähler-Badge für Kanal, Tags (UND/ODER), Dauer, Auflösung, Gesehen-Status, Dateistatus, Bewertung inkl. *Unbewertet* und Importdatum.
- **Aktive Filter-Chips:** bleiben auch bei eingeklapptem Filter-Panel sichtbar. Beim Zurücksetzen bleibt die aktive Ansicht bzw. Playlist erhalten.
- **Synchroner Filterzustand:** Sidebar-Ansichten und Filter-Panel teilen einen Zustand. Eine Sidebar-Ansicht setzt widersprechende Status- oder Bewertungsfilter zurück; umgekehrt hebt ein manueller Filter eine widersprechende Sidebar-Ansicht auf.
- **Ansichten:** 16:9-Kartenraster mit Dichteregler `S` / `M` / `L` und Listenansicht (`Ctrl+G` / `Ctrl+L`), dauerhaft gespeichert.
- **Sidebar & Design:** einklappbare Sidebar (`Ctrl+B`) mit Live-Zählern für *Alle Videos*, *Ungesehen*, *Top bewertet*, jede Playlist und *Bestand prüfen*; dunkler Studio-Look mit einheitlichen Dialogen, Menüs, Dropdowns, Scrollbars und dezenten Toasts.
- **Schnellaktionen:** Gesehen-Status direkt auf Karte und Listen-Zeile umschalten, Kanalname oder Tag-Pill anklicken und sofort filtern. Nach erfolgreichem Start im System-Player wird das Video automatisch als gesehen markiert und aus *Ungesehen* entfernt.

### Tags, Playlists & Mehrfachauswahl

- **Tags:** Unicode-/NFC-normalisiert, mit globaler Verwaltung (Umbenennen inkl. Zusammenführen, Löschen, Farbwahl), 6 Farbvorlagen und Autocomplete im Detaildialog.
- **Kanalvorschläge:** direkt nach dem Import.
- **Playlists:** lokal, sortierbar und mit Live-Videozählern.
- **Mehrfachauswahl:** Videos per `Ctrl`-/`Shift`-Klick oder Auswahlmodus (`Ctrl+Shift+A`) in Karten- und Listenansicht markieren.
- **Sammelleiste:** zeigt die Anzahl, wählt alle Treffer aus (`Ctrl+A`) und erlaubt Bewerten, Gesehen-Status, Tag hinzufügen, Playlist-Zuordnung bzw. Entfernen sowie Löschen in einem Schritt.
- **Sicheres Beenden:** `Esc` beendet den Auswahlmodus – auch bei aktivem Suchfeld. Filter- und Suchwechsel leeren die Auswahl.

### Wiedergabe, Statistiken & Export

- **Detaildialog:** 16:9-Vorschaubanner mit Vor-/Zurück-Navigation (`‹`/`›`, `←`/`→`), Playlist-Auswahlmenü, klickbarem Kanalnamen, 5-Sterne-Bewertung, Gesehen-Status, Metadaten-Kacheln, Pfad kopieren, im Dateimanager öffnen, optionalem Quell-Link im Browser und Wiedergabe im System-Player.
- **Vorschaubilder:** liest `yt-dlp`-Sidecar-Bilder (`.webp`, `.jpg`, `.jpeg`, `.png`) oder extrahiert optional ein Bild per `ffmpeg`; skaliert asynchron auf maximal 480×270 JPEG und speichert atomar im XDG-Cache. Cache-Größe in den Einstellungen (`Ctrl+,`) einsehbar und mit einem Klick leerbar.
- **Statistiken:** KPI-Karten, Top-Kanäle, klickbare Tag-Wolke und 12-Monats-Zeitreihe (QtCharts).
- **Atomarer Export:** per `QSaveFile` als M3U, M3U8, JSON oder CSV (RFC 4180 mit Formel-Injection-Schutz). Exportiert wird stets die gesamte gefilterte Ansicht, nicht nur die geladene Seite.
- **Hilfen:** Einstellungen (`Ctrl+,`) und Tastenkürzel-Übersicht (`F1`).

### Downloads & yt-dlp

- **Einzelvideo-Downloads:** Dialog `Ctrl+D` für `youtube.com` / `youtu.be` mit `--no-playlist`, strenger `https://`-Prüfung und Aufruf ohne Shell (`--` als URL-Grenze). Rechtsklick ins URL-Feld öffnet ein Menü zum Einfügen kopierter Links.
- **Warteschlange:** läuft sequenziell im Hintergrund, mit Live-Zähler in der Sidebar und klickbarer Fortschrittsanzeige in der Statusleiste. Die Live-Fortschrittskarte zeigt Prozentwert, Status, Geschwindigkeit und einen animierten Balken.
- **Optionen:** 5 Qualitäts-Presets (*Beste Qualität*, *1080p*, *720p*, *480p*, *MP4-kompatibel*), wählbarer Zielordner, optionale Ziel-Playlist, `.info.json`- und Thumbnail-Mitnahme sowie direkter Einzeldatei-Import.
- **Hybrider Updater:** zeigt Version, Quelle, `ffmpeg`- und JS-Runtime-Status (`deno` / `node` / `quickjs`) in *Downloads* und *Einstellungen*. Bei beschreibbarem Binary führt **Aktualisieren** `yt-dlp --update` aus; bei schreibgeschützten Installationen (z. B. Flatpak `/app/bin` oder System-Paketmanager) wird das neueste offizielle Release mit SHA-256-Prüfung nach `$XDG_DATA_HOME/Filmspind/bin/yt-dlp` geladen (inkl. Zurücksetzen).
- **Nur berechtigte Inhalte:** vorgesehen für eigene, frei lizenzierte oder anderweitig berechtigte Downloads.
- **Datenschutz:** ohne gestarteten Download oder Update erfolgen keine Netzwerkzugriffe.

### Sprachen & Barrierefreiheit

- **Deutsch / English:** Umschalter in den Einstellungen, Standard nach System-Locale, Persistenz über QSettings. Alle Dialoge, Tooltips, Leerzustände, Fehlermeldungen und C++-Statusmeldungen folgen über `L10n` / `AppI18n`; Qt-Standarddialoge werden beim Sprachwechsel neu geladen.
- **Tastaturbedienung:** Alle benutzerdefinierten Schaltflächen, Karten, Listen-Zeilen, Chips, Playlist-Aktionen und Dialog-Bedienelemente sind per `Tab` fokussierbar, mit `Enter`/`Leertaste` bedienbar und mit sichtbarem Fokusrahmen ausgestattet. Playlist-Aktionen werden auch bei Tastaturfokus eingeblendet.
- **Screenreader:** Bedienelemente liefern `Accessible`-Metadaten; Karten und Listen-Zeilen melden im Auswahlmodus `checkable` und `checked`.

<details>
<summary><strong>Technische Details</strong></summary>

- **Pagination & Modell:** Die Bibliothek lädt 100 Treffer pro Seite. Seite und Gesamtzahl kommen aus einer Datenbankabfrage; der Kopfzeilen-Zähler zeigt stets alle Treffer. Zusätzliche Indizes für Gesehen-Status und Bewertung unterstützen große Bibliotheken. Detailnavigation, Positionsanzeige und Playlist-Verschieben nutzen die Gesamtzahl aller Treffer; am geladenen Seitenrand wird die nächste Seite nachgeladen. Ein Hash-Index hält Aktionen wie `indexOfVideo` schnell.
- **Datenbankfehler:** Schreibende Aktionen melden unbekannte IDs als Fehler, statt Erfolg vorzutäuschen. Lesehelfer geben Datenbankfehler zurück, statt leere Listen, Farben oder Tags still anzuzeigen.
- **Playlist-Reihenfolge:** Beim Verschieben tauscht Filmspind im Normalfall nur zwei Positionen, statt alle Einträge neu zu schreiben.
- **Export:** Berücksichtigt stets alle gefilterten Treffer, nicht nur die geladene Seite.
- **Dateistatus & Undo:** Schema v4 speichert den Fehlt-Status mit Index. Vor dem Löschen sichert `Library` einen In-Memory-Snapshot und stellt ihn per Transaktion mit den ursprünglichen IDs wieder her; verschobene Dateien verlieren den Fehlt-Status automatisch.

</details>

---

## Screenshots

> **Hinweis:** Die Screenshots zeigen Filmspind 0.8.0 mit einer Demo-Bibliothek aus fiktiven Einträgen.

<p align="center">
  <a href="docs/screenshot-main.png"><img src="docs/screenshot-main.png" alt="Filmspind Hauptansicht mit Sidebar und 16:9-Kartenraster" width="860"></a>
</p>

<p align="center"><em>Hauptansicht mit Sidebar und 16:9-Kartenraster</em></p>

---

<p align="center">
  <a href="docs/screenshot-list.png"><img src="docs/screenshot-list.png" alt="Kompakte Listenansicht mit Auflösung, Dateigröße, Tags und Bewertung" width="860"></a>
</p>

<p align="center"><em>Listenansicht mit Auflösung, Dateigröße, Tags und Bewertung</em></p>

---

<p align="center">
  <a href="docs/screenshot-detail.png"><img src="docs/screenshot-detail.png" alt="Video-Detaildialog mit 16:9-Banner, Navigation und Metadaten" width="860"></a>
</p>

<p align="center"><em>Video-Detaildialog mit Banner, Navigation und Metadaten</em></p>

---

<p align="center">
  <a href="docs/screenshot-downloads.png"><img src="docs/screenshot-downloads.png" alt="Download-Dialog mit URL-Eingabe, Qualität, Ziel-Playlist und Warteschlange" width="860"></a>
</p>

<p align="center"><em>Download-Dialog mit URL-Eingabe, Qualität, Ziel-Playlist und Warteschlange</em></p>

---

<p align="center">
  <a href="docs/screenshot-stats.png"><img src="docs/screenshot-stats.png" alt="Statistiken mit KPI-Karten, Kanälen, Tag-Wolke und Zeitreihe" width="860"></a>
</p>

<p align="center"><em>Statistiken mit Kennzahlen, Kanälen, Tag-Wolke und Zeitreihe</em></p>

---

<p align="center">
  <a href="docs/screenshot-settings.png"><img src="docs/screenshot-settings.png" alt="Einstellungen für Ansicht, Kartendichte, Downloads, yt-dlp-Update und Thumbnail-Cache" width="860"></a>
</p>

<p align="center"><em>Einstellungen für Ansicht, Downloads, yt-dlp-Update und Thumbnail-Cache</em></p>

---

<p align="center">
  <a href="docs/screenshot-about.png"><img src="docs/screenshot-about.png" alt="Über-Filmspind-Dialog mit Version, Autor, Lizenz und Funktionen" width="860"></a>
</p>

<p align="center"><em>Über-Dialog mit Version, Autor, Lizenz und Funktionen</em></p>

---

## Tastenkürzel

| Kürzel | Aktion |
| :--- | :--- |
| `Ctrl+F` | Suchfeld fokussieren |
| `Ctrl+I` | Video-Ordner importieren |
| `Ctrl+D` | YouTube-Downloads öffnen |
| `Ctrl+B` | Sidebar ein- oder ausklappen |
| `Ctrl+G` / `Ctrl+L` | Zwischen Karten- und Listenansicht wechseln |
| `Ctrl+Shift+A` | Auswahlmodus ein- oder ausschalten |
| `Ctrl+A` | Alle Treffer auswählen (startet den Auswahlmodus) |
| `Ctrl+Z` | Letztes Entfernen aus der Bibliothek rückgängig machen |
| `Ctrl+1` / `2` / `3` | *Alle Videos* / *Ungesehen* / *Top bewertet* |
| `Ctrl+,` | Einstellungen öffnen |
| `F1` | Tastenkürzel-Übersicht öffnen |
| `Esc` | Suchfeld leeren, Filterleiste schließen oder Auswahlmodus beenden (auch bei aktivem Suchfeld) |
| `Pfeiltasten` | Navigation im Raster, in der Liste oder im Detaildialog (`←`/`→`) |
| `Tab` | Fokus zum nächsten Bedienelement bewegen |
| `Enter` / `Leertaste` | Video in der Detailansicht öffnen oder im Auswahlmodus markieren |
| `Ctrl` / `Shift` + Klick | Video auswählen bzw. Bereich markieren |
| `Ctrl+Q` | Anwendung beenden |

---

## Speicherpfade (XDG)

Filmspind folgt der XDG-Base-Directory-Spezifikation und verändert keine bestehenden Videodateien:

| Zweck | Standardpfad |
| :--- | :--- |
| SQLite-Bibliothek | `$XDG_DATA_HOME/Filmspind/library.db` (Standard: `~/.local/share/Filmspind/library.db`) |
| Optionales benutzerverwaltetes `yt-dlp` | `$XDG_DATA_HOME/Filmspind/bin/yt-dlp` (Standard: `~/.local/share/Filmspind/bin/yt-dlp`) |
| Konfiguration (Fenster, Ansicht, Dichte, Downloads) | `$XDG_CONFIG_HOME/Filmspind/filmspind.ini` (Standard: `~/.config/Filmspind/filmspind.ini`) |
| Thumbnail-Cache | `$XDG_CACHE_HOME/Filmspind/thumbs/` (Standard: `~/.cache/Filmspind/thumbs/`) |
| Standard-Download-Ordner (änderbar) | `~/Videos/Filmspind` (`QStandardPaths::MoviesLocation`) |

---

## Voraussetzungen

### Laufzeit

- Linux (Wayland oder X11)
- Qt 6.8+ (`Core`, `Gui`, `Network`, `Widgets`, `Charts`, `Quick`, `QuickControls2`, `QuickDialogs2`, `Qml`, `Sql`, `Svg` für Icons, optional `ImageFormats` für `.webp`-Thumbnails)
- `ffprobe` (aus `ffmpeg`) für den Video-Import
- Optional für Thumbnails und 1080p+-Merges: `ffmpeg`
- Optional für den integrierten Downloader: `yt-dlp` (samt `python3 >= 3.11` für das offizielle Zipimport-Binary; alternativ direkt in der App installierbar) sowie eine JavaScript-Runtime für vollständige YouTube-Formatunterstützung (`deno` empfohlen, alternativ `node` oder `quickjs`)

### Build

- C++23-Compiler (GCC 14+ oder Clang 17+)
- CMake 3.28+ und Ninja
- Optional für Tests: Catch2 v3, `Qt6::Test` und `Qt6::QuickTest`
- Optional für Formatierung: `clang-format`

### Abhängigkeiten installieren

Filmspind braucht Qt 6.8 oder neuer. Debian 13+, Ubuntu 25.04+, Fedora 41+ und Arch Linux passen. Ältere Systeme liefern eine zu alte Qt-Version. Dort Qt 6.8+ mit dem Qt-Online-Installer installieren oder ein neueres System nutzen.

Debian 13+ und Ubuntu 25.04+:

```sh
sudo apt install cmake ninja-build g++-14 ffmpeg \
  qt6-base-dev qt6-declarative-dev qt6-charts-dev qt6-svg-dev \
  qt6-image-formats-plugins qt6-declarative-dev-tools \
  qml6-module-qtcharts qml6-module-qtquick \
  qml6-module-qtquick-controls qml6-module-qtquick-dialogs \
  qml6-module-qtquick-layouts qml6-module-qtquick-templates \
  catch2 clang-format
```

Fedora 41+:

```sh
sudo dnf install cmake ninja-build gcc-c++ ffmpeg-free \
  qt6-qtbase-devel qt6-qtdeclarative-devel qt6-qtcharts-devel \
  qt6-qtsvg-devel qt6-qtimageformats \
  catch2-devel clang-tools-extra
```

Arch Linux:

```sh
sudo pacman -S --needed base-devel cmake ninja gcc ffmpeg \
  qt6-base qt6-declarative qt6-charts qt6-svg qt6-imageformats \
  catch2 clang
```

`catch2` und `clang-format` sind optional. Ohne sie fehlen nur die Tests und die Formatierungsprüfung.

---

## Entwicklung

### Repository klonen

```sh
git clone https://github.com/Henning-Rhoden/filmspind.git
cd filmspind
```

### Release-Build & Start

```sh
cmake --preset release
cmake --build --preset release

# Anwendung starten
./build-release/filmspind
```

### Tests & Linting

```sh
cmake --preset ci
cmake --build --preset ci
cmake --build --preset ci --target filmspind_core_qmllint
ctest --preset ci --output-on-failure --no-tests=error
```

<details>
<summary><strong>Compiler- und Hardening-Flags</strong></summary>

Alle Targets werden mit `-Wall -Wextra -Wpedantic` gebaut. Release-Builds aktivieren zusätzlich Compiler-Hardening (`-fstack-protector-strong`, `-fstack-clash-protection`, `-ftrivial-auto-var-init=zero`, `_FORTIFY_SOURCE=3`).

</details>

### Installation

```sh
cmake --install build-release --prefix /usr/local
```

Installiert werden die ausführbare Datei `filmspind`, der `.desktop`-Starter, die AppStream-Metadaten (`metainfo.xml`) sowie die SVG- und PNG-Icons.

### Paketierung

#### Flatpak

Die fertige Flatpak-Datei liegt auf der [Release-Seite](https://github.com/Henning-Rhoden/filmspind/releases/latest). Sie benötigt `org.kde.Platform//6.11` von Flathub und wird so installiert:

```sh
flatpak install --user ./Filmspind-0.8.0-x86_64.flatpak
flatpak run io.github.filmspind.Filmspind
```

Das Manifest unter `packaging/io.github.filmspind.Filmspind.yml` baut auf `org.kde.Platform` / `org.kde.Sdk` **6.11** (inklusive Python 3, `ffprobe` und `ffmpeg`), aktiviert `--share=network` (ausschließlich für nutzergestartete Downloads und `yt-dlp`-Updates) und bündelt gepinnte, SHA-256-geprüfte Releases von `yt-dlp` (`2026.12.12`) und `deno` (`v2.9.9`) unter `/app/bin`. Spätere `yt-dlp`-Aktualisierungen lassen sich direkt per Update-Button in das beschreibbare Nutzer-Datenverzeichnis laden.

```sh
flatpak-builder --user --install --force-clean build-flatpak packaging/io.github.filmspind.Filmspind.yml
flatpak run io.github.filmspind.Filmspind
```

#### AppImage

```sh
./packaging/appimage.sh
```

Erfordert `cmake`, `ninja`, `linuxdeploy` und `linuxdeploy-plugin-qt` im `PATH`. Mit `BUNDLE_FFPROBE=0` wird `ffprobe` nicht mit in das AppImage eingebettet; mit `BUNDLE_YTDLP=1` wird zusätzlich das im `PATH` gefundene `yt-dlp` nach `usr/bin/yt-dlp` kopiert (geprüft als eigenständiges Zipapp- oder ELF-Binary, kein Distro-Wrapper-Skript). Temporäre Verzeichnisse (`build-appimage`, `AppDir`) werden am Ende automatisch entfernt (abschaltbar mit `CLEAN_BUILD=0`).

### Beitragen

- [CONTRIBUTING.md](CONTRIBUTING.md) – Beitragsrichtlinien und Entwicklungskonventionen
- [SECURITY.md](SECURITY.md) – Sicherheitsmeldungen
- [CHANGELOG.md](CHANGELOG.md) – Versionshistorie
- [CODE_OF_CONDUCT.md](CODE_OF_CONDUCT.md) – Verhaltenskodex

---

## Projektstruktur

```text
filmspind/
├── src/
│   ├── main.cpp             # Einstiegspunkt, QSettings, Smoke-Test
│   ├── media.{hpp,cpp}      # SHA-256, ffprobe, yt-dlp .info.json und FTS-Query
│   ├── export.cpp           # M3U/M3U8, JSON und CSV (mit Formel-Injection-Schutz)
│   ├── database.{hpp,cpp}   # SQLite-Zugriff, FTS5 und Abfragen
│   ├── database_schema.cpp  # Schema-Prüfung und Migration (v0→v1→v2→v3→v4)
│   ├── importer.{hpp,cpp}   # Asynchroner Ordner-Importer (std::jthread, Batching)
│   ├── thumbnails.{hpp,cpp} # Asynchroner XDG-Thumbnail-Cache (Sidecar / ffmpeg)
│   ├── library.{hpp,cpp}    # QAbstractListModel (QML_ELEMENT) und Anwendungs-Facade
│   ├── library_desktop.cpp  # Export, Desktop-Aktionen und Cache-Zugriff
│   ├── downloader.{hpp,cpp} # yt-dlp-Warteschlange und Prozesssteuerung
│   ├── downloader_update.cpp # Updater, Redirect-Prüfung und SHA-256-Installation
│   └── yt_dlp_util.{hpp,cpp} # URL-, Format-, Fortschritts- und Prüfsummenhelfer
├── qml/                     # 37 QML-Komponenten & Singletons (inkl. Dialog-Sektionen) + icons/ui/ (48 SVG-Icons)
├── tests/                   # Catch2-Unit-Tests (inkl. Offline-Downloader-Tests) & QuickTest
├── packaging/               # Icons (SVG/PNG), .desktop, AppStream XML, Flatpak, AppImage
├── .github/                 # CI-Workflow und Issue-/PR-Templates
├── docs/                    # Screenshots der Anwendung
├── CONTRIBUTING.md          # Beitragsrichtlinien (Deutsch)
├── CONTRIBUTING.en.md       # Contribution guidelines (English)
├── SECURITY.md              # Sicherheitsmeldungen (Deutsch)
├── SECURITY.en.md           # Security reports (English)
├── CHANGELOG.md             # Versionshistorie (Deutsch)
├── CHANGELOG.en.md          # Release history (English)
├── CODE_OF_CONDUCT.md       # Verhaltenskodex (Deutsch)
├── CODE_OF_CONDUCT.en.md    # Code of conduct (English)
├── LICENSE                  # GNU GPL-3.0-or-later (unveränderter Lizenztext)
└── NOTICE.md                # Copyright-, SPDX- und Qt-Hinweise
```

---

## Autor und Lizenz

- **Autor & Entwickler:** Henning Rhoden (Henne)
- **GitHub:** [Henning-Rhoden/filmspind](https://github.com/Henning-Rhoden/filmspind)
- **Mitwirken & Sicherheit:** [CONTRIBUTING.md](CONTRIBUTING.md) · [SECURITY.md](SECURITY.md)
- **Lizenz:** **GNU General Public License v3.0 or later** (`GPL-3.0-or-later`) – vollständiger Lizenztext in [LICENSE](LICENSE).
- Diagramme verwenden **QtCharts** unter der GNU GPLv3; optionale Downloads und Metadaten nutzen externe Werkzeuge (`yt-dlp`, `ffmpeg`/`ffprobe`, `deno`) unter ihren jeweiligen Lizenzen.
