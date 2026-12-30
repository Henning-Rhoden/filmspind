<p align="right"><a href="README.md">Deutsch</a> | <strong>English</strong></p>

<p align="center">
  <img src="packaging/io.github.filmspind.Filmspind.svg" alt="Filmspind logo" width="88" height="88">
</p>

<h1 align="center">Filmspind</h1>

<p align="center">
  <strong>Local media archive for downloaded videos on Linux.</strong><br>
  Fast, fully local, and without API keys – with an optional download queue powered by <code>yt-dlp</code>, built with C++23 and Qt 6 / QML.
</p>

<p align="center">
  <a href="CHANGELOG.en.md">Version 0.8.0</a> · <a href="LICENSE">License GPL-3.0-or-later</a> · Platform Linux · Qt 6.8+
</p>

<p align="center">
  <a href="https://github.com/Henning-Rhoden/filmspind/releases/latest">Download</a>
  · <a href="https://github.com/Henning-Rhoden/filmspind">GitHub repository</a>
  · <a href="https://github.com/Henning-Rhoden/filmspind/issues">Issues</a>
  · <a href="CONTRIBUTING.en.md">Contributing</a>
  · <a href="CHANGELOG.en.md">Changelog</a>
</p>

---

## Contents

- [Overview](#overview)
- [Quick Start](#quick-start)
- [Features](#features)
- [Screenshots](#screenshots)
- [Keyboard Shortcuts](#keyboard-shortcuts)
- [Storage Locations (XDG)](#storage-locations-xdg)
- [Requirements](#requirements)
- [Development](#development)
- [Project Layout](#project-layout)
- [Author and License](#author-and-license)

---

## Overview

Filmspind indexes locally stored video files (for example from `yt-dlp`) in a compact SQLite database with full-text search, flexible filters, colored tags, local playlists, ratings, statistics, and cached thumbnails. It also includes an **optional background download queue** for authorized single YouTube videos via `yt-dlp`, complete with pre-download duplicate detection and a built-in `yt-dlp` updater.

Unless you start a download or update, Filmspind stays completely offline. Removing a video from the library never deletes the underlying file from disk.

> **Note:** The UI can be switched between German and English in Settings. The system locale selects the default. All dialogs, tooltips, empty states, error messages, and C++ status messages follow this setting via `L10n` and `AppI18n`; Qt standard dialogs are also reloaded when the language changes.

---

## Quick Start

1. **Download:** The [release page](https://github.com/Henning-Rhoden/filmspind/releases/latest) has an AppImage, a Linux binary, and a Flatpak bundle. The AppImage includes Qt and `ffprobe`; the Flatpak bundle needs `org.kde.Platform//6.11` from Flathub.
2. **Or build it yourself:** Check the [requirements](#requirements) (Linux, Qt 6.8+, and `ffprobe`), clone the repository, and start a release build:

   ```sh
   git clone https://github.com/Henning-Rhoden/filmspind.git
   cd filmspind
   cmake --preset release
   cmake --build --preset release
   ./build-release/filmspind
   ```

3. Import a video folder via dialog (`Ctrl+I`) or drag and drop.
4. Optional: install or update `yt-dlp` in the download dialog (`Ctrl+D`) and download single videos.

Build, test, and packaging commands are listed in [Development](#development).

---

## Features

### Library & Import

- **Recursive folder import:** via dialog or drag and drop, with batched commits, progress reporting, and cancellation. Symlink loops are avoided.
- **Metadata:** loaded from `yt-dlp` `.info.json` sidecars and `ffprobe`, including YouTube `video_id` and `source_url`.
- **Duplicate detection:** existing videos are detected before downloading by video ID; identical local files are caught via SHA-256 (1 MiB streaming).
- **Moved files & removable drives:** moved files have their paths updated automatically; unmounted removable drives are handled safely.
- **Original files stay intact:** removing a video from the library never deletes the file from disk.
- **Detect missing files:** *Check files* in the sidebar compares the library with the filesystem; missing files get a warning badge on cards, list rows, and in the detail dialog, and can be filtered via *File status*. A failed playback attempt marks the file as missing immediately.
- **Undo removal:** After removing one or more videos, a toast offers **Undo** (9 s); alternatively `Ctrl+Z` restores the removed entries including rating, tags, colors, playlist positions, and file status.

### Search, Filters & View

- **Full-text search:** SQLite FTS5, diacritic-insensitive, prefix matching, and `#tag` syntax, with debounce and `Esc` reset.
- **Filter panel:** animated with an active-count badge for channel, tags (AND/OR), duration, resolution, watched status, file status, rating including *Unrated*, and import date.
- **Active filter chips:** stay visible even when the filter panel is collapsed. Clearing them keeps the active section or playlist.
- **Synchronized filter state:** sidebar views and the filter panel share one state. A sidebar view resets conflicting status or rating filters; conversely, a manual filter clears a conflicting sidebar view.
- **Views:** 16:9 card grid with `S` / `M` / `L` density control and list view (`Ctrl+G` / `Ctrl+L`), persisted automatically.
- **Sidebar & design:** collapsible sidebar (`Ctrl+B`) with live counts for *All Videos*, *Unwatched*, *Top Rated*, every playlist, and *Check files*; dark studio look with consistent dialogs, menus, dropdowns, scrollbars, and subtle toasts.
- **Quick actions:** toggle watched status directly on cards and list rows, click channel names or tag pills to filter immediately. When playback starts successfully in the system player, the video is marked as watched automatically and removed from *Unwatched*.

### Tags, Playlists & Multi-Select

- **Tags:** Unicode/NFC-normalized, with a global manager (rename including merge, delete, color picker), 6 color presets, and autocomplete in the detail dialog.
- **Channel suggestions:** shown directly after import.
- **Playlists:** local, reorderable, and with live item counts.
- **Multi-select:** mark videos with `Ctrl`/`Shift` clicks or selection mode (`Ctrl+Shift+A`) in card and list views.
- **Bulk bar:** shows the selected count, selects all matches (`Ctrl+A`), and lets you rate, change watched status, add tags, add to or remove from playlists, and delete in one step.
- **Safe exit:** `Esc` exits selection mode, even while search has focus. Changing filters or search clears the selection.

### Playback, Statistics & Export

- **Detail dialog:** 16:9 preview banner with previous/next browsing (`‹`/`›`, `←`/`→`), playlist picker, clickable channel name, 5-star rating, watched status, metadata tiles, copy path, reveal in file manager, optional source link in browser, and playback in the system player.
- **Thumbnails:** reads `yt-dlp` sidecar images (`.webp`, `.jpg`, `.jpeg`, `.png`) or optionally extracts a frame with `ffmpeg`; scales asynchronously to max 480×270 JPEG and writes atomically to the XDG cache. Cache usage is shown in Settings (`Ctrl+,`) and can be cleared in one click.
- **Statistics:** KPI cards, top channels, clickable tag cloud, and 12-month timeline (QtCharts).
- **Atomic export:** via `QSaveFile` to M3U, M3U8, JSON, or CSV (RFC 4180 with formula-injection protection). Always exports the entire filtered view, not only the loaded page.
- **Helpers:** Settings (`Ctrl+,`) and Keyboard Shortcuts (`F1`).

### Downloads & yt-dlp

- **Single-video downloads:** dialog `Ctrl+D` for `youtube.com` / `youtu.be` with `--no-playlist`, strict `https://` validation, and invocation without a shell (`--` as URL boundary). Right-clicking the URL field opens a menu to paste copied links.
- **Queue:** runs sequentially in the background, with a live sidebar badge and clickable progress indicator in the status bar. The live progress card shows percentage, status, speed, and an animated bar.
- **Options:** 5 quality presets (*Best*, *1080p*, *720p*, *480p*, *MP4-compatible*), configurable target folder, optional target playlist, `.info.json` and thumbnail sidecars, and direct single-file import.
- **Hybrid updater:** shows version, source, `ffmpeg`, and JS runtime status (`deno` / `node` / `quickjs`) in *Downloads* and *Settings*. For a writable binary, **Update** runs `yt-dlp --update`; for read-only installs (such as Flatpak `/app/bin` or distro packages), the latest official release is downloaded with SHA-256 verification to `$XDG_DATA_HOME/Filmspind/bin/yt-dlp` (including Reset).
- **Authorized content only:** intended for your own, openly licensed, or otherwise authorized downloads.
- **Privacy:** no network requests occur unless a download or update is started.

### Languages & Accessibility

- **German / English:** switch in Settings, system locale default, QSettings persistence. All dialogs, tooltips, empty states, error messages, and C++ status messages follow via `L10n` / `AppI18n`; Qt standard dialogs are reloaded when the language changes.
- **Keyboard navigation:** All custom buttons, cards, list rows, chips, playlist actions, and dialog controls can be focused with `Tab`, activated with `Enter`/`Space`, and include a visible focus ring. Playlist actions are also revealed on keyboard focus.
- **Screen readers:** controls provide `Accessible` metadata; cards and list rows report `checkable` and `checked` in selection mode.

<details>
<summary><strong>Technical details</strong></summary>

- **Pagination & model:** the library loads 100 matches per page. The page and total match count come from one database query; the header counter always shows all matches. Additional indexes for watched status and rating support large libraries. Detail navigation, position indicator, and playlist reordering use the total match count; at the edge of the loaded page, the next page is loaded first. A hash index keeps actions such as `indexOfVideo` fast.
- **Database errors:** write actions report unknown IDs as errors instead of claiming success. Read helpers return database errors instead of silently showing empty lists, colors, or tags.
- **Playlist order:** when reordering, Filmspind normally swaps only two positions instead of rewriting every entry.
- **Export:** always covers all filtered matches, not only the loaded page.
- **File status & undo:** schema v4 stores the missing status with an index. Before removal, `Library` saves an in-memory snapshot and restores it transactionally with the original IDs; moved files automatically clear the missing status.

</details>

---

## Screenshots

> **Note:** The screenshots show Filmspind 0.8.0 with a demo library of fictional entries.

<p align="center">
  <a href="docs/screenshot-main.en.png"><img src="docs/screenshot-main.en.png" alt="Filmspind main view with sidebar and 16:9 card grid" width="860"></a>
</p>

<p align="center"><em>Main view with sidebar and 16:9 card grid</em></p>

---

<p align="center">
  <a href="docs/screenshot-list.en.png"><img src="docs/screenshot-list.en.png" alt="Compact list view with resolution, file size, tags, and rating" width="860"></a>
</p>

<p align="center"><em>List view with resolution, file size, tags, and rating</em></p>

---

<p align="center">
  <a href="docs/screenshot-detail.en.png"><img src="docs/screenshot-detail.en.png" alt="Video detail dialog with 16:9 banner, browsing, and metadata" width="860"></a>
</p>

<p align="center"><em>Video detail dialog with banner, navigation, and metadata</em></p>

---

<p align="center">
  <a href="docs/screenshot-downloads.en.png"><img src="docs/screenshot-downloads.en.png" alt="Download dialog with URL input, quality presets, target playlist, and queue" width="860"></a>
</p>

<p align="center"><em>Download dialog with URL input, quality presets, target playlist, and queue</em></p>

---

<p align="center">
  <a href="docs/screenshot-stats.en.png"><img src="docs/screenshot-stats.en.png" alt="Statistics dialog with KPI cards, channels, tag cloud, and timeline" width="860"></a>
</p>

<p align="center"><em>Statistics with key numbers, channels, tag cloud, and timeline</em></p>

---

<p align="center">
  <a href="docs/screenshot-settings.en.png"><img src="docs/screenshot-settings.en.png" alt="Settings dialog for view mode, card density, downloads, yt-dlp updater, and thumbnail cache" width="860"></a>
</p>

<p align="center"><em>Settings for view, downloads, yt-dlp update, and thumbnail cache</em></p>

---

<p align="center">
  <a href="docs/screenshot-about.en.png"><img src="docs/screenshot-about.en.png" alt="About dialog with version, author, license, and feature list" width="860"></a>
</p>

<p align="center"><em>About dialog with version, author, license, and features</em></p>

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
| `Ctrl+Z` | Undo the last removal from the library |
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

Filmspind follows the XDG Base Directory Specification and never modifies your existing video files:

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
- `ffprobe` (from `ffmpeg`) for video import
- Optional for thumbnails and 1080p+ merges: `ffmpeg`
- Optional for the built-in downloader: `yt-dlp` (with `python3 >= 3.11` for the official zipimport binary; can also be installed directly in the app) plus a JavaScript runtime for full YouTube format support (`deno` recommended, or `node` / `quickjs`)

### Build

- C++23 compiler (GCC 14+ or Clang 17+)
- CMake 3.28+ and Ninja
- Optional for tests: Catch2 v3, `Qt6::Test`, and `Qt6::QuickTest`
- Optional for formatting: `clang-format`

### Install Dependencies

Filmspind needs Qt 6.8 or newer. Debian 13+, Ubuntu 25.04+, Fedora 41+, and Arch Linux fit. Older systems ship an older Qt version. On those systems, install Qt 6.8+ with the Qt Online Installer or use a newer system.

Debian 13+ and Ubuntu 25.04+:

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

`catch2` and `clang-format` are optional. Without them, only the tests and the formatting check are missing.

---

## Development

### Clone the Repository

```sh
git clone https://github.com/Henning-Rhoden/filmspind.git
cd filmspind
```

### Release Build & Launch

```sh
cmake --preset release
cmake --build --preset release

# Launch the application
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
<summary><strong>Compiler and hardening flags</strong></summary>

All targets build with `-Wall -Wextra -Wpedantic`. Release builds additionally enable compiler hardening (`-fstack-protector-strong`, `-fstack-clash-protection`, `-ftrivial-auto-var-init=zero`, `_FORTIFY_SOURCE=3`).

</details>

### Installation

```sh
cmake --install build-release --prefix /usr/local
```

This installs the `filmspind` executable, the `.desktop` launcher, AppStream metadata (`metainfo.xml`), and the SVG and PNG icons.

### Packaging

#### Flatpak

The ready-made Flatpak bundle is on the [release page](https://github.com/Henning-Rhoden/filmspind/releases/latest). It needs `org.kde.Platform//6.11` from Flathub and installs like this:

```sh
flatpak install --user ./Filmspind-0.8.0-x86_64.flatpak
flatpak run io.github.filmspind.Filmspind
```

The manifest at `packaging/io.github.filmspind.Filmspind.yml` targets `org.kde.Platform` / `org.kde.Sdk` **6.11** (which provides Python 3, `ffprobe`, and `ffmpeg`), enables `--share=network` (strictly for user-initiated downloads and `yt-dlp` updates), and bundles pinned, SHA-256-verified releases of `yt-dlp` (`2026.12.12`) and `deno` (`v2.9.9`) under `/app/bin`. Future `yt-dlp` updates can be downloaded directly into the writable user data directory using the in-app update button.

```sh
flatpak-builder --user --install --force-clean build-flatpak packaging/io.github.filmspind.Filmspind.yml
flatpak run io.github.filmspind.Filmspind
```

#### AppImage

```sh
./packaging/appimage.sh
```

Requires `cmake`, `ninja`, `linuxdeploy`, and `linuxdeploy-plugin-qt` in `PATH`. Set `BUNDLE_FFPROBE=0` to skip bundling `ffprobe`; set `BUNDLE_YTDLP=1` to also copy `yt-dlp` from `PATH` into `usr/bin/yt-dlp` (verified as a standalone zipapp or ELF binary, not a distro wrapper script). Temporary build directories (`build-appimage`, `AppDir`) are cleaned up automatically on exit (set `CLEAN_BUILD=0` to keep them).

### Contributing

- [CONTRIBUTING.en.md](CONTRIBUTING.en.md) – contribution guidelines and development conventions
- [SECURITY.en.md](SECURITY.en.md) – security reports
- [CHANGELOG.en.md](CHANGELOG.en.md) – release history
- [CODE_OF_CONDUCT.en.md](CODE_OF_CONDUCT.en.md) – code of conduct

---

## Project Layout

```text
filmspind/
├── src/
│   ├── main.cpp             # Entry point, QSettings persistence, smoke test
│   ├── media.{hpp,cpp}      # SHA-256, ffprobe, yt-dlp .info.json and FTS query
│   ├── export.cpp           # M3U/M3U8, JSON and CSV serialization
│   ├── database.{hpp,cpp}   # SQLite layer, FTS5 and queries
│   ├── database_schema.cpp  # Schema validation and migrations (v0→v1→v2→v3→v4)
│   ├── importer.{hpp,cpp}   # Async recursive importer (std::jthread, batching)
│   ├── thumbnails.{hpp,cpp} # Async XDG thumbnail cache (sidecars / ffmpeg)
│   ├── library.{hpp,cpp}    # QAbstractListModel (QML_ELEMENT) and application facade
│   ├── library_desktop.cpp  # Export, desktop actions and thumbnail-cache access
│   ├── downloader.{hpp,cpp} # yt-dlp queue and process control
│   ├── downloader_update.cpp # Updater, redirect validation and SHA-256 installation
│   └── yt_dlp_util.{hpp,cpp} # URL, format, progress and checksum helpers
├── qml/                     # 37 QML components & singletons (incl. dialog sections) + icons/ui/ (48 SVG icons)
├── tests/                   # Catch2 unit tests (incl. offline downloader tests) & QuickTest
├── packaging/               # Icons (SVG/PNG), .desktop, AppStream XML, Flatpak, AppImage
├── .github/                 # CI workflow and issue/PR templates
├── docs/                    # Application screenshots
├── CONTRIBUTING.md          # Contribution guidelines (German)
├── CONTRIBUTING.en.md       # Contribution guidelines (English)
├── SECURITY.md              # Security reports (German)
├── SECURITY.en.md           # Security reports (English)
├── CHANGELOG.md             # Release history (German)
├── CHANGELOG.en.md          # Release history (English)
├── CODE_OF_CONDUCT.md       # Code of conduct (German)
├── CODE_OF_CONDUCT.en.md    # Code of conduct (English)
├── LICENSE                  # GNU GPL-3.0-or-later (unmodified license text)
└── NOTICE.md                # Copyright, SPDX and Qt notices
```

---

## Author and License

- **Author & developer:** Henning Rhoden (Henne)
- **GitHub:** [Henning-Rhoden/filmspind](https://github.com/Henning-Rhoden/filmspind)
- **Contributing & security:** [CONTRIBUTING.en.md](CONTRIBUTING.en.md) · [SECURITY.en.md](SECURITY.en.md)
- **License:** **GNU General Public License v3.0 or later** (`GPL-3.0-or-later`) – full license text in [LICENSE](LICENSE).
- Charts use **QtCharts** under the GNU GPLv3; optional downloads and metadata use external tools (`yt-dlp`, `ffmpeg`/`ffprobe`, `deno`) under their respective licenses.
