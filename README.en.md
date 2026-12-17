<p align="right"><a href="README.md">Deutsch</a> | <strong>English</strong></p>

<p align="center">
  <img src="packaging/io.github.filmspind.Filmspind.svg" alt="Filmspind Logo" width="88" height="88">
</p>

<h1 align="center">Filmspind</h1>

<p align="center">
  <strong>A modern, local media archive for downloaded YouTube videos on Linux.</strong><br>
  Fast, local, and without API keys — with an optional background download queue powered by <code>yt-dlp</code>, built with C++23 and Qt 6 / QML.
</p>

<p align="center">
  <code>Version 0.7.0</code> · <code>GNU GPL-3.0-or-later</code> · <code>C++23</code> · <code>Qt 6.8+</code> · <code>SQLite FTS5</code> · <code>Linux</code>
</p>

<p align="center">
  <a href="https://github.com/rhodenhenning-commits/filmspind/actions/workflows/ci.yml"><img src="https://github.com/rhodenhenning-commits/filmspind/actions/workflows/ci.yml/badge.svg" alt="CI"></a>
  · <a href="https://github.com/rhodenhenning-commits/filmspind">GitHub repository</a>
  · <a href="https://github.com/rhodenhenning-commits/filmspind/issues">Issues</a>
</p>

![Filmspind main view with sidebar and 16:9 card grid](docs/screenshot-main.png)

---

## Overview

Filmspind indexes locally stored video files (for example downloaded with `yt-dlp`) in a compact SQLite database with full-text search, flexible filters, colored tags, local playlists, ratings, statistics, and cached video thumbnails. It also includes an **optional background download queue** for authorized single YouTube videos via `yt-dlp`, complete with pre-download duplicate detection and a built-in `yt-dlp` updater. Unless you start a download or update, the app stays completely offline; removing a video from the library never deletes the underlying file from disk.

> **Note:** The UI can be switched between German and English in Settings (system locale chooses the default).
>
> C++ status messages (import, download queue, yt-dlp updates) follow the same setting via `AppI18n`.

### Highlights

- **UI language German / English** – Switch in Settings with system-locale default and QSettings persistence; all dialogs, tooltips, empty states, error messages, and C++ status messages follow via `L10n` / `AppI18n`. Qt standard dialogs are also reloaded when the language changes.
- **True pagination & fast model** – The library loads matches page by page (100 entries per page); the page and total match count come from one database query. Additional indexes for watched status and rating support large libraries, and the header counter always shows all matches. Detail navigation, the position indicator, and playlist reordering use the total match count; when moving an item at the edge of the loaded page, Filmspind loads the next page first. A hash index keeps actions such as `indexOfVideo` fast. Export always covers all filtered matches, not only the loaded page.
- **Clear database errors & fast playlist ordering** – Write actions report unknown IDs as errors instead of claiming success. Read helpers return database errors instead of silently showing empty lists, colors, or tags. When reordering a playlist, Filmspind normally swaps only two positions instead of rewriting every entry.
- **Cohesive dark studio interface** – Consistently styled dialogs, context menus, dropdowns, and scrollbars; **collapsible navigation sidebar** (`Ctrl+B`) with live counts for *All Videos*, *Unwatched*, *Top Rated*, and every *Playlist*; switchable **16:9 card grid** (with `S` / `M` / `L` **card density**) and **list view** (persisted automatically).
- **YouTube downloads & background queue (`yt-dlp`)** – Optional download dialog (`Ctrl+D`) for **single YouTube videos** (`youtube.com` / `youtu.be`, `--no-playlist`, strict `https://` validation, invoked without a shell using `--`). Runs sequentially in the background so you can keep browsing and organizing, with a live sidebar badge and a clickable status-bar progress indicator. Includes 5 quality presets (*Best*, *1080p*, *720p*, *480p*, *MP4-compatible*), configurable target folder, optional playlist assignment, `.info.json` and thumbnail sidecars, and direct single-file import. Right-clicking the URL field opens a **Paste** menu for copied links. Above the queue, a **live progress card** shows the percentage, status, speed, and an animated bar while a download is running. *(Intended strictly for your own, openly licensed, or otherwise authorized downloads.)*
- **Hybrid `yt-dlp` updater** – Displays `yt-dlp` version, source, `ffmpeg`, and JS runtime status (`deno` / `node` / `quickjs`) in both *Downloads* and *Settings*. Clicking **Update** runs `yt-dlp --update` when the binary is writable; on read-only installs (such as Flatpak `/app/bin` or distro packages) it automatically downloads the latest official release with **SHA-256 verification** into `$XDG_DATA_HOME/Filmspind/bin/yt-dlp` (including a *Reset* option).
- **Pre-download deduplication & reliable import** – Recursive folder import (symlink-loop safe) via dialog or drag & drop with batched commits, progress reporting, and cancellation. Metadata (including YouTube `video_id` and `source_url`) is loaded from `yt-dlp` `.info.json` sidecars and `ffprobe`. Already-archived videos are detected **before** downloading by video ID; identical local files are caught via SHA-256 (1 MiB streaming), and moved files have their paths updated automatically (with safeguards for unmounted removable drives).
- **Quick actions & active filter flow** – One-click watched toggle directly on cards and list rows, clickable channel names and tag pills to filter immediately, **active filter chips** visible even when the filter bar is collapsed (clearing chips keeps the active section or playlist), subtle **toast notifications**, and **folder drag-and-drop import**. When playback starts successfully in the system player, the video is marked as watched automatically and removed from *Unwatched*.
- **Multi-select & bulk actions** – Mark videos with `Ctrl`/`Shift` clicks or via selection mode (`Ctrl+Shift+A`) in card and list views. The bulk bar shows the selected count, selects all matches (`Ctrl+A`), and lets you rate, change watched status, add tags, add to or remove from playlists, and delete in one step. `Esc` exits selection mode, even while search has focus; changing filters or search safely clears the selection.
- **Accessible keyboard navigation** – All custom buttons, cards, list rows, chips, playlist actions, and dialog controls can be focused with `Tab`, activated with `Enter`/`Space`, and include a visible focus ring plus `Accessible` metadata for screen readers. Playlist actions are also revealed on keyboard focus.
- **Real video thumbnails with XDG cache** – Picks up `yt-dlp` sidecar images (`.webp`, `.jpg`, `.jpeg`, `.png`) or optionally extracts a preview frame with `ffmpeg`, scales asynchronously to max 480×270 JPEG, and writes atomically to the cache. Inspect cache usage and clear it in one click from **Settings** (`Ctrl+,`).
- **Fast search & filtering** – SQLite FTS5 full-text search (diacritic-insensitive, prefix matching, `#tag` syntax) with debounce and `Esc` reset, plus an animated collapsible filter panel with active-count badge (channel, tags with AND/OR, duration, resolution, watched status, rating including *Unrated*, and import date). Sidebar views and the filter panel share one filter state: clicking a sidebar view resets conflicting status or rating filters; conversely, choosing a conflicting status or rating filter manually clears the sidebar view.
- **Tags & playlists** – Unicode/NFC-normalized tags with a global tag manager (rename/merge, delete, custom color picker) plus 6 color presets and autocomplete in the detail dialog; post-import channel tag suggestions; local, reorderable playlists with live item counts.
- **Detail dialog, statistics & helpers** – 16:9 preview banner with **previous/next browsing** (`‹`/`›`, `←`/`→`), **playlist picker**, clickable channel name, 5-star rating, watched toggle, metadata tiles, copy path, reveal in file manager, optional **open source link in browser**, and playback in your system player. Includes a statistics dialog (KPI cards, top channels, clickable tag cloud, 12-month timeline), **Settings** (`Ctrl+,`), and a **Keyboard Shortcuts** dialog (`F1`).
- **Atomic export** – Safely exports the current filtered view via `QSaveFile` to **M3U**, **M3U8**, **JSON**, or **CSV** (RFC 4180 with formula-injection protection).

---

## Screenshots

> **Note:** The screenshots show Filmspind 0.6.0 with a demo library of fictional entries.

| List View | Video Detail Dialog |
| :---: | :---: |
| ![Compact list view with resolution, file size, tags, and rating](docs/screenshot-list.png) | ![Video detail dialog with 16:9 banner, browsing, and metadata](docs/screenshot-detail.png) |

| YouTube Downloads & Queue | Statistics & Charts |
| :---: | :---: |
| ![Download dialog with URL input, quality presets, target playlist, and queue](docs/screenshot-downloads.png) | ![Statistics dialog with KPI cards, channels, tag cloud, and timeline](docs/screenshot-stats.png) |

| Settings & yt-dlp | About Dialog |
| :---: | :---: |
| ![Settings dialog for view mode, card density, downloads, yt-dlp updater, and thumbnail cache](docs/screenshot-settings.png) | ![About dialog with version, author, license, and feature list](docs/screenshot-about.png) |

---

## Keyboard Shortcuts

| Shortcut | Action |
| :--- | :--- |
| `Ctrl+F` | Focus the search field |
| `Ctrl+I` | Import a video folder |
| `Ctrl+D` | Open YouTube Downloads |
| `Ctrl+B` | Collapse or expand the sidebar |
| `Ctrl+G` / `Ctrl+L` | Switch between grid and list view |
| `Ctrl+Shift+A` | Toggle selection mode |
| `Ctrl+A` | Select all matches (starts selection mode) |
| `Ctrl+1` / `2` / `3` | Jump to *All Videos* / *Unwatched* / *Top Rated* |
| `Ctrl+,` | Open Settings |
| `F1` | Open Keyboard Shortcuts |
| `Esc` | Clear search, close the filter bar, or exit selection mode (also while search has focus) |
| `Arrow keys` | Navigate grid, list, or detail dialog (`←`/`→`) |
| `Tab` | Move focus to the next control |
| `Enter` / `Space` | Open the video's detail dialog or toggle selection in selection mode |
| `Ctrl` / `Shift` + click | Select a video or mark a range |
| `Ctrl+Q` | Quit the application |

---

## Storage Locations (XDG)

Filmspind adheres to the XDG Base Directory Specification and never modifies your existing video files:

| Purpose | Default Path |
| :--- | :--- |
| SQLite library | `$XDG_DATA_HOME/Filmspind/library.db` (default: `~/.local/share/Filmspind/library.db`) |
| Optional user-managed `yt-dlp` | `$XDG_DATA_HOME/Filmspind/bin/yt-dlp` (default: `~/.local/share/Filmspind/bin/yt-dlp`) |
| Configuration (window, view, density, downloads) | `$XDG_CONFIG_HOME/Filmspind/filmspind.ini` (default: `~/.config/Filmspind/filmspind.ini`) |
| Thumbnail cache | `$XDG_CACHE_HOME/Filmspind/thumbs/` (default: `~/.cache/Filmspind/thumbs/`) |
| Default download directory (configurable) | `~/Videos/Filmspind` (`QStandardPaths::MoviesLocation`) |

---

## Requirements

### Runtime
- Linux (Wayland or X11)
- Qt 6.8+ (`Core`, `Gui`, `Network`, `Widgets`, `Charts`, `Quick`, `QuickControls2`, `QuickDialogs2`, `Qml`, `Sql`, `Svg` for icons, optional `ImageFormats` for `.webp` thumbnails)
- `ffprobe` (from `ffmpeg`) for importing videos
- Optional for thumbnails & 1080p+ merges: `ffmpeg`
- Optional for the built-in downloader: `yt-dlp` (with `python3 >= 3.11` for the official zipimport executable; can also be installed directly via the in-app button) plus a JavaScript runtime for full YouTube format support (`deno` recommended, or `node` / `quickjs`)

### Build
- C++23 compiler (GCC 14+ or Clang 17+)
- CMake 3.28+ and Ninja
- Optional for tests: Catch2 v3, `Qt6::Test`, and `Qt6::QuickTest`
- Optional for formatting: `clang-format`

---

## Building & Testing

### Clone the repository

```sh
git clone https://github.com/rhodenhenning-commits/filmspind.git
cd filmspind
```

### Using CMake Presets (recommended)

```sh
# Release build (tests are disabled by default in the preset)
cmake --preset release
cmake --build --preset release

# Launch
./build-release/filmspind
```

### Debug Build, Tests & Linting

```sh
cmake --preset ci
cmake --build --preset ci
cmake --build --preset ci --target filmspind_core_qmllint
ctest --preset ci --output-on-failure --no-tests=error
```

All targets build with `-Wall -Wextra -Wpedantic`. Release builds additionally enable compiler hardening (`-fstack-protector-strong`, `-fstack-clash-protection`, `-ftrivial-auto-var-init=zero`, `_FORTIFY_SOURCE=3`).

### Installing

```sh
cmake --install build-release --prefix /usr/local
```

This installs the `filmspind` binary, `.desktop` entry, AppStream metadata (`metainfo.xml`), and SVG/PNG icons.

---

## Packaging

### Flatpak

The manifest at `packaging/io.github.filmspind.Filmspind.yml` targets `org.kde.Platform` / `org.kde.Sdk` **6.11** (which provides Python 3, `ffprobe`, and `ffmpeg`), enables `--share=network` (strictly for user-initiated downloads and `yt-dlp` updates), and bundles pinned, SHA-256-verified releases of **`yt-dlp` (`2026.12.12`)** and **`deno` (`v2.9.9`)** under `/app/bin`. Future `yt-dlp` updates can be downloaded directly into the writable user data directory using the in-app update button.

```sh
flatpak-builder --user --install --force-clean build-flatpak packaging/io.github.filmspind.Filmspind.yml
flatpak run io.github.filmspind.Filmspind
```

### AppImage

```sh
./packaging/appimage.sh
```

Requires `cmake`, `ninja`, `linuxdeploy`, and `linuxdeploy-plugin-qt` in `PATH`. Set `BUNDLE_FFPROBE=0` to skip bundling `ffprobe`; set `BUNDLE_YTDLP=1` to also copy `yt-dlp` from `PATH` into `usr/bin/yt-dlp` (verified to be a standalone zipapp or ELF binary rather than a distro wrapper script). Temporary build directories (`build-appimage`, `AppDir`) are cleaned up automatically on exit (set `CLEAN_BUILD=0` to keep them).

---

## Project Layout

```text
filmspind/
├── src/
│   ├── main.cpp             # Entry point, QSettings persistence, smoke test
│   ├── media.{hpp,cpp}      # SHA-256, ffprobe, yt-dlp .info.json and FTS query
│   ├── export.cpp           # M3U/M3U8, JSON and CSV serialization
│   ├── database.{hpp,cpp}   # SQLite layer, FTS5 and queries
│   ├── database_schema.cpp  # Schema validation and migrations (v0→v1→v2→v3)
│   ├── importer.{hpp,cpp}   # Async recursive importer (std::jthread, batching)
│   ├── thumbnails.{hpp,cpp} # Async XDG thumbnail cache (sidecars / ffmpeg)
│   ├── library.{hpp,cpp}    # QAbstractListModel and application facade
│   ├── library_desktop.cpp  # Export, desktop actions and thumbnail-cache access
│   ├── downloader.{hpp,cpp} # yt-dlp queue and process control
│   ├── downloader_update.cpp # Updater, redirect validation and SHA-256 installation
│   └── yt_dlp_util.{hpp,cpp} # URL, format, progress and checksum helpers
├── qml/                     # 37 QML components & singletons (incl. dialog sections) + icons/ui/ (48 SVG icons)
├── tests/                   # Catch2 unit tests (incl. offline downloader tests) & QuickTest
├── packaging/               # Icons (SVG/PNG), .desktop, AppStream XML, Flatpak, AppImage
├── .github/                 # CI workflow and issue/PR templates
├── docs/                    # Application screenshots
├── CONTRIBUTING.md          # Contribution guidelines
├── SECURITY.md              # Security reports
├── CHANGELOG.md             # Release history
└── LICENSE.md               # GNU GPL-3.0-or-later
```

---

## Author & License

- **Author & Developer:** Henning Rhoden (Henne)
- **GitHub:** [rhodenhenning-commits/filmspind](https://github.com/rhodenhenning-commits/filmspind)
- **Contributing & security:** [CONTRIBUTING.md](CONTRIBUTING.md) · [SECURITY.md](SECURITY.md)
- **License:** **GNU General Public License v3.0 or later** (`GPL-3.0-or-later`) — full license text in [LICENSE.md](LICENSE.md).
- Charts are powered by **QtCharts** under the GNU GPLv3; optional downloads and metadata rely on external tools (`yt-dlp`, `ffmpeg`/`ffprobe`, `deno`) under their respective licenses.
