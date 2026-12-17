<p align="right"><strong>Deutsch</strong> | <a href="README.en.md">English</a></p>

<p align="center">
  <img src="packaging/io.github.filmspind.Filmspind.svg" alt="Filmspind Logo" width="88" height="88">
</p>

<h1 align="center">Filmspind</h1>

<p align="center">
  <strong>Ein modernes, lokales Medienarchiv für heruntergeladene YouTube-Videos unter Linux.</strong><br>
  Schnell, lokal, ohne API-Schlüssel – mit optionaler Download-Warteschlange über <code>yt-dlp</code>, entwickelt in C++23 und Qt 6 / QML.
</p>

<p align="center">
  <code>Version 0.7.0</code> · <code>GNU GPL-3.0-or-later</code> · <code>C++23</code> · <code>Qt 6.8+</code> · <code>SQLite FTS5</code> · <code>Linux</code>
</p>

<p align="center">
  <a href="https://github.com/rhodenhenning-commits/filmspind/actions/workflows/ci.yml"><img src="https://github.com/rhodenhenning-commits/filmspind/actions/workflows/ci.yml/badge.svg" alt="CI"></a>
  · <a href="https://github.com/rhodenhenning-commits/filmspind">GitHub-Repository</a>
  · <a href="https://github.com/rhodenhenning-commits/filmspind/issues">Issues</a>
</p>

![Filmspind Hauptansicht mit Sidebar und 16:9-Kartenraster](docs/screenshot-main.png)

---

## Überblick

Filmspind indexiert lokal gespeicherte Videodateien (z. B. aus `yt-dlp`) in einer kompakten SQLite-Datenbank mit Volltextsuche, flexiblen Filtern, farbigen Tags, lokalen Playlists, Bewertungen, Statistiken und gecachten Video-Thumbnails. Zusätzlich bietet Filmspind eine **optionale Hintergrund-Download-Warteschlange** für berechtigte YouTube-Einzelvideos über `yt-dlp` (inklusive Vorab-Duplikaterkennung und `yt-dlp`-Update-Button). Ohne gestarteten Download oder Update arbeitet die App vollständig offline; originale Videodateien werden beim Entfernen aus der Bibliothek niemals von der Festplatte gelöscht.

### Highlights

- **Durchgängige Oberfläche im dunklen Studio-Look** – Einheitlich gestaltete Dialoge, Kontextmenüs, Dropdowns und Scrollbars; **einklappbare Navigations-Sidebar** (`Ctrl+B`) mit Live-Zählern für *Alle Videos*, *Ungesehen*, *Top bewertet* und jede *Playlist*; umschaltbare **16:9-Kartenansicht** (mit **Dichteregler** `S` / `M` / `L`) und **Listenansicht** (dauerhaft gespeichert).
- **UI-Sprache Deutsch / English** – Umschalter in den Einstellungen, Standard nach System-Locale, Persistenz über QSettings; alle Dialoge, Tooltips, Leerzustände, Fehlermeldungen und C++-Statusmeldungen folgen über `L10n` / `AppI18n`. Auch die Qt-Standarddialoge werden beim Sprachwechsel neu geladen.
- **Echte Pagination & schnelles Modell** – Die Bibliothek lädt Treffer seitenweise nach (100 Einträge pro Seite); Seite und Gesamtzahl kommen aus einer Datenbankabfrage. Zusätzliche Indizes für Gesehen-Status und Bewertung unterstützen große Bibliotheken, und der Kopfzeilen-Zähler zeigt stets alle Treffer. Detailnavigation, Positionsanzeige und Playlist-Verschieben nutzen die Gesamtzahl aller Treffer; am geladenen Seitenrand lädt Filmspind beim Verschieben die nächste Seite nach. Ein Hash-Index hält Aktionen wie `indexOfVideo` schnell. Der Export berücksichtigt stets alle gefilterten Treffer, nicht nur die geladene Seite.
- **Klare Datenbankfehler & schnelle Playlist-Reihenfolge** – Schreibende Aktionen melden unbekannte IDs als Fehler, statt Erfolg vorzutäuschen. Lesehelfer geben Datenbankfehler zurück, statt leere Listen, Farben oder Tags still anzuzeigen. Beim Verschieben in einer Playlist tauscht Filmspind im Normalfall nur zwei Positionen, statt alle Einträge neu zu schreiben.
- **YouTube-Downloads & Warteschlange (`yt-dlp`)** – Optionaler Download-Dialog (`Ctrl+D`) für **einzelne YouTube-Videos** (`youtube.com` / `youtu.be`, `--no-playlist`, strenge `https://`-Prüfung, Aufruf ohne Shell mit `--`). Läuft sequenziell im Hintergrund weiter, während du normal durch dein Archiv stöberst – mit Live-Zähler in der Sidebar und klickbarer Fortschrittsanzeige in der Statusleiste. 5 Qualitäts-Presets (*Beste Qualität*, *1080p*, *720p*, *480p*, *MP4-kompatibel*), wählbarer Zielordner, optionale Ziel-Playlist, `.info.json`- & Thumbnail-Mitnahme und direkter Einzeldatei-Import. Ein Rechtsklick ins URL-Feld öffnet ein **Einfügen**-Menü für kopierte Links. Über der Warteschlange zeigt eine **Live-Fortschrittskarte** während eines laufenden Downloads Prozentwert, Status, Geschwindigkeit und einen animierten Balken. *(Nur für eigene, frei lizenzierte oder berechtigte Downloads gedacht.)*
- **Hybrider `yt-dlp`-Updater** – Zeigt Version, Quelle, `ffmpeg`- und JS-Runtime-Status (`deno` / `node` / `quickjs`) in den Dialogen *Downloads* und *Einstellungen*. Ein Klick auf **Aktualisieren** führt bei beschreibbarem Binary `yt-dlp --update` aus; bei schreibgeschützten Installationen (z. B. Flatpak `/app/bin` oder System-Paketmanager) lädt Filmspind automatisch das neueste offizielle Release mit **SHA-256-Prüfung** nach `$XDG_DATA_HOME/Filmspind/bin/yt-dlp` (inkl. *Zurücksetzen*-Option).
- **Vorab-Duplikaterkennung & zuverlässiger Import** – Rekursiver Ordner-Import (ohne Symlink-Schleifen) per Dialog oder Drag & Drop mit Batch-Commits, Fortschrittsanzeige und Abbruch. Metadaten (inkl. YouTube-`video_id` und `source_url`) stammen aus `yt-dlp`-`.info.json`-Dateien und `ffprobe`. Bereits vorhandene Videos werden **vor** dem Download anhand der Video-ID erkannt; identische lokale Dateien per SHA-256 (1-MiB-Streaming), verschobene Dateien automatisch nachgezogen (inkl. Schutz für abgezogene Wechselmedien).
- **Schnellaktionen & aktiver Filterfluss** – 1-Klick-Gesehen-Toggle direkt auf Karte und Listen-Zeile, Klick auf Kanalname oder Tag-Pill zum sofortigen Filtern, **aktive Filter-Chips** auch bei geschlossenem Filter-Panel (behält beim Zurücksetzen die aktive Ansicht bzw. Playlist bei), dezente **Toast-Benachrichtigungen** sowie **Ordner-Import per Drag & Drop**. Beim erfolgreichen Start der Wiedergabe im System-Player wird das Video automatisch als gesehen markiert und aus *Ungesehen* entfernt.
- **Mehrfachauswahl & Sammelaktionen** – Videos per `Ctrl`-/`Shift`-Klick oder über den Auswahlmodus (`Ctrl+Shift+A`) in Karten- und Listenansicht markieren. Die Sammelleiste zeigt die Anzahl, wählt alle Treffer aus (`Ctrl+A`) und erlaubt Bewerten, Gesehen-Status, Tag hinzufügen, Playlist-Zuordnung bzw. Entfernen sowie Löschen in einem Schritt. `Esc` beendet den Auswahlmodus – auch bei aktivem Suchfeld; Filter- und Suchwechsel heben die Auswahl sicher auf.
- **Barrierefreie Tastaturbedienung** – Alle benutzerdefinierten Schaltflächen, Karten, Listen-Zeilen, Chips, Playlist-Aktionen und Dialog-Bedienelemente sind per `Tab` fokussierbar, mit `Enter`/`Leertaste` bedienbar und mit sichtbarem Fokusrahmen sowie `Accessible`-Metadaten für Screenreader ausgestattet. Playlist-Aktionen werden auch bei Tastaturfokus eingeblendet.
- **Echte Video-Thumbnails mit XDG-Cache** – Liest `yt-dlp`-Sidecar-Bilder (`.webp`, `.jpg`, `.jpeg`, `.png`) oder extrahiert optional ein Vorschaubild über `ffmpeg`, skaliert asynchron auf maximal 480×270 JPEG und speichert atomar im Cache. Cache-Größe lässt sich in den **Einstellungen** (`Ctrl+,`) einsehen und mit einem Klick leeren.
- **Blitzschnelle Suche & Filter** – SQLite-FTS5-Volltextsuche (diakritik-insensitiv, Prefix, `#tag`-Syntax) mit Debounce und `Esc`-Reset sowie ein animiertes Filter-Panel mit Zähler-Badge (Kanal, Tags mit UND/ODER, Dauer, Auflösung, Gesehen-Status, Bewertung inkl. *Unbewertet*, Importdatum). Sidebar-Ansichten und Filter-Panel nutzen denselben Filterzustand: Ein Klick auf eine Sidebar-Ansicht setzt widersprechende Status- oder Bewertungsfilter zurück; umgekehrt hebt eine manuelle Auswahl im Filter-Panel eine widersprechende Sidebar-Ansicht auf.
- **Tags & Playlists** – Unicode-/Umlaut-normalisierte Tags mit globaler Verwaltung (Umbenennen inkl. Zusammenführen, Löschen, freie Farbwahl) sowie 6 Farbvorlagen und Autocomplete im Detaildialog; Kanalnamen-Vorschläge direkt nach dem Import; lokale, sortierbare Playlists mit Live-Videozähler.
- **Detailansicht, Statistiken & Dialoge** – 16:9-Vorschaubanner mit **Vor-/Zurück-Navigation** (`‹`/`›`, `←`/`→`), **Playlist-Auswahlmenü**, klickbarem Kanalnamen, 5-Sterne-Bewertung, Gesehen-Status, Metadaten-Kacheln, Pfad kopieren, im Dateimanager öffnen, optionalem **Quell-Link im Browser** und Start im System-Player. Dazu Statistik-Dialog (KPI-Karten, Top-Kanäle, klickbare Tag-Wolke, 12-Monats-Zeitreihe), **Einstellungen** (`Ctrl+,`) und **Tastenkürzel-Übersicht** (`F1`).
- **Atomarer Export** – Exportiert die aktuell gefilterte Ansicht sicher per `QSaveFile` als **M3U**, **M3U8**, **JSON** oder **CSV** (RFC 4180 mit Formel-Injection-Schutz).

---

## Screenshots

> **Hinweis:** Die Screenshots zeigen Filmspind 0.6.0 mit einer Demo-Bibliothek aus fiktiven Einträgen.

| Listenansicht | Video-Detaildialog |
| :---: | :---: |
| ![Kompakte Listenansicht mit Auflösung, Dateigröße, Tags und Bewertung](docs/screenshot-list.png) | ![Video-Detaildialog mit 16:9-Banner, Navigation und Metadaten](docs/screenshot-detail.png) |

| YouTube-Downloads & Warteschlange | Statistiken & Diagramme |
| :---: | :---: |
| ![Download-Dialog mit URL-Eingabe, Qualität, Ziel-Playlist und Warteschlange](docs/screenshot-downloads.png) | ![Statistiken mit KPI-Karten, Kanälen, Tag-Wolke und Zeitreihe](docs/screenshot-stats.png) |

| Einstellungen & yt-dlp | Über Filmspind |
| :---: | :---: |
| ![Einstellungen für Ansicht, Kartendichte, Downloads, yt-dlp-Update und Thumbnail-Cache](docs/screenshot-settings.png) | ![Über-Filmspind-Dialog mit Version, Autor, Lizenz und Funktionen](docs/screenshot-about.png) |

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
| `Ctrl+1` / `2` / `3` | *Alle Videos* / *Ungesehen* / *Top bewertet* |
| `Ctrl+,` | Einstellungen öffnen |
| `F1` | Tastenkürzel-Übersicht öffnen |
| `Esc` | Suchfeld leeren, Filterleiste schließen oder Auswahlmodus beenden (auch bei aktivem Suchfeld) |
| `Pfeiltasten` | Navigation im Raster, in der Liste oder im Detaildialog (`←`/`→`) |
| `Tab` | Fokus zum nächsten Bedienelement bewegen |
| `Enter` / `Space` | Video in der Detailansicht öffnen oder im Auswahlmodus markieren |
| `Strg` / `Shift` + Klick | Video auswählen bzw. Bereich markieren |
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
- Optional für Thumbnails & 1080p+-Merges: `ffmpeg`
- Optional für den integrierten Downloader: `yt-dlp` (samt `python3 >= 3.11` für das offizielle Zipimport-Binary; alternativ direkt in der App per *yt-dlp laden* installierbar) sowie eine JavaScript-Runtime für vollständige YouTube-Formatunterstützung (`deno` empfohlen, alternativ `node` oder `quickjs`)

### Build
- C++23-Compiler (GCC 14+ oder Clang 17+)
- CMake 3.28+ und Ninja
- Optional für Tests: Catch2 v3, `Qt6::Test` und `Qt6::QuickTest`
- Optional für Formatierung: `clang-format`

---

## Bauen & Testen

### Repository klonen

```sh
git clone https://github.com/rhodenhenning-commits/filmspind.git
cd filmspind
```

### Mit CMake-Presets (empfohlen)

```sh
# Release-Build (Tests sind im Preset bereits deaktiviert)
cmake --preset release
cmake --build --preset release

# Anwendung starten
./build-release/filmspind
```

### Debug-Build, Tests & Linting

```sh
cmake --preset ci
cmake --build --preset ci
cmake --build --preset ci --target filmspind_core_qmllint
ctest --preset ci --output-on-failure --no-tests=error
```

Alle Targets werden mit `-Wall -Wextra -Wpedantic` gebaut. Release-Builds aktivieren zusätzlich Compiler-Hardening (`-fstack-protector-strong`, `-fstack-clash-protection`, `-ftrivial-auto-var-init=zero`, `_FORTIFY_SOURCE=3`).

### Systemweite Installation

```sh
cmake --install build-release --prefix /usr/local
```

Installiert werden die ausführbare Datei `filmspind`, der `.desktop`-Starter, die AppStream-Metadaten (`metainfo.xml`) sowie die SVG- und PNG-Icons.

---

## Paketierung

### Flatpak

Das Manifest unter `packaging/io.github.filmspind.Filmspind.yml` baut auf `org.kde.Platform` / `org.kde.Sdk` **6.11** (inklusive Python 3, `ffprobe` und `ffmpeg`), aktiviert `--share=network` (ausschließlich für nutzergestartete Downloads und `yt-dlp`-Updates) und bündelt gepinnte, SHA-256-geprüfte Releases von **`yt-dlp` (`2026.12.12`)** und **`deno` (`v2.9.9`)** unter `/app/bin`. Spätere `yt-dlp`-Aktualisierungen lassen sich direkt per Update-Button in das beschreibbare Nutzer-Datenverzeichnis laden.

```sh
flatpak-builder --user --install --force-clean build-flatpak packaging/io.github.filmspind.Filmspind.yml
flatpak run io.github.filmspind.Filmspind
```

### AppImage

```sh
./packaging/appimage.sh
```

Erfordert `cmake`, `ninja`, `linuxdeploy` und `linuxdeploy-plugin-qt` im `PATH`. Mit `BUNDLE_FFPROBE=0` wird `ffprobe` nicht mit in das AppImage eingebettet; mit `BUNDLE_YTDLP=1` wird zusätzlich das im `PATH` gefundene `yt-dlp` nach `usr/bin/yt-dlp` kopiert (dabei wird geprüft, dass es sich um ein eigenständiges Zipapp- oder ELF-Binary und kein Distro-Wrapper-Skript handelt). Temporäre Verzeichnisse (`build-appimage`, `AppDir`) werden am Ende automatisch entfernt (abschaltbar mit `CLEAN_BUILD=0`).

---

## Projektstruktur

```text
filmspind/
├── src/
│   ├── main.cpp             # Einstiegspunkt, QSettings, Smoke-Test
│   ├── media.{hpp,cpp}      # SHA-256, ffprobe, yt-dlp .info.json und FTS-Query
│   ├── export.cpp           # M3U/M3U8, JSON und CSV (mit Formel-Injection-Schutz)
│   ├── database.{hpp,cpp}   # SQLite-Zugriff, FTS5 und Abfragen
│   ├── database_schema.cpp  # Schema-Prüfung und Migration (v0→v1→v2→v3)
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
├── CONTRIBUTING.md          # Beitragsrichtlinien
├── SECURITY.md              # Sicherheitsmeldungen
├── CHANGELOG.md             # Versionshistorie
└── LICENSE.md               # GNU GPL-3.0-or-later
```

---

## Autor & Lizenz

- **Autor & Entwickler:** Henning Rhoden (Henne)
- **GitHub:** [rhodenhenning-commits/filmspind](https://github.com/rhodenhenning-commits/filmspind)
- **Mitwirken & Sicherheit:** [CONTRIBUTING.md](CONTRIBUTING.md) · [SECURITY.md](SECURITY.md)
- **Lizenz:** **GNU General Public License v3.0 or later** (`GPL-3.0-or-later`) – vollständiger Lizenztext in [LICENSE.md](LICENSE.md).
- Diagramme verwenden **QtCharts** unter der GNU GPLv3; optionale Downloads und Metadaten nutzen externe Werkzeuge (`yt-dlp`, `ffmpeg`/`ffprobe`, `deno`) unter ihren jeweiligen Lizenzen.
