# Changelog

All notable changes to **Filmspind** are documented in this file.
The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.1.0/) and follows [Semantic Versioning](https://semver.org/).

## [0.8.0]

### Added
- **Manage missing files:** A new manual *Check files* action in the sidebar checks all library paths against the filesystem. Missing files get a warning badge on cards, list rows, and in the detail dialog, can be filtered via the new *File status* filter (Any / Available / Missing), and are marked missing immediately after a failed playback attempt. Successful opening and moved files clear the status; unmounted removable drives are not falsely marked missing.
- **Undo removal:** Before removing one or more videos, `Library` stores an in-memory snapshot and shows a toast with **Undo** (9 s). `Ctrl+Z` restores the last removal including original IDs, rating, watched status, tags, tag colors, playlist positions, and file status. A new removal replaces the previous snapshot.
- **Database schema v4:** New column `videos.file_missing` with index, including a transactional migration from v3 and a repair path. `Database::videoPaths()`, `setFileMissing()`, `snapshotForDelete()`, and `restoreDeleteSnapshot()` encapsulate status maintenance and restoration; `VideoFilter.missing` filters available or missing files.
- **Interface:** *File status* filter in the filter bar with active chip, sidebar entry *Check files*, status message after checking, action button and keyboard support in the toast, `Ctrl+Z` shortcut, and an entry in the keyboard shortcut overview.

### Fixed
- **README note about the AppImage:** The AppImage bundles Qt and `ffprobe` by default; the contradictory wording in `README.md` and `README.en.md` is corrected.

### Tests
- Database tests for file status, missing filter, status reset on file moves, and delete snapshot/restore including tags, colors, playlist positions, and FTS.
- Library tests for *Check files*, status transitions during playback (missing and successful), missing filter, and single/bulk undo with `undoAvailable`.
- QML tests extended for the file status filter and its chips; i18n dictionary extended with the new C++ messages.

### Documentation & Metadata
- Version bumped to `0.8.0`; `README.md`, `README.en.md`, AppStream metadata, security policy, bug report template, and this changelog updated.

## [0.7.0]

### Added
- **Multi-select & bulk actions:** Videos can be marked in card and list view with `Ctrl`/`Shift` click or through selection mode. The bulk bar shows the count, selects all filtered matches, and applies rating, watched status, adding a tag, adding to or removing from a playlist, and deletion in bulk. `Esc` exits selection mode; changing filters or the search clears the selection.
- **Batch database actions:** New transactional methods `Database::setRating(ids, ...)`, `setWatched(ids, ...)`, `addTag(ids, ...)`, `addToPlaylist(playlist, ids)`, `removeFromPlaylist(playlist, ids)`, and `deleteVideos(ids)` update multiple videos atomically and report missing IDs as errors.
- **Selection in the model:** `Library` holds the selection state (`selectionCount`, `selected` role, `isSelected`, `toggleSelected`, `setRangeSelected`, `selectAll`, `clearSelection`) and provides bulk APIs with status messages in German and English.
- **Accessible controls:** Cards and list rows report `checkable`/`checked` to screen readers in selection mode; the bulk bar and menus are keyboard accessible, and the watched and rating menus as well as the tag dialog are bilingual. New shortcuts: `Ctrl+Shift+A` toggles selection mode, `Ctrl+A` selects all matches, and `Esc` exits selection mode even when the search field is active.
- **QML tests:** Automated tests for the selection button in the TopBar, selection clicks on cards/list rows (including Ctrl-click), the bulk bar with rating, menu, tag and delete dialogs, and closing with Esc.

### Tests
- Database test for transactional batch actions, including rollback for unknown IDs.
- Library test for selection, range selection, filter reset, "Select all", and all bulk actions.
- i18n dictionary extended with the new status and error messages.

### Documentation & Metadata
- Version bumped to `0.7.0`; `README.md`, `README.en.md`, About dialog, AppStream metadata, bug report template, and this changelog updated.

## [0.6.4]

### Fixed
- **Pagination during detail navigation and playlist order:** `VideoDetailDialog`, `VideoDetailBanner`, and `VideoContextMenu` now receive `matchedCount` instead of `visibleCount`. This makes next/previous work at the edge of loaded pages, shows the total number of matches in the position indicator, and keeps "Move down" active up to the last match. When moving at the edge of a loaded page, `Library::move()` first loads the next page.
- **Translate Qt standard dialogs:** `AppI18n::installQtTranslations()` loads `qtbase`, `qtdeclarative`, `qtquickcontrols2`, and `qtquickdialogs2` and replaces the translators when the language changes. `Main.qml` and `Library::setUiLanguage()` therefore also affect Qt standard dialogs at runtime.
- **No longer swallowing database errors:** `Database::setRating()`, `setWatched()`, `deleteVideo()`, and `removeFromPlaylist()` check `numRowsAffected()` and report unknown IDs as errors. `loadColors()`, `existingTagKeys()`, `knownPaths()`, `knownHashes()`, `titleByVideoId()`, and `idByHash()` return errors as `std::expected`; the library displays them instead of silently using empty data.
- **Playlist order without a full update:** `Database::moveInPlaylist()` normally only swaps the positions of the two affected entries. Only when old positions are equal is the list fully renumbered once.

### Tests
- Database tests check errors for unknown video IDs and for closed read handles.
- The library test checks moving at the page edge with loading more, as well as unknown IDs for removal, rating, watched status, and deletion.
- The i18n test covers the new error messages in the dictionary.

### Documentation & Metadata
- Version bumped to `0.6.4`; `README.md`, `README.en.md`, About dialog, AppStream metadata, bug report template, and this changelog updated. The About dialog shows the version automatically from `appVersion`.

## [0.6.3]

### Changed / Improved
- **Unified filter state:** Sidebar view, quick view, and filter selection fields are now combined in `FilterBar.qml`; `Main.qml` no longer holds a duplicate `activeSection` state. Conflicting status or rating filters are synchronized automatically; resetting keeps the active view and playlist.
- **Bundled database queries:** `Database::queryVideos()` can return the total number of matches via `count(*) OVER()`. `Library::reload()` and `refillLoadedPage()` use this instead of running the same filter query again with `countVideos()`; the separate count remains only as a fallback for unloaded rows.
- **Schema v3 with filter indexes:** New indexes `idx_videos_watched_imported` and `idx_videos_rating_imported` on `videos(watched, imported DESC)` and `videos(rating, imported DESC)`; transactional migration `v2 → v3` (also `v1 → v2 → v3` and fresh databases), `PRAGMA user_version = 3`, required-object check extended.
- **Header counter:** The counter in the header now shows `matchedCount` (all matches) instead of `visibleCount` (only loaded pages).

### Tests
- New QML tests check that `selectSection()` and `selectPlaylist()` reset conflicting selection fields, manual conflicting filters reset the sidebar to "All videos", non-conflicting ratings keep the view, and `resetFiltersOnly()` keeps the active view or playlist.
- The database pagination test checks the total from `queryVideos(..., &totalCount)`, including an empty result set; a new migration test checks `v2 → v3` with both indexes.
- Build, `filmspind_core_qmllint`, `ctest --no-tests=error` (6/6), release build, and `clang-format --dry-run --Werror` passed.

### Documentation & Metadata
- Version bumped to `0.6.3`; `README.md`, `README.en.md`, About dialog, AppStream metadata, bug report template, and this changelog updated. The About dialog shows the version automatically from `appVersion`.

## [0.6.2]

### Added
- **Automatically mark as watched on play:** When playback starts successfully in the system player from a card, list row, detail dialog, or context menu, Filmspind marks the video as watched automatically. The sidebar counter and the "Unwatched" view update immediately. If opening fails or the video was already watched, nothing changes.
- **Right-click paste in the download popup:** The URL field in the YouTube download popup opens a small context menu with "Paste" on right-click (German/English, no icon). The item is active only when the clipboard contains text; clicking it inserts the link into the field.
- **Live progress card in the download popup:** During an active download, a separate status card appears above the queue with an icon, current status (percent, speed, ETA), a large percentage, and an animated gradient bar; when progress is unknown, a light segment slides through the bar. The card is visible only while `downloader.busy` is true, and the existing bars in the queue rows remain.

### Fixed
- **Sidebar views & filters:** Clicking a sidebar view (e.g. "Unwatched" or "Top rated") resets conflicting status or rating filters in the filter panel. Conversely, selecting a conflicting status or rating in the filter panel switches the sidebar to "All videos". Active view and displayed list therefore always match.
- **Export:** `Library::exportTo()` reports database errors as an error message and aborts instead of silently exporting only the loaded page.
- **Paged loading:** After deleting a video or removing it from a filtered playlist, the current page is refilled; `hasMore` is recalculated.
- **Fast row lookup:** `Main.qml` now uses the hash index `Library::indexOfVideo()` for `findRowById()` instead of a linear search across all rows.
- **Database schema validation:** `videoColumnExists()` and `hasRequiredSchemaObjects()` return errors instead of swallowing them; required objects are checked as a list instead of using the fixed number 15.

### Changed
- **Removed duplicate code:** Shared SQLite helpers are combined in `src/database_internal.hpp`; shared downloader process, error, and translation helpers are combined in `src/downloader_internal.hpp`.
- **QML indentation:** Cleaned up incorrectly indented sections in `VideoDetailBanner`, `VideoDetailTags`, `Settings*Section`, `DownloadToolSection`, and `DownloadQueueSection` after splitting the dialogs (whitespace only, no behavior change).
- **Test hooks:** `setManagedBinDir()` and `setUpdateFetcherForTest()` are now compiled only in test builds via `FILMSPIND_ENABLE_TEST_HOOKS` and are absent from the release binary.
- **Documentation & metadata:** Version bumped to `0.6.2`; `README.md`, `README.en.md`, `AGENTS.md`, AppStream metadata, bug report template, and this changelog updated. The About dialog shows the version automatically from `appVersion`.

### Tests
- New test checks that all `AppI18n::tr`, `trLib`, `trDl`, `trDownloader`, and `formatSqlError` texts from `src/*.cpp` are in the dictionary.
- New test for `batchInsert` with a swapped file at the same path.
- New tests for refilling the page after deletion/playlist removal and for the `exportTo` error case.
- New QML test checks right-click, menu, and paste in the download URL field as well as the progress card hidden while idle.
- New QML test checks that `resetQuickConflicts()` resets conflicting status and rating filters and keeps the sidebar quick view.
- New unit test checks that `play()` marks a video as watched after successful opening, does not update already watched entries again, and changes nothing when opening fails.

## [0.6.1] - 2026-12-16

### Fixed
- **QML placeholders & localization:** Replaced `.arg(...)` in `AppDialogs`, `SuggestionsDialog`, and `VideoDetailDialog` with safe `.replace("%1", …)` calls; added missing German texts (`Datei nicht lesbar: `, `YouTube-Video [%1]`), removed the duplicate `Import cancelled` entry, and localized "Default cards" via `L10n.normalCards`. The card density tooltip and temporary download title now also follow the UI language.
- **Startup & Qt translations:** The saved UI language is read before loading Qt translations; Qt catalogs now match the actually selected language instead of always loading German.
- **Control characters & helper functions:** `stripAnsiAndControl()` now also removes other C0/C1 control characters; removed duplicate `<cstdio>` include in `yt_dlp_util.cpp`.
- **Secure update download:** The temporary `yt-dlp` update file remains open through the same file handle (no close/reopen gap).
- **Library & thumbnails:** `matchedCount` is updated via a database count after playlist removal and deletion — even when affected rows were not loaded yet. Deleting a video updates the thumbnail revision and emits `thumbnailsChanged`.
- **About dialog:** The X button now focuses the button element instead of the inner `MouseArea` when clicked.

### Changed / Improved
- **Accessible keyboard controls:** Custom buttons, filter chips, cards, list rows, search/view toggles, download pill, card density switch, tag chips, playlist actions, dialog controls, and toast close buttons can be focused with `Tab`, operated with `Enter`/`Space`, and have a visible focus ring plus `Accessible` roles, names, and actions. Playlist actions also become visible on keyboard focus.
- **Hardening:** All CMake targets use `-Wall -Wextra -Wpedantic`; release builds additionally enable `-fstack-protector-strong`, `-fstack-clash-protection`, `-ftrivial-auto-var-init=zero`, and `_FORTIFY_SOURCE=3`.
- **CI:** GitHub Actions (`actions/checkout`, `jurplel/install-qt-action`) are pinned to fixed commit SHAs.
- **Documentation & metadata:** Updated `README.md`, `README.en.md`, `Features.md`, `AboutDialog`, `ShortcutsDialog`, `CONTRIBUTING.md`, `AGENTS.md`, and AppStream metadata to version `0.6.1`; added `Tab` to the shortcut overview.

### Tests
- New regression tests in `tests/test_i18n.cpp` for the added translations and control-character cleanup.
- New test in `tests/test_library.cpp` for `matchedCount`, playlist removal, deleting unloaded videos, pagination, and thumbnail revision.
- Debug build, `filmspind_core_qmllint`, `ctest --no-tests=error` (6/6), release build with hardening flags, and `clang-format --dry-run --Werror` passed.

## [0.6.0]

### Added / Improved
- **Complete UI localization:** Remaining hardcoded German texts in database errors, library/export messages, downloader status and update messages, and in QML dialogs, tooltips, empty states, and counters are translated into German/English; new `L10n` and `AppI18n` keys fully cover error and status messages.
- **Scalable library model:** Paged loading (`pageSize = 100`, `matchedCount`, `hasMore`, `loadMore()`), real match counting via `countVideos()`, and an O(1) hash index for `indexOfVideo`; grid and list view automatically load the next page at the end of the list. Export still includes all filtered matches, not just the loaded page.
- **Split QML dialogs:** `SettingsDialog`, `VideoDetailDialog`, and `DownloadDialog` were split into focused sections/components (`Settings*Section`, `VideoDetailBanner`, `VideoDetailTags`, `DownloadToolSection`, `DownloadQueueSection`) without changing behavior; the QML module and build list were extended accordingly.
- **Central yt-dlp helper functions:** `stripAnsiAndControl()` and `formatPercent()` are combined in `yt_dlp_util` and shared by downloader and updater; the ANSI regex was fixed.
- **Icon set & app icon:** New multicolor SVG icon set (48 UI icons) bundled as a resource and `Icon.qml`/`Icons.qml` plus semantic mapping switched to the new icons (old fallbacks for symbols not included remain); new app icon in `packaging/` and in the sidebar branding.
- **Documentation & metadata:** Version synchronized to `0.6.0`; `README.md`, `README.en.md`, `Features.md`, `AGENTS.md`, About dialog, and AppStream metadata updated.

### Tests
- New regression tests for database pagination (`queryVideos` with `limit`/`offset`, `countVideos`), library pagination (`matchedCount`, `hasMore`, `loadMore`), localized `YtDlpUtil` helpers, and additional i18n keys.
- Build, `filmspind_core_qmllint`, and `ctest --no-tests=error` (6/6) passed in the build environment with Qt 6.8.2.

### Note
- The screenshots under `docs/` were retaken with Filmspind 0.6.0 and a temporary demo library of fictional entries.

## [0.5.3]

### Added / Improved
- Documentation completed: added missing `Features.md` and updated `AGENTS.md` to match the current project structure and actual feature set.
- Custom QML buttons can be operated with Tab/Enter/Space and have Accessible metadata.
- CSV export detects formula prefixes even after leading Unicode whitespace and format characters; regression tests cover these cases.
- Main dialog titles, About texts, and central tooltips follow the selected UI language.
- Large implementation areas split into more focused source files without changing the public API.

### Changed / Note
- Project version synchronized to `0.5.3` in CMake, README, and AppStream.
- Existing screenshots were not retaken due to the lack of a runnable Qt app; some still show version `0.5.1`. No screenshots were recreated or retouched.
- Build, CTest, and QML lint could not run in the build environment (Qt 6 missing).

## [0.5.2]

### Added
- **UI language German / English:** Switch in settings, persistence via `QSettings` (`uiLanguage`), system locale as default (German systems → DE, otherwise EN). New QML singleton `L10n` for bilingual UI strings.
- **Module `yt_dlp_util`:** Pure helper functions (URL parsing, quality labels, progress parsing, SHA-256 update installation) moved out of `downloader.cpp` — smaller translation units, same public API.

### Changed
- User-visible downloader status/error texts use `QCoreApplication::translate` with English source text (basis for further translations).
- About dialog, core sidebar labels, empty states, and card density tooltips are bilingual.
- **DownloadDialog, FilterBar, ActiveFilterBar, TopBar, and SettingsDialog** largely switched to `L10n` (status, queue, filter options, sorting, storage hints).
- Version, README, features, AppStream metadata, and screenshot references updated to `0.5.2`.

### Fixed / Robustness
- No functional regressions to the downloader API contract; unit tests continue to call `Downloader::…` (thin wrappers).

## [0.5.1]

### Fixed
- **Downloader & `yt-dlp` updater (`src/downloader.{hpp,cpp}`):**
  - Pass `--no-simulate` and `--no-quiet` in addition to `--print after_move:…` so status messages such as `[Merger]`/`[Fixup]` are not suppressed.
  - Switched regular expressions for video IDs, SHA-256 checksums, and release tags to `\A…\z` and read URL paths/`v` parameters with `QUrl::FullyEncoded` so appended `%0A` line breaks or percent encodings are reliably rejected (analogous to `\A…\z` in `src/media.cpp` and `src/database.cpp`).
  - `isAllowedUpdateUrl()` now rejects `.`/`..` segments, backslashes, and encoded `%2e`/`%2f`/`%5c` in GitHub paths and also checks the normalized path.
  - Update timeout and `cancelUpdate()` now cleanly terminate the entire process group including a short `waitForFinished()`, and stale `QProcess` signals are ignored via a generation counter.
  - `fetchBinary()` checks `flush()`/`error()` of the temporary file; `fetchReleaseTag()` clearly reports missing TLS/OpenSSL support before the request; `installVerifiedBinary()` (SHA-256 verification + `--version` check) now runs cancellably in a background `std::jthread` (cleanly stopped in `cancelUpdate()` and `stopAndWait()`).
  - `retryItem()` prevents duplicate active entries for the same `videoId`; `startNext()` rechecks the library, `titleForVideoId()`, and `ffprobe` before each start and iterates with a loop instead of recursion.
  - `m_ytDlpVersion` is cleared on path changes and failed `--version` starts and protected against stale process replies.
  - Output files from `FILMSPIND_FILE:` preserve leading/trailing spaces in the filename and are resolved via `QDir(targetDir).absoluteFilePath()`; `startProbeForActive()` uses `isLikelyUnmountedRemovable()`; `resetManagedYtDlp()` outputs a suitable message when no system version exists.
  - `setDownloadDirUrl()` accepts only local `file://` URLs; `parseProgressLine()` checks `std::isfinite()` for byte counters too; removed duplicate `queueChanged()` signals in `enqueue()`/`removeItem()`/`clearFinished()`.
- **Thumbnails, import, library & startup (`src/thumbnails.cpp`, `src/importer.{hpp,cpp}`, `src/library.cpp`, `src/main.cpp`):**
  - Broken or undecodable sidecar thumbnails (e.g. `.webp` without a plugin) now fall back to other sidecar files or `ffmpeg` instead of aborting; the `ffmpeg` start polls `stop_token`.
  - `isLikelyUnmountedRemovable()` also detects `/media/<user>/<drive>` (via a `QStorageInfo` mount comparison, without affecting `/media/<drive>` mounts) and is shared with `Downloader`; `Importer` skips broken symlinks/directories (`info.isFile()`).
  - `Library::importProbedMedia()` runs `addToPlaylist()` before a single `reload()`, reports failed playlist assignments in the status text, and returns the existing `videoId` (`Database::idByHash()`) for moved videos/duplicates. `Library::open()` clears the previous state on failed `mkpath()`; `Library::openSourceUrl()` limits URL length to 2048 characters.
  - `--smoke-test` no longer writes window geometry or settings on exit.
- **Interface (`qml/`):**
  - Channel tag suggestions (`onSuggest`) are merged when `SuggestionsDialog` is already open or buffered when a different modal dialog is open and shown only after it closes.
  - `onUpdateFinished` uses `updateStatusKind` and suppresses duplicate toasts while *Downloads* or *Settings* is open; `ToastOverlay` reduces `bottomMargin` when modals are open.
  - `DownloadDialog.qml`: `Qt.callLater(syncPlaylistIndex)`, IME preedit check and error border on the URL field, scrollbar width in the queue, `enabled: !updating` on the retry button, line wrapping instead of clipping for update status, narrower options bar below `460 px`, PlainText tooltips for truncated paths/details, and a clearer tooltip for *Load yt-dlp*.
  - `AppButton.qml` renders tooltips uniformly as `Text.PlainText`; `SettingsDialog.qml` allows the `yt-dlp` row to shrink and wraps update status; missing tooltips (`dlPill`, `VideoListRow` menu) and `maxWidth`/`maxHeight` defaults aligned.

### Changed
- **Cleanup:** Removed unused methods `Database::knownVideoIds()` and `Downloader::statusLabel(int)`; new theme token `Theme.warningSubtle` (`#2b2412`) replaces hardcoded colors in `DownloadDialog.qml`.
- **Packaging, CI & tests:**
  - `packaging/appimage.sh` now bundles the Qt `tls` plugin (`svg;imageformats;tls`) and, with `BUNDLE_YTDLP=1`, verifies that `yt-dlp` is a standalone zipapp or ELF binary (not a distro wrapper script).
  - Flatpak manifest ignores `build*` and `*.zip`; `.desktop` file adds `download;yt-dlp;`; `CMakeLists.txt` adds `qml_clean` and `unit_clean` fixtures; GitHub CI also runs `shellcheck` and YAML validation.
  - New regression tests for `%0A`/`..`/`inf`/`nan` inputs, `--no-simulate`/`--no-quiet`, duplicate `retryItem()` calls, broken sidecar thumbnails, `Library::importProbedMedia()`, `openSourceUrl()`, and `SuggestionsDialog` merge; `ro-bin` test guarded by `geteuid() != 0`.
  - `README.md`, `README.en.md`, `Features.md`, AppStream metadata, and screenshots updated to version `0.5.1`.

## [0.5.0]

### New
- **Integrated YouTube downloader with queue (`src/downloader.{hpp,cpp}`, `qml/DownloadDialog.qml`):**
  - New **YouTube Downloads** dialog (`Ctrl+D` and a separate sidebar button with a live counter for active entries). Downloads run sequentially in the background via external `yt-dlp` (`QProcess`, without a shell), so you can close the dialog and continue browsing, filtering, tagging, and editing playlists normally.
  - Clickable progress indicator in the status bar during active downloads (reopens the dialog) and toast notifications on completion.
  - Strict URL validation (`https://`, only `youtube.com` / `www.youtube.com` / `m.youtube.com` / `music.youtube.com` / `youtu.be`, no userinfo, standard port only), canonicalization to `https://www.youtube.com/watch?v=<id>`, `--no-playlist` (single videos only; pure playlist URLs are clearly rejected), `--` before the URL, no arbitrary user flags, and no cookie/DRM/paywall bypass.
  - Five quality presets (*Best quality*, *Full HD (1080p)*, *HD (720p)*, *SD (480p)*, *MP4-compatible*), configurable target folder (default: `~/Videos/Filmspind`, saved immediately via `QSettings`), and optional direct assignment to a local playlist.
  - Live progress (percentage, speed, ETA, title) via `--newline`, `--progress`, and `--progress-template`, automatic inclusion of `.info.json` and thumbnail sidecar, clean process group termination (`setpgid`/`killpg`) including the `ffmpeg` child process, path validation inside the target folder, and individual cancel, retry, remove, *Clear completed*, and *Cancel all*.
  - Direct single-file import after asynchronous `probe()` analysis (`Library::importProbedMedia()`), including immediate addition to the selected playlist and a channel-name tag suggestion — without rescanning the whole directory.
  - Automatic detection of available JavaScript runtimes (`deno` as default; `node` and `quickjs`/`qjs` passed automatically via `--js-runtimes` when needed) plus status display for `ffmpeg`.
- **Hybrid `yt-dlp` update button (`src/downloader.{hpp,cpp}`, `qml/SettingsDialog.qml`, `qml/DownloadDialog.qml`):**
  - Displays `yt-dlp` version, path, source (*User binary*, *Writable*, *System/package*), `ffmpeg`, and JS runtime status plus an **Update** or **Install** button (locked while downloads are active).
  - If the binary is writable, `yt-dlp --update` runs. For read-only installations (e.g. Flatpak `/app/bin/yt-dlp` or system `/usr/bin/yt-dlp`), missing `yt-dlp`, or a package manager lock, Filmspind downloads the latest official release via HTTPS (tag pinning, strict redirect allowlist `github.com/yt-dlp/yt-dlp/`, `release-assets.githubusercontent.com`, `objects.githubusercontent.com`, no ignored TLS errors), verifies the **SHA-256 checksum** against `SHA2-256SUMS`, tests executability (`--version`), and installs atomically to `$XDG_DATA_HOME/Filmspind/bin/yt-dlp`.
  - The **Reset** option removes the user-managed binary and switches back to the system/package version.
- **Database schema `v2` & pre-download duplicate detection (`src/database.{hpp,cpp}`, `src/media.{hpp,cpp}`, `qml/VideoDetailDialog.qml`):**
  - Automatic transactional migration `v1 → v2` (and `v0 → v1 → v2`) with new columns `video_id` and `source_url` plus a partial index `idx_videos_video_id` (`WHERE video_id <> ''`). Read-only databases on schema `v2` remain write-free.
  - `probe()` adopts validated `https://` `webpage_url` and YouTube `id` (when `extractor_key` matches or the host is YouTube) from `yt-dlp` `.info.json` files.
  - Before each download, Filmspind checks `video_id` against the library and the active queue and immediately marks existing videos as *Present*.
  - In the video detail dialog, a stored `https://` source URL adds a button to open it in the browser (`Library::openSourceUrl()`).
- **Packaging (`packaging/io.github.filmspind.Filmspind.yml`, `packaging/appimage.sh`):**
  - Flatpak manifest extended with `--share=network` (exclusively for user-started downloads/updates) and pinned modules for `yt-dlp` (`2026.12.12`) and `deno` (`v2.9.9`, `x86_64` and `aarch64`) with verified SHA-256 checksums.
  - `appimage.sh` supports optional `BUNDLE_YTDLP=1` (copies `yt-dlp` directly as an executable file to `usr/bin/yt-dlp`).
- **Tests:**
  - New offline test suite `tests/test_downloader.cpp` with local fake `yt-dlp` scripts and an injected update fetcher (URL validation, progress/errors, queue & playlist import, cancellation, pre-download duplicate detection, hybrid update via `--update`, and SHA-256-verified user binary fallback including checksum errors and reset).
  - Extended tests for schema migration `v1 → v2`, `video_id`/`source_url` from `.info.json`, `importProbedMedia()`, and `Downloader` QML integration.

### Changed & Fixed
- **README presentation (`README.md`, `README.en.md`):** Kept the centered GitHub header, converted the hero and all 6 sub-screenshots (including the new `docs/screenshot-downloads.png`) to plain Markdown (`![alt](path)`) in three equal 2-column tables without distorted `%` widths (`width="100%"` / `width="60%"`) and without a standalone 1-column table; corrected the CommonMark edge case `**16:9-Karten-**` in `README.md` to `**16:9-Kartenansicht**`.
- `AboutDialog.qml`, `ShortcutsDialog.qml`, `Features.md`, `README.md`, `README.en.md`, and AppStream metadata updated to version `0.5.0`.
- `CMakeLists.txt` links `Qt6::Network` (from `qtbase`); `QNetworkAccessManager` is now created lazily only on an explicit click on update.

## [0.4.2]

### Fixed
- **Thumbnail cache & `Image` refresh:**
  - `Library::thumbnailUrl()` replaces `QPixmapCache::clear()`, which has no effect for `QtQuick.Image`, with URL query versioning (`?v=<epoch>-<hashEpoch>` via `QUrl::setQuery`, unchanged when epoch is `0-0`). Clearing the cache, changing the cache directory, or removing a video now reliably loads newly generated thumbnails instead of stale GPU/QML cache entries.
  - `ThumbnailCache` now writes `ffmpeg` output with `-nostdin` and `-f mjpeg` instead of `-f image2` (no misinterpretation of `%` in the cache path as an image sequence pattern, no `-update 1` warning) and builds `tmpPath` without chained `QString::arg()` calls (likewise `uniquePlaylistName()` in `database.cpp`), so `%1`–`%99` in paths or playlist names are not rewritten.
  - The one-time `ffmpeg` lookup (`QStandardPaths::findExecutable`) moved from `ThumbnailCache::request()` (UI thread) to the worker (`generateThumbnail()`) under a mutex.
  - `ThumbnailCache::setCacheDir()` normalizes non-empty paths to `QDir(dir).absolutePath()` (valid `file://` URLs even for relative paths).
  - `saveScaledImage()` swaps target dimensions for prescaling on `TransformationRotate90` (EXIF orientation) and composites sidecars with an alpha channel onto `Theme.bgSurface` (`#141a22`) instead of uninitialized black before JPEG export.
  - Sidecar, cache, and video checks in `ThumbnailCache` as well as `sha256()`, `.info.json` reading (`media.cpp`), and `Library::play()` now specifically check with `QFileInfo::isFile()` instead of `exists()` (directories with matching names are cleanly skipped or rejected).
- **Window lifecycle & Qt Quick style (`src/main.cpp`, `qml/Main.qml`):**
  - `QQuickStyle::setStyle("Material")` is now called *before* `QApplication`, as documented by Qt.
  - `Main.qml` starts with `visible: false`; `main.cpp` calls `showMaximized()` or `show()` only after restoring size and maximized state (no initial flicker).
  - Normal size and maximized state are tracked via `visibilityChanged`/`widthChanged`/`heightChanged` (ignoring `Hidden`/`Minimized` when closing through the window X) instead of being queried in `aboutToQuit`, where `visibility()` is already `Hidden`.
  - Safety timeout for `--smoke-test` increased to `3000 ms` (more robust under software rendering / slow runners).
- **Media analysis, importer & export (`src/media.cpp`, `src/importer.cpp`):**
  - `probe()` now waits for the `ffprobe` start in a short polling loop and checks `std::stop_token` and the overall timeout, so cancellations take effect immediately even with slow process startup.
  - Negative `size`, `width`, and `height` values from metadata are clamped to `>= 0`.
  - M3U/M3U8 export uses `std::llround` and clamps finite positive durations to `1e12` (no undefined behavior for extreme `double` values such as `1e100`).
  - `Importer` uses `qsizetype` for counters/loops (fixes `-Wconversion`/`-Wsign-conversion`) and sorts found files deterministically (`files.sort()`).
- **Database & library (`src/database.cpp`, `src/library.{hpp,cpp}`):**
  - Before `PRAGMA journal_mode = WAL`, `Database::open()` also checks whether the parent directory is writable (`dirInfo.isWritable()`).
  - `Database::hasRequiredSchemaObjects()` now checks all 14 required schema objects (5 base tables + `fts` + 5 indexes + 3 triggers); `Database::migrate()` rejects `user_version < 0`, explicitly reports missing core tables on schema v1, and rebuilds `fts` only when the table is missing (`rebuildFts = !tableExists("fts")`).
  - `migrateToV1()` strips commas from legacy tags before adopting them; all 8 previously unchecked `QSqlQuery::prepare()` calls now check their return value.
  - `Database::batchInsert()` adds `AND path<>?` to the path update (unchanged paths no longer count as `moved`) and collects the exact (untrimmed) channel name in `newChannels` so `tagChannel()` finds it even with surrounding spaces.
  - Replaced blanket `INSERT OR IGNORE` in `addTag()`, `tagChannel()`, `renameTag()`, and `addToPlaylist()` with targeted `ON CONFLICT(...) DO NOTHING` (foreign key errors are no longer swallowed).
  - `createPlaylist()`, `renamePlaylist()` (including an error for 0 changed rows), and `moveInPlaylist()` (transaction already *before* the `SELECT`, `qsizetype`) now run fully inside `ScopedTransaction` with checked `exec()` calls.
  - `Library::open()` clears stale model/metadata state via `clearState()` on failed open and resets `progress` to `0.0` after a canceled import; `importFolder()` checks `m_db.isOpen()`.
  - `Library::addTag()`/`removeTag()` use `hasParsedTags()` (with `std::ranges::any_of`) instead of `!m_filter.tags.isEmpty()` (no unnecessary full resets for empty comma lists).
  - `Library::move()` checks `from >= 0 && (delta == 1 || delta == -1)` *before* `from + delta` (no signed overflow for `INT_MIN`/`INT_MAX`).
  - `formatStatsLine()` checks `std::isfinite` / `>= 0` and scales consistently with `Format.qml` via `B`, `KiB`, `MiB`, `GiB`, `TiB`.
  - `Library::status()`, `statusKind()`, and `stats()` return `const QString&` (`Q_PROPERTY` getters; `Q_INVOKABLE libraryPath()` intentionally still returns by value because of Qt 6 QML return semantics).
- **QML correctness, security & layout:**
  - Dynamic tooltips (`ActiveFilterBar`, `FilterBar`, `Sidebar`) now explicitly use `textFormat: Text.PlainText` in the `contentItem` (prevents HTML interpretation through `Qt::AutoText`).
  - `Format.qml` adds `isFinite` checks (`formatDuration`, `formatHoursLong`, `formatSize`, `withAlpha`), validates hex colors in `withAlpha()` (`#RRGGBB`/`#RRGGBBAA`), and provides `Format.hasKey()` (`Object.prototype.hasOwnProperty.call`) to rule out collisions with `Object.prototype` keys (e.g. `toString`, `constructor`) in `Icons`, `FilterBar`, `VideoDetailDialog`, `SuggestionsDialog`, and `StatsDialog`.
  - `Main.qml`: closes `contextMenu` on `videoRemoved`, clamps `grid.cellWidth` to `>= 100`, lets the `stats` and `status` labels share the status bar cleanly with `fillWidth`/`elide`, and wraps the subtitle in the drop overlay.
  - `StatsDialog`: deduplicates identically truncated channel names on `BarCategoryAxis`, truncates/limits long `tagPill` entries, and bundles duplicate `refresh()` signals via `Qt.callLater()`.
  - `VideoDetailDialog`: uses `detailScroll.availableWidth`, truncates long channel names, tag and suggestion chips, marks `tagField` with `Theme.danger` on errors, and uses an internal placeholder `Label` in `descArea`.
  - `SuggestionsDialog`: uses `sugScroll.availableWidth`, truncates long channel chips, and shows trimmed names (while passing the exact channel name internally).
  - `Sidebar`: subtracts 10 px from `plRow` width when a visible `plScroll` scrollbar is present; `TopBar`: slightly more room in compact layout; `VideoContextMenu`: `-64 px` text width for entries with `subMenu`; `VideoCard` & `VideoListRow`: `visible: opacity > 0.01` on the hover overlay; `ActiveFilterBar`: `Boolean(...)` for `hasChips`.
  - `SettingsDialog`, `ShortcutsDialog`, `AboutDialog`, `TagManagerDialog`, `AppDialogs`, `SuggestionsDialog`, `StatsDialog`, `Main`: wrapping/elide for narrow dialog widths, removed duplicate `refresh()` in `SettingsDialog`, consistent 4-space indentation in `ScrollView` columns, and uniform `Close` tooltips on all close buttons.

### Changed & Improved
- **Build, CI, packaging, tests & documentation:**
  - `CMakeLists.txt`: version `0.4.2`, isolated `XDG_{DATA,CONFIG,CACHE}_HOME` directories also for the `qml` and `unit` tests.
  - `.github/workflows/ci.yml`: added `sh -n packaging/appimage.sh` and set `appstreamcli validate --no-net --override url-homepage-missing=info` (fixes exit code 3 when the public homepage URL is missing).
  - `packaging/appimage.sh`: checks `[ -f CMakeLists.txt ]` before starting and documents optional `ffmpeg` on the target system; `packaging/io.github.filmspind.Filmspind.yml`: added note about `ffprobe` and optional `ffmpeg`; `packaging/io.github.filmspind.Filmspind.metainfo.xml`: `side="longest"` on `display_length` and release entry `0.4.2`.
  - New regression tests in `tests/test_{media,database,thumbnails,library}.cpp` and `tests/qml/tst_filter.qml` (including M3U `1e100`, `>16 MiB` and directory `.info.json`, directory `sha256`, negative dimensions, read-only directory DB, `user_version=-1`, missing v1 core table, untrimmed channel, unchanged `moved` counter, FK error on `addTag`, v0 comma tag, `renamePlaylist` with unknown ID, directory sidecar, alpha PNG on `#141a22`, `%` in `cacheDir` with fake `ffmpeg`, absolute `setCacheDir`, `thumbnailUrl` cache busting, failed `open()`, `importFolder()` before `open()`, `move()` with `INT_MIN`/`INT_MAX`, `Format` and `Object.prototype` keys).
  - `README.md`, `README.en.md`, `Features.md`, and all 6 screenshots in `docs/` updated to `0.4.2`.

## [0.4.1]

### Fixed
- **Playlists & filters:**
  - Deleting a *different* playlist no longer resets the currently displayed playlist (`AppDialogs.playlistDeleted(playlistId)` and `FilterBar.playlistMissing()`).
  - *Reset all* in `ActiveFilterBar` now clears only the search and active filter chips (`resetFiltersOnly()`) instead of leaving the current sidebar view or playlist.
  - Reordering playlist entries in the context menu is disabled when filters or search are active (`Library.playlistFiltered`); with active filters, `Library::move()` cleanly loads more instead of desynchronizing model rows.
  - `FilterBar` stops `tagTimer` only *after* programmatically setting `tagsField.text`, and `TopBar.clearSearch()` handles `debounce` similarly — no more delayed duplicate queries.
  - `FilterBar.activeFilterCount` uses `debouncedTags` and ignores empty entries (e.g. `","`); `activeChips` deduplicates tags independently of case and NFC; `setChannelFilter()` no longer trims channel names; `onChannelItemsChanged` calls `syncChannelIndex()` via `Qt.callLater()`.
- **Modal dialogs, shortcuts & drag & drop:**
  - Global shortcuts (`Ctrl+F/I/B/G/L/,/1/2/3`, `F1`, `Escape`) and the `DropArea` are locked while modal dialogs, file dialogs, or context menus are open (`Main.modalOpen` including `AppDialogs.anyOpen`).
  - `Left`/`Right` in `VideoDetailDialog` no longer react while submenus, `ColorDialog`, or parent modal dialogs are open.
  - `TagManagerDialog` closes rename/delete dialogs only on success, shows a direct hint for commas, uses `parent: Overlay.overlay` and `Qt.callLater()` for focus/selection.
  - `SuggestionsDialog.adoptAll()` marks only the channels actually adopted successfully (return value `QStringList` from `Library::tagChannels()`) and uses correct singular/plural.
  - `VideoContextMenu` and `VideoDetailDialog` evaluate `Library::PlaylistAddResult` (`PlaylistAdded` / `PlaylistAlreadyExists` / `PlaylistAddError`) so database errors no longer produce a false "Already in …" toast.
  - `Main.qml` uses `Library.statusKind` (`info` / `success` / `warning` / `error`) for completion toasts after import.
  - `ColorDialog` output is normalized to strict `#rrggbb` via `Format.toOpaqueHex()` (matching `Database::isValidHexColor()`).
  - `Library::firstDirectoryUrl()` now returns a `QUrl` (avoids double percent encoding or problems with `#`/`%` in folder names).
- **Database, media analysis & export:**
  - `Database::migrate()` skips DDL statements on databases that are already current (if all required tables and triggers exist) and uses `CREATE TRIGGER IF NOT EXISTS`; `Database::open()` cleanly closes on an invalid driver and checks write permissions before `PRAGMA journal_mode = WAL`.
  - `Database::stats().totalSize` uses `coalesce(sum(size), 0)` (no `NULL` value for an empty database); `Database::batchInsert()` sets `duplicates = 0` on failed commit and uses `nonNull()`; `Database::renameTag()` checks `delOld.numRowsAffected() > 0`.
  - `Database::isValidHexColor()` strictly accepts `#RRGGBB` (without 8-digit alpha).
  - `src/media.cpp`: finiteness check (`std::isfinite`) in `parseFrameRate()`, `parseDuration()`, and M3U export, UB-free `streamRotation()`, correct escaping of `\n` in CSV export, absolutely resolved paths for `ffprobe -i` (protection against a leading `-`) and `sha256()`, 16 MiB upper limit for `.info.json` files, and a robust read loop in `sha256()`.
- **Thumbnails, importer & lifecycle:**
  - `ThumbnailCache` uses a generation counter (`m_generation`), cancellation tracking for active hashes (`remove()` cleans the queue and the running job), unique `.jpg.part` temporary files with atomic `std::rename` under a mutex, and rechecks the cache in the `ready` signal.
  - `ffmpeg` extraction uses absolute paths, `std::isfinite(duration)`, `-c:v mjpeg`, and `scale=min(480\,iw):min(270\,ih):force_original_aspect_ratio=decrease` (correct proportions without upscaling).
  - `Library` bundles `thumbnailsChanged` via a 40 ms timer and also clears `QPixmapCache` in `clearThumbnailCache()`; `open()` first stops running imports and sets `cacheDir` only after a successful DB open; `revealInFileManager()` ignores `":memory:"`.
  - `Importer` adds `stopAndWait()` (also in the destructor), guards all queued signals with `m_session`, and suppresses `scanFinished` after cancellation.
  - `src/main.cpp`: declares `QSettings` before `QQmlApplicationEngine`, saves `viewMode`/`sidebarCollapsed`/`cardDensity` immediately on change via a 0 ms single-shot `QTimer`, skips `Maximized` and `FullScreen` when saving window size, and prefers German Qt translations before the system locale.

### Changed & Improved
- **Interface & theme:**
  - `FilterBar`: `OR` checkbox in the consistent dark studio style; chip colors use `Theme.*` instead of hardcoded hex values; bundled filter updates (`beginBatch()`/`endBatch()`) avoid unnecessary duplicate queries.
  - `ActiveFilterBar`: long chip values are limited and truncated with an ellipsis (including tooltip); *Reset all* additionally checks `hasChips`.
  - `TopBar`: search field clickable over its full height including `preeditText` handling; tooltip for the disabled sort box in playlists via a wrapper `HoverHandler`; more compact layout for narrow window widths (~644–670 px).
  - `AppComboBox`: `availableWidth - 6` for delegates, `popup.margins: 6`, and `textFormat: Text.PlainText` in the `contentItem`.
  - `VideoCard` & `VideoListRow`: `HoverHandler` keeps the hover state stable over tag chips.
  - `VideoDetailDialog`, `AboutDialog`, `StatsDialog`, `SettingsDialog`, `ShortcutsDialog`, `AppDialogs`: consistent `AppButton` use, `AppScrollBar` (including description field and *About*), clean `ScrollView` wrapper `Item`s, live updates in *Statistics* and *Settings*, `Theme.*` chart colors, `Space` + *Clear search* in *Keyboard Shortcuts*, modal widths clamped to the window width, styled empty entry in the playlist menu, right scrollbar spacing in `listView` (`Main.qml`) and `TagManagerDialog`.
  - `Icons.qml`: internal `strokes`/`fills` tables moved out and data URIs / `cornerMask` cached.
  - Consistent singular/plural texts in import status, tag suggestions, and deletion.
- **Build, tests, packaging & documentation:**
  - `CMakeLists.txt`: version `0.4.1`, `QT_QUICK_BACKEND=software` for `smoke` and `qml`, separate `SMOKE_DIR/{data,config,cache}` directories, separate `XDG_CACHE_HOME` for `unit`, precise error message for missing `Catch2 v3` or `Qt6::Test`.
  - `CMakePresets.json` & `.github/workflows/ci.yml`: `release` preset sets `BUILD_TESTING: OFF` directly.
  - `packaging/`: `display_length` in `metainfo.xml` aligned to `880` + release entry `0.4.1`; `StartupWMClass=io.github.filmspind.Filmspind` in `.desktop`; extended `skip` list in the Flatpak manifest (`.cache`, `.vscode`, `.idea`, `*.user`, `compile_commands.json`); automatic `trap` cleanup in `appimage.sh` (can be disabled with `CLEAN_BUILD=0`).
  - New regression tests in `tests/test_{media,database,thumbnails,library}.cpp` and `tests/qml/tst_filter.qml`.
  - `README.md`, `README.en.md`, `Features.md`, `AboutDialog.qml`, and all 6 screenshots in `docs/` updated to `0.4.1`.

### Removed
- Removed unused tokens/helpers: `Theme.bgOverlay`, `Theme.warningSubtle`, `Theme.purpleSubtle`, `Icons.eye`, `Icons.upload`, `Format.escapeMnemonic()`.

## [0.4.0]

### Added
- Reusable dark studio component system (`AppButton`, `AppComboBox`, `AppScrollBar`, `ActiveFilterBar`, `ToastOverlay`) and 15 additional SVG icons in `Icons.qml`.
- New settings dialog (`SettingsDialog`, `Ctrl+,`) for default view, card density, sidebar state, database storage paths, and thumbnail cache statistics and clearing.
- New keyboard shortcut dialog (`ShortcutsDialog`, `F1`) with a compact overview of all shortcuts and mouse actions.
- Collapsible navigation sidebar (`Ctrl+B`, 236 ↔ 64 px) with live counters for *Top rated* and each playlist (smoothly make room for edit/delete buttons on hover).
- Active filter chips (`ActiveFilterBar`) with individual removal and a global *Reset all* — visible even when the filter panel is closed.
- Card density control (`S` / `M` / `L` — *Compact*, *Normal*, *Large*) in the status bar and settings, saved persistently in `filmspind.ini` together with `sidebarCollapsed`.
- Immediate one-click toggling of watched status on cards and list rows, plus clicking channel names or tag pills to filter immediately.
- Previous/next navigation (`‹` / `›`, arrow keys `←` / `→`, position display `1 / N`), playlist selection menu, and clickable channel name in the detail dialog.
- Subtle toast notifications for quick actions (watched, playlist, path copied, import complete, export, cache cleared).
- Drag & drop of video folders directly into the main window including a visual drop overlay.
- More shortcuts: `Ctrl+B` (sidebar), `Ctrl+G` (cards), `Ctrl+L` (list), `Ctrl+,` (settings), `Ctrl+1/2/3` (quick views), `F1` (shortcuts), and `Esc` (clear search field or close filters).
- C++ extensions: `topRatedCount` and playlist video count (`n`) in `Database`, `ThumbnailCache::stats()`, plus `revealInFileManager()` (directory-capable), `thumbnailCacheInfo()`, `libraryPath()`, `prettyPath()`, and `firstDirectoryUrl()` in `Library`.

### Changed
- Refined the dark studio color palette (`Theme.qml`) with more finely graded surface, popup, border, and accent tokens.
- Switched all remaining standard Material dialogs and popups (`VideoContextMenu`, `AppDialogs`, `SuggestionsDialog`, `TagManagerDialog`, error dialog, and all dropdowns and scrollbars) to the unified dark studio design.
- The filter panel now opens and closes with a smooth animation; the search field responds to `Esc` by clearing and removing focus.
- The card view adds a subtle green completion line for watched videos; the list view uses a fixed resolution slot and a `+N` badge for more than 4 tags.
- Documentation (`README.md`, `README.en.md`, `Features.md`) and screenshots under `docs/` (including the settings dialog) updated to `0.4.0`.

### Fixed
- `Library::rate()` now updates `topRatedCount` immediately; `addToPlaylist()`, `removeFromPlaylist()`, and `deleteVideo()` update playlist counters immediately.
- `revealInFileManager()` opens passed directories directly instead of their parent folder.
- Corner masks (`cornerMask`) in the list view avoid gray border artifacts on hover by binding directly to the non-animated target color.

## [0.3.0]

### Added
- Asynchronous thumbnail cache (`src/thumbnails.{hpp,cpp}`) under `$XDG_CACHE_HOME/Filmspind/thumbs` with `std::jthread`, `yt-dlp` sidecar loading (`.webp`/`.jpg`/`.png`), optional `ffmpeg` fallback, and atomic writing (`QSaveFile`).
- Left navigation sidebar (`Sidebar.qml`), single-line header bar (`TopBar.qml`), collapsible filter panel (`FilterBar.qml`) with a counter badge, and switchable 16:9 card and list view (stored in `filmspind.ini`).
- Modern "About Filmspind" dialog (`AboutDialog.qml`) with app icon, version, developer credit, license notice, and X link.
- Bilingual documentation (`README.md`, `README.en.md`) with screenshots under `docs/` plus formatted `LICENSE.md` (GNU GPL-3.0-or-later).
- Catch2 unit tests for `ThumbnailCache` (`tests/test_thumbnails.cpp`).

### Changed
- Complete redesign in the dark studio look with design tokens (`Theme.qml`) and SVG vector icons (`Icons.qml`, `Icon.qml`).
- Revised detail dialog (16:9 banner, metadata tiles, tag pills) and statistics dialog (3 KPI cards, dark chart background, tag cloud).
- Keyboard focus ring is now shown selectively only on keyboard navigation.
- Extended `ci.yml` with `qtimageformats` and `packaging/appimage.sh` with `EXTRA_QT_PLUGINS` (`svg;imageformats`); updated `metainfo.xml` to `0.3.0`.

### Removed
- Outdated `qml/AppToolBar.qml` (replaced by `TopBar.qml`) and unformatted `LICENSE` (replaced by `LICENSE.md`).

## [0.2.0]

### Added
- Cancellable batch import with a detailed summary and protection against path updates for disconnected removable media.
- Global tag management (rename including merge, delete, free color choice), playlist renaming, and removing videos from the library.
- Clickable 5-star rating, copyable file path, *Show in file manager*, *Unrated* rating filter, *Adopt all* for channel suggestions, and a complete 12-month time series.
- New Filmspind icon (SVG + 256×256 PNG), `LICENSE`, `metainfo.xml`, `CMakePresets.json`, hardened `appimage.sh`, and GitHub Actions CI.
- Extensive Catch2 unit tests (`media`, `database` including v0→v1 migration, `library`) and `Qt6::QuickTest` suite.

### Changed
- Modular split into `media`, `database`, `importer`, and `library` (C++) plus specialized QML components with targeted model updates and cached filter lists.
- Automatic database migration to schema v1 with foreign keys (`ON DELETE CASCADE`), indexes, FTS5 triggers, and Unicode-normalized tag matching (`t_norm`).
- Flatpak manifest updated to `org.kde.Platform` 6.11; export formats (JSON, M3U, CSV) extended to be standards-compliant.
- Dynamic modal dialog sizes, graphical error dialogs (`QMessageBox`) instead of `qFatal` on startup, and persistence of window size and maximized state.

### Fixed
- FTS5 syntax errors with whitespace, silent swallowing of search errors, and 30-second `ffprobe` waits on cancellation.
- Cover images (`attached_pic`), stream rotation, and `r_frame_rate` fallback when reading video metadata.
- Error-prone `exportTo()` with dots in folder names, empty `tagChannel()` calls, and unclamped ratings in `rate()`.

## [0.1.0]

### Added
- First MVP version of Filmspind with a local SQLite archive, FTS5 search, tags, playlists, and import.
