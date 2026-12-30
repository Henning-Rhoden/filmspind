# Changelog

Alle nennenswerten Änderungen an **Filmspind** werden in dieser Datei dokumentiert.
Das Format orientiert sich an [Keep a Changelog](https://keepachangelog.com/de/1.1.0/) und folgt [Semantic Versioning](https://semver.org/lang/de/).

## [0.8.0]

### Hinzugefügt
- **Fehlende Dateien verwalten:** Neuer manueller Befehl *Bestand prüfen* in der Sidebar prüft alle Bibliothekspfade gegen das Dateisystem. Fehlende Dateien erhalten ein Warn-Badge auf Karte, Listenzeile und im Detaildialog, lassen sich über den neuen Filter *Dateistatus* (Alle / Vorhanden / Fehlt) anzeigen und werden bei einem fehlgeschlagenen Wiedergabeversuch sofort als fehlend markiert. Erfolgreiches Öffnen und verschobene Dateien setzen den Status zurück; nicht eingehängte Wechselmedien werden nicht fälschlich als fehlend gemarkt.
- **Löschen rückgängig machen:** Nach dem Entfernen einzelner oder mehrerer Videos sichert `Library` vorher einen In-Memory-Snapshot und zeigt einen Toast mit **Rückgängig** (9 s). `Ctrl+Z` stellt den letzten Löschvorgang wieder her – inklusive ursprünglicher IDs, Bewertung, Gesehen-Status, Tags, Tag-Farben, Playlist-Positionen und Dateistatus. Ein neuer Löschvorgang ersetzt den alten Snapshot.
- **Datenbank-Schema v4:** Neue Spalte `videos.file_missing` mit Index inklusive transaktionaler Migration von v3 und Reparaturpfad. `Database::videoPaths()`, `setFileMissing()`, `snapshotForDelete()` und `restoreDeleteSnapshot()` kapseln Statuspflege und Wiederherstellung; `VideoFilter.missing` filtert nach vorhandenen oder fehlenden Dateien.
- **Bedienoberfläche:** Filter *Dateistatus* in der Filterleiste inklusive aktivem Chip, Sidebar-Eintrag *Bestand prüfen*, Statusmeldung nach der Prüfung, Action-Button und Tastaturbedienung im Toast, `Ctrl+Z`-Kürzel sowie Eintrag in der Tastenkürzel-Übersicht.

### Behoben
- **README-Hinweis zum AppImage:** Das AppImage bündelt Qt und `ffprobe` standardmäßig; die widersprüchliche Formulierung in `README.md` und `README.en.md` ist korrigiert.

### Tests
- Datenbanktests für Datei-Status, Missing-Filter, Status-Reset beim Verschieben sowie Lösch-Snapshot und -Wiederherstellung inklusive Tags, Farben, Playlist-Positionen und FTS.
- Library-Tests für *Bestand prüfen*, Statuswechsel bei Wiedergabe (fehlend und erfolgreich), Fehlt-Filter sowie Einzel- und Sammel-Undo mit `undoAvailable`.
- QML-Tests um den Dateistatus-Filter und seine Chips erweitert; i18n-Wörterbuch um die neuen C++-Meldungen ergänzt.

### Dokumentation & Metadaten
- Version auf `0.8.0` angehoben; `README.md`, `README.en.md`, AppStream-Metadaten, Sicherheitsrichtlinie, Bug-Report-Vorlage und dieser Changelog aktualisiert.

## [0.7.0]

### Hinzugefügt
- **Mehrfachauswahl & Sammelaktionen:** Videos lassen sich in Karten- und Listenansicht per `Ctrl`-/`Shift`-Klick oder über den Auswahlmodus markieren. Die Sammelleiste zeigt die Anzahl, wählt alle gefilterten Treffer aus und führt Bewertung, Gesehen-Status, Tag hinzufügen, Playlist-Zuordnung bzw. Entfernen sowie Löschen gesammelt aus. `Esc` beendet den Auswahlmodus; Filter- und Suchwechsel leeren die Auswahl.
- **Batch-Datenbankaktionen:** Neue transaktionale Methoden `Database::setRating(ids, ...)`, `setWatched(ids, ...)`, `addTag(ids, ...)`, `addToPlaylist(playlist, ids)`, `removeFromPlaylist(playlist, ids)` und `deleteVideos(ids)` aktualisieren mehrere Videos atomar und melden fehlende IDs als Fehler.
- **Auswahl im Modell:** `Library` hält den Auswahlzustand (`selectionCount`, `selected`-Rolle, `isSelected`, `toggleSelected`, `setRangeSelected`, `selectAll`, `clearSelection`) und bietet Bulk-APIs mit Statusmeldungen auf Deutsch und Englisch.
- **Barrierefreie Steuerung:** Karten und Listen-Zeilen melden im Auswahlmodus `checkable`/`checked` an Screenreader; die Sammelleiste und Menüs sind per Tastatur bedienbar, die Geschen- und Bewertungsmenüs sowie der Tag-Dialog sind zweisprachig. Neue Tastenkürzel: `Ctrl+Shift+A` schaltet den Auswahlmodus ein/aus, `Ctrl+A` markiert alle Treffer, und `Esc` beendet den Auswahlmodus auch bei aktivem Suchfeld.
- **QML-Tests:** Automatische Tests für den Auswahl-Button in der TopBar, Auswahl-Klicks auf Karte/Listenzeile (inklusive Strg-Klick), die Sammelleiste mit Bewertung, Menü, Tag- und Löschdialog sowie das Schließen per Esc.

### Tests
- Datenbanktest für transaktionale Batch-Aktionen inklusive Rollback bei unbekannten IDs.
- Library-Test für Auswahl, Bereichsauswahl, Filter-Reset, „Alle auswählen“ und alle Sammelaktionen.
- i18n-Wörterbuch um die neuen Status- und Fehlermeldungen ergänzt.

### Dokumentation & Metadaten
- Version auf `0.7.0` angehoben; `README.md`, `README.en.md`, About-Dialog, AppStream-Metadaten, Bug-Report-Vorlage und dieser Changelog aktualisiert.

## [0.6.4]

### Behoben
- **Pagination bei Detailnavigation und Playlist-Reihenfolge:** `VideoDetailDialog`, `VideoDetailBanner` und `VideoContextMenu` erhalten jetzt `matchedCount` statt `visibleCount`. Damit funktionieren Weiter/Zurück auch an der Grenze geladener Seiten, die Positionsanzeige zeigt die Gesamtzahl aller Treffer, und „Nach unten verschieben“ bleibt bis zum letzten Treffer aktiv. Beim Verschieben am geladenen Seitenrand lädt `Library::move()` zuerst die nächste Seite nach.
- **Qt-Standarddialoge übersetzen:** `AppI18n::installQtTranslations()` lädt `qtbase`, `qtdeclarative`, `qtquickcontrols2` und `qtquickdialogs2` und ersetzt die Übersetzer beim Sprachwechsel. `Main.qml` und `Library::setUiLanguage()` wirken dadurch auch zur Laufzeit auf Qt-Standarddialoge.
- **Datenbankfehler nicht mehr verschlucken:** `Database::setRating()`, `setWatched()`, `deleteVideo()` und `removeFromPlaylist()` prüfen `numRowsAffected()` und melden unbekannte IDs als Fehler. `loadColors()`, `existingTagKeys()`, `knownPaths()`, `knownHashes()`, `titleByVideoId()` und `idByHash()` liefern Fehler als `std::expected` zurück; die Bibliothek zeigt sie an, statt still leere Daten zu verwenden.
- **Playlist-Reihenfolge ohne Voll-Update:** `Database::moveInPlaylist()` tauscht im Normalfall nur die Positionen der beiden betroffenen Einträge. Nur bei gleichen Altpositionen wird die Liste einmal vollständig neu nummeriert.

### Tests
- Datenbanktests prüfen Fehler bei unbekannten Video-IDs und bei geschlossenen Leshelfern.
- Der Library-Test prüft das Verschieben am Seitenrand mit Nachladen sowie unbekannte IDs für Entfernen, Bewerten, Gesehen und Löschen.
- Der i18n-Test deckt die neuen Fehlermeldungen im Wörterbuch ab.

### Dokumentation & Metadaten
- Version auf `0.6.4` angehoben; `README.md`, `README.en.md`, About-Dialog, AppStream-Metadaten, Bug-Report-Vorlage und dieser Changelog aktualisiert. Der About-Dialog zeigt die Version automatisch aus `appVersion`.

## [0.6.3]

### Geändert / Verbessert
- **Einheitlicher Filterzustand:** Sidebar-Ansicht, Schnellansicht und Filter-Auswahlfelder liegen jetzt zusammen in `FilterBar.qml`; `Main.qml` hält keinen doppelten `activeSection`-Zustand mehr. Widersprechende Status- oder Bewertungsfilter werden automatisch synchronisiert; beim Zurücksetzen bleiben die aktive Ansicht und Playlist erhalten.
- **Datenbankabfragen gebündelt:** `Database::queryVideos()` kann die Gesamtzahl der Treffer über `count(*) OVER()` mitliefern. `Library::reload()` und `refillLoadedPage()` nutzen das, statt die gleiche Filterabfrage zusätzlich mit `countVideos()` auszuführen; die separate Zählung bleibt nur als Fallback für nicht geladene Zeilen.
- **Schema v3 mit Filter-Indizes:** Neue Indizes `idx_videos_watched_imported` und `idx_videos_rating_imported` auf `videos(watched, imported DESC)` bzw. `videos(rating, imported DESC)`; transaktionale Migration `v2 → v3` (auch `v1 → v2 → v3` und frische Datenbanken), `PRAGMA user_version = 3`, Pflichtobjekt-Prüfung erweitert.
- **Kopfzeilen-Zähler:** Der Zähler in der Kopfzeile zeigt jetzt `matchedCount` (alle Treffer) statt `visibleCount` (nur geladene Seiten).

### Tests
- Neue QML-Tests prüfen, dass `selectSection()` und `selectPlaylist()` widersprechende Auswahlfelder zurücksetzen, manuelle widersprechende Filter die Sidebar auf „Alle Videos“ zurücksetzen, nicht widersprechende Bewertungen die Ansicht erhalten und `resetFiltersOnly()` die aktive Ansicht bzw. Playlist behält.
- Der Datenbank-Paginationstest prüft die Gesamtzahl aus `queryVideos(..., &totalCount)` inklusive leerer Treffermenge; ein neuer Migrationstest prüft `v2 → v3` samt beiden Indizes.
- Build, `filmspind_core_qmllint`, `ctest --no-tests=error` (6/6), Release-Build und `clang-format --dry-run --Werror` liefen erfolgreich.

### Dokumentation & Metadaten
- Version auf `0.6.3` angehoben; `README.md`, `README.en.md`, About-Dialog, AppStream-Metadaten, Bug-Report-Vorlage und dieser Changelog aktualisiert. Der About-Dialog zeigt die Version automatisch aus `appVersion`.

## [0.6.2]

### Hinzugefügt
- **Automatisch als gesehen beim Abspielen:** Startet die Wiedergabe über Karte, Listen-Zeile, Detaildialog oder Kontextmenü erfolgreich im System-Player, markiert Filmspind das Video automatisch als gesehen. Der Sidebar-Zähler und die Ansicht „Ungesehen“ aktualisieren sich sofort. Schlägt das Öffnen fehl oder war das Video bereits gesehen, ändert sich nichts.
- **Rechtsklick-Einfügen im Download-Popup:** Das URL-Feld im YouTube-Download-Popup öffnet per Rechtsklick ein kleines Kontextmenü mit dem Eintrag „Einfügen“ (Deutsch/English, ohne Icon). Der Eintrag ist nur aktiv, wenn die Zwischenablage Text enthält; ein Klick fügt den Link in das Feld ein.
- **Live-Fortschrittskarte im Download-Popup:** Über der Warteschlange erscheint während eines laufenden Downloads eine eigene Statuskarte mit Icon, aktuellem Status (Prozent, Geschwindigkeit, ETA), großem Prozentwert und animiertem Farbverlaufs-Balken; bei unbekanntem Fortschritt gleitet ein Lichtsegment durch den Balken. Die Karte ist nur sichtbar, solange `downloader.busy` wahr ist, und die bestehenden Balken in den Warteschlangen-Zeilen bleiben erhalten.

### Behoben
- **Sidebar-Ansichten & Filter:** Ein Klick auf eine Sidebar-Ansicht (z. B. „Ungesehen“ oder „Top bewertet“) setzt widersprechende Status- bzw. Bewertungsfilter im Filter-Panel zurück. Wählt man umgekehrt im Filter-Panel einen widersprechenden Status oder eine Bewertung, wechselt die Sidebar auf „Alle Videos“. So passen aktive Ansicht und angezeigte Liste immer zusammen.
- **Export:** `Library::exportTo()` meldet Datenbankfehler als Fehlermeldung und bricht ab, statt still nur die geladene Seite zu exportieren.
- **Seitenweises Nachladen:** Nach dem Löschen eines Videos oder dem Entfernen aus einer gefilterten Playlist wird die aktuelle Seite wieder aufgefüllt; `hasMore` wird dabei neu berechnet.
- **Schneller Zeilen-Lookup:** `Main.qml` nutzt für `findRowById()` jetzt den Hash-Index `Library::indexOfVideo()` statt einer linearen Suche über alle Zeilen.
- **Datenbankschema-Prüfung:** `videoColumnExists()` und `hasRequiredSchemaObjects()` geben Fehler zurück, statt sie zu verschlucken; die Pflichtobjekte werden als Liste geprüft statt über die feste Zahl 15.

### Geändert
- **Doppelter Code entfernt:** gemeinsame SQLite-Helfer sind in `src/database_internal.hpp`, gemeinsame Prozess-, Fehler- und Übersetzungshelfer des Downloaders in `src/downloader_internal.hpp` gebündelt.
- **QML-Einrückung:** die nach dem Aufteilen der Dialoge falsch eingerückten Abschnitte in `VideoDetailBanner`, `VideoDetailTags`, `Settings*Section`, `DownloadToolSection` und `DownloadQueueSection` bereinigt (nur Leerzeichen, kein Verhalten geändert).
- **Test-Haken:** `setManagedBinDir()` und `setUpdateFetcherForTest()` werden nur noch in Test-Builds über `FILMSPIND_ENABLE_TEST_HOOKS` kompiliert und fehlen im Release-Binary.
- **Dokumentation & Metadaten:** Version auf `0.6.2` angehoben; `README.md`, `README.en.md`, `AGENTS.md`, AppStream-Metadaten, Bug-Report-Vorlage und dieser Changelog aktualisiert. Der About-Dialog zeigt die Version automatisch aus `appVersion`.

### Tests
- Neuer Test prüft, dass alle `AppI18n::tr`-, `trLib`-, `trDl`-, `trDownloader`- und `formatSqlError`-Texte aus `src/*.cpp` im Wörterbuch stehen.
- Neuer Test für `batchInsert` mit getauschter Datei am gleichen Pfad.
- Neue Tests für das Auffüllen der Seite nach Löschen/Playlist-Entfernung und für den `exportTo`-Fehlerfall.
- Neuer QML-Test prüft Rechtsklick, Menü und Einfügen im Download-URL-Feld sowie die im Leerlauf ausgeblendete Fortschrittskarte.
- Neuer QML-Test prüft, dass `resetQuickConflicts()` widersprechende Status- und Bewertungsfilter zurücksetzt und die Sidebar-Schnellansicht erhalten bleibt.
- Neuer Unit-Test prüft, dass `play()` ein Video nach erfolgreichem Öffnen als gesehen markiert, bereits gesehene Einträge nicht erneut aktualisiert und bei fehlgeschlagenem Öffnen nichts ändert.

## [0.6.1] - 2026-12-16

### Behoben
- **QML-Platzhalter & Lokalisierung:** `.arg(...)` in `AppDialogs`, `SuggestionsDialog` und `VideoDetailDialog` durch sichere `.replace("%1", …)`-Aufrufe ersetzt; fehlende deutsche Texte (`Datei nicht lesbar: `, `YouTube-Video [%1]`) ergänzt, doppelten `Import cancelled`-Eintrag entfernt und „Standard-Karten“ über `L10n.normalCards` lokalisiert. Der Kartendichte-Tooltip und der temporäre Download-Titel folgen jetzt ebenfalls der UI-Sprache.
- **Start & Qt-Übersetzungen:** Die gespeicherte UI-Sprache wird vor dem Laden der Qt-Übersetzungen gelesen; Qt-Kataloge passen nun zur tatsächlich gewählten Sprache statt immer Deutsch zu laden.
- **Steuerzeichen & Hilfsfunktionen:** `stripAnsiAndControl()` entfernt auch sonstige C0/C1-Steuerzeichen; doppeltes `<cstdio>`-Include in `yt_dlp_util.cpp` entfernt.
- **Sicherer Update-Download:** die temporäre `yt-dlp`-Update-Datei bleibt über denselben offenen Dateihandle geöffnet (keine Schließen/Reopen-Lücke).
- **Bibliothek & Thumbnails:** `matchedCount` wird nach Playlist-Entfernung und Löschen per Datenbankzählung aktualisiert – auch wenn betroffene Zeilen noch nicht geladen waren. Das Löschen eines Videos aktualisiert die Thumbnail-Revision und sendet `thumbnailsChanged`.
- **About-Dialog:** Der X-Button fokussiert beim Klick das Button-Element statt der inneren `MouseArea`.

### Geändert / Verbessert
- **Barrierefreie Tastaturbedienung:** Eigene Schaltflächen, Filter-Chips, Karten, Listen-Zeilen, Such-/Ansichts-Toggles, Download-Pill, Karten-Dichteschalter, Tag-Chips, Playlisten-Aktionen, Dialog-Steuerelemente und Toast-Schließen sind per `Tab` fokussierbar, mit `Enter`/`Leertaste` bedienbar und mit sichtbarem Fokusrahmen sowie `Accessible`-Rollen, -Namen und -Aktionen ausgestattet. Playlist-Aktionen werden auch bei Tastaturfokus sichtbar.
- **Härtung:** Alle CMake-Targets nutzen `-Wall -Wextra -Wpedantic`; Release-Builds aktivieren zusätzlich `-fstack-protector-strong`, `-fstack-clash-protection`, `-ftrivial-auto-var-init=zero` und `_FORTIFY_SOURCE=3`.
- **CI:** GitHub-Actions (`actions/checkout`, `jurplel/install-qt-action`) sind auf feste Commit-SHAs gepinnt.
- **Dokumentation & Metadaten:** `README.md`, `README.en.md`, `Features.md`, `AboutDialog`, `ShortcutsDialog`, `CONTRIBUTING.md`, `AGENTS.md` und AppStream-Metadaten auf Version `0.6.1` aktualisiert; `Tab` in der Tastenkürzel-Übersicht ergänzt.

### Tests
- Neue Regressionstests in `tests/test_i18n.cpp` für die ergänzten Übersetzungen und die Steuerzeichenbereinigung.
- Neuer Test in `tests/test_library.cpp` für `matchedCount`, Playlist-Entfernung, Löschen nicht geladener Videos, Pagination und Thumbnail-Revision.
- Debug-Build, `filmspind_core_qmllint`, `ctest --no-tests=error` (6/6), Release-Build mit Hardening-Flags und `clang-format --dry-run --Werror` liefen erfolgreich.

## [0.6.0]

### Hinzugefügt / Verbessert
- **Vollständige UI-Lokalisierung:** Verbleibende fest verdrahtete deutsche Texte in Datenbankfehlern, Bibliotheks-/Exportmeldungen, Downloader-Status und -Update-Meldungen sowie in QML-Dialogen, Tooltips, Leerzuständen und Zählern sind auf Deutsch/English übersetzt; neue `L10n`- und `AppI18n`-Schlüssel decken Fehler- und Statusmeldungen vollständig ab.
- **Skalierbares Bibliotheksmodell:** Seitenweises Nachladen (`pageSize = 100`, `matchedCount`, `hasMore`, `loadMore()`), echte Trefferzählung über `countVideos()` sowie Hash-Index für `indexOfVideo` in O(1); Grid- und Listenansicht laden am Listenende automatisch die nächste Seite nach. Der Export umfasst weiterhin alle gefilterten Treffer, nicht nur die geladene Seite.
- **Aufgeteilte QML-Dialoge:** `SettingsDialog`, `VideoDetailDialog` und `DownloadDialog` wurden in fokussierte Sektionen/Komponenten zerlegt (`Settings*Section`, `VideoDetailBanner`, `VideoDetailTags`, `DownloadToolSection`, `DownloadQueueSection`), ohne das Verhalten zu ändern; QML-Modul und Build-Liste wurden entsprechend ergänzt.
- **Zentrale yt-dlp-Hilfsfunktionen:** `stripAnsiAndControl()` und `formatPercent()` sind in `yt_dlp_util` gebündelt und werden von Downloader und Updater gemeinsam genutzt; die ANSI-Regex wurde korrigiert.
- **Icon-Set & App-Icon:** Neues mehrfarbiges SVG-Icon-Set (48 UI-Icons) als Ressource eingebunden und `Icon.qml`/`Icons.qml` samt Semantik-Mapping auf die neuen Icons umgestellt (Alt-Fallbacks für nicht enthaltene Symbole bleiben erhalten); neues App-Icon in `packaging/` und im Sidebar-Branding.
- **Dokumentation & Metadaten:** Version auf `0.6.0` synchronisiert; `README.md`, `README.en.md`, `Features.md`, `AGENTS.md`, About-Dialog und AppStream-Metadaten aktualisiert.

### Tests
- Neue Regressionstests für Datenbank-Pagination (`queryVideos` mit `limit`/`offset`, `countVideos`), Library-Pagination (`matchedCount`, `hasMore`, `loadMore`) sowie lokalisierte `YtDlpUtil`-Helfer und zusätzliche i18n-Schlüssel.
- Build, `filmspind_core_qmllint` und `ctest --no-tests=error` (6/6) liefen in der Erstellungsumgebung mit Qt 6.8.2 erfolgreich durch.

### Hinweis
- Die Screenshots unter `docs/` wurden mit Filmspind 0.6.0 und einer temporären Demo-Bibliothek aus fiktiven Einträgen neu aufgenommen.

## [0.5.3]

### Hinzugefügt / Verbessert
- Dokumentation vervollständigt: fehlende `Features.md` ergänzt und `AGENTS.md` an die aktuelle Projektstruktur und den tatsächlichen Funktionsumfang angepasst.
- Eigene QML-Schaltflächen sind per Tab/Enter/Leertaste bedienbar und erhalten Accessible-Metadaten.
- CSV-Export erkennt Formelpräfixe auch nach führenden Unicode-Leer- und Formatzeichen; Regressionstests ergänzen diese Fälle.
- Hauptdialogtitel, About-Texte und zentrale Tooltips folgen der gewählten UI-Sprache.
- Große Implementierungsbereiche in fokussiertere Quelldateien aufgeteilt, ohne die öffentliche API zu ändern.

### Geändert / Hinweis
- Projektversion in CMake, README und AppStream auf `0.5.3` synchronisiert.
- Die vorhandenen Screenshots wurden mangels startbarer Qt-App nicht neu aufgenommen; sie zeigen weiterhin teilweise Version `0.5.1`. Keine Screenshots wurden nachgestellt oder retuschiert.
- Build, CTest und QML-Lint konnten in der Erstellungsumgebung nicht ausgeführt werden (Qt 6 fehlt).

## [0.5.2]

### Hinzugefügt
- **UI-Sprache Deutsch / English:** Umschalter in den Einstellungen, Persistenz über `QSettings` (`uiLanguage`), System-Locale als Default (Deutsch-Systeme → DE, sonst EN). Neues QML-Singleton `L10n` für zweisprachige UI-Strings.
- **Modul `yt_dlp_util`:** Reine Hilfsfunktionen (URL-Parsing, Qualitätslabels, Progress-Parsing, SHA-256-Update-Install) aus `downloader.cpp` ausgelagert – kleinere Übersetzungseinheiten, gleiche öffentliche API.

### Geändert
- Benutzer sichtbare Downloader-Status-/Fehlertexte nutzen `QCoreApplication::translate` mit englischem Source-Text (Grundlage für weitere Übersetzungen).
- About-Dialog, Sidebar-Kernlabels, leere Zustände und Kartendichte-Tooltips sind zweisprachig.
- **DownloadDialog, FilterBar, ActiveFilterBar, TopBar und SettingsDialog** weitgehend auf `L10n` umgestellt (Status, Queue, Filter-Optionen, Sortierung, Speicher-Hinweise).
- Version, README, Features, AppStream-Metadaten und Screenshots-Bezug auf `0.5.2` aktualisiert.

### Behoben / Robustheit
- Keine funktionalen Regressionen am Downloader-API-Vertrag; Unit-Tests rufen weiterhin `Downloader::…` auf (dünne Wrapper).

## [0.5.1]

### Behoben
- **Downloader & `yt-dlp`-Updater (`src/downloader.{hpp,cpp}`):**
  - `--no-simulate` und `--no-quiet` zusätzlich zu `--print after_move:…` übergeben, damit Statusmeldungen wie `[Merger]`/`[Fixup]` nicht unterdrückt werden.
  - Reguläre Ausdrücke für Video-IDs, SHA-256-Prüfsummen und Release-Tags auf `\A…\z` umgestellt sowie URL-Pfade/`v`-Parameter mit `QUrl::FullyEncoded` gelesen, damit angehängte `%0A`-Zeilenumbrüche oder Prozent-Kodierungen zuverlässig abgewiesen werden (analog `\A…\z` in `src/media.cpp` und `src/database.cpp`).
  - `isAllowedUpdateUrl()` lehnt nun `.`/`..`-Segmente, Backslashes sowie kodierte `%2e`/`%2f`/`%5c` in GitHub-Pfaden ab und prüft zusätzlich den normalisierten Pfad.
  - Update-Timeout und `cancelUpdate()` beenden nun sauber die gesamte Prozessgruppe inkl. kurzem `waitForFinished()`, und veraltete `QProcess`-Signale werden per Generationszähler ignoriert.
  - `fetchBinary()` prüft `flush()`/`error()` der temporären Datei; `fetchReleaseTag()` meldet fehlende TLS-/OpenSSL-Unterstützung klar vor dem Request; `installVerifiedBinary()` (SHA-256-Prüfung + `--version`-Check) läuft nun abbrechbar in einem Hintergrund-`std::jthread` (wird in `cancelUpdate()` und `stopAndWait()` sauber beendet).
  - `retryItem()` verhindert doppelte aktive Einträge derselben `videoId`; `startNext()` prüft vor jedem Start Bibliothek, `titleForVideoId()` und `ffprobe` erneut und iteriert per Schleife statt Rekursion.
  - `m_ytDlpVersion` wird bei Pfadwechsel sowie bei fehlgeschlagenem `--version`-Start geleert und gegen veraltete Prozess-Antworten abgesichert.
  - Ausgabedateien aus `FILMSPIND_FILE:` behalten führende/nachgestellte Leerzeichen im Dateinamen und werden über `QDir(targetDir).absoluteFilePath()` aufgelöst; `startProbeForActive()` nutzt `isLikelyUnmountedRemovable()`; `resetManagedYtDlp()` gibt eine passende Meldung aus, wenn keine System-Version vorhanden ist.
  - `setDownloadDirUrl()` akzeptiert nur noch lokale `file://`-URLs; `parseProgressLine()` prüft `std::isfinite()` auch für Byte-Zähler; doppelte `queueChanged()`-Signale in `enqueue()`/`removeItem()`/`clearFinished()` entfernt.
- **Thumbnails, Import, Bibliothek & Start (`src/thumbnails.cpp`, `src/importer.{hpp,cpp}`, `src/library.cpp`, `src/main.cpp`):**
  - Defekte oder nicht dekodierbare Sidecar-Thumbnails (z. B. `.webp` ohne Plugin) führen nun zum Fallback auf weitere Sidecar-Dateien bzw. `ffmpeg` statt zum Abbruch; der `ffmpeg`-Start pollt `stop_token`.
  - `isLikelyUnmountedRemovable()` erkennt auch `/media/<user>/<drive>` (via `QStorageInfo`-Mount-Vergleich, ohne `/media/<drive>`-Mounts zu beeinträchtigen) und wird mit `Downloader` geteilt; `Importer` überspringt defekte Symlinks/Verzeichnisse (`info.isFile()`).
  - `Library::importProbedMedia()` führt `addToPlaylist()` vor einem einzelnen `reload()` aus, meldet fehlgeschlagene Playlist-Zuordnungen im Statustext und liefert bei verschobenen Videos/Duplikaten die bestehende `videoId` (`Database::idByHash()`). `Library::open()` leert bei fehlgeschlagenem `mkpath()` den vorherigen Zustand; `Library::openSourceUrl()` begrenzt die URL-Länge auf 2048 Zeichen.
  - `--smoke-test` schreibt beim Beenden keine Fenstergeometrie oder Einstellungen mehr.
- **Oberfläche (`qml/`):**
  - Kanal-Tag-Vorschläge (`onSuggest`) werden bei bereits geöffnetem `SuggestionsDialog` zusammengeführt oder bei anderem offenen Modal-Dialog gepuffert und erst nach dessen Schließen angezeigt.
  - `onUpdateFinished` nutzt `updateStatusKind` und unterdrückt doppelte Toasts, solange *Downloads* oder *Einstellungen* geöffnet sind; `ToastOverlay` reduziert `bottomMargin` bei offenen Modalen.
  - `DownloadDialog.qml`: `Qt.callLater(syncPlaylistIndex)`, IME-Preedit-Check und Fehlerrahmen am URL-Feld, Scrollbar-Breite in der Warteschlange, `enabled: !updating` am Retry-Button, Zeilenumbruch statt Abschneiden beim Update-Status, schmalere Optionen-Leiste ab `460 px`, PlainText-Tooltips für gekürzte Pfade/Details sowie klarerer Tooltip für *yt-dlp laden*.
  - `AppButton.qml` rendert Tooltips einheitlich als `Text.PlainText`; `SettingsDialog.qml` erlaubt schrumpfende `yt-dlp`-Zeile und Umbruch beim Update-Status; fehlende Tooltips (`dlPill`, `VideoListRow`-Menü) und `maxWidth`/`maxHeight`-Defaults angeglichen.

### Geändert
- **Bereinigung:** Ungenutzte Methoden `Database::knownVideoIds()` und `Downloader::statusLabel(int)` entfernt; neues Theme-Token `Theme.warningSubtle` (`#2b2412`) ersetzt hartcodierte Farbwerte in `DownloadDialog.qml`.
- **Paketierung, CI & Tests:**
  - `packaging/appimage.sh` nimmt nun das Qt-Plugin `tls` mit (`svg;imageformats;tls`) und prüft bei `BUNDLE_YTDLP=1`, dass `yt-dlp` ein eigenständiges Zipapp- oder ELF-Binary ist (kein Distro-Wrapper-Skript).
  - Flatpak-Manifest ignoriert `build*` und `*.zip`; `.desktop`-Datei ergänzt `download;yt-dlp;`; `CMakeLists.txt` ergänzt `qml_clean`- und `unit_clean`-Fixtures; GitHub-CI führt zusätzlich `shellcheck` und YAML-Prüfung aus.
  - Neue Regressionstests für `%0A`-/`..`-/`inf`/`nan`-Eingaben, `--no-simulate`/`--no-quiet`, doppelte `retryItem()`-Aufrufe, defekte Sidecar-Thumbnails, `Library::importProbedMedia()`, `openSourceUrl()` und `SuggestionsDialog`-Merge; `ro-bin`-Test per `geteuid() != 0` abgesichert.
  - `README.md`, `README.en.md`, `Features.md`, AppStream-Metadaten und Screenshots auf Version `0.5.1` aktualisiert.

## [0.5.0]

### Neu
- **Integrierter YouTube-Downloader mit Warteschlange (`src/downloader.{hpp,cpp}`, `qml/DownloadDialog.qml`):**
  - Neuer Dialog **YouTube-Downloads** (`Ctrl+D` sowie eigener Button in der Sidebar mit Live-Zähler für aktive Einträge). Downloads laufen sequenziell im Hintergrund über externes `yt-dlp` (`QProcess`, ohne Shell), sodass du den Dialog schließen und normal weiter browsen, filtern, taggen und Playlists bearbeiten kannst.
  - Klickbare Fortschritts-Anzeige in der Statusleiste bei laufenden Downloads (öffnet den Dialog erneut) sowie Toast-Benachrichtigungen bei Abschluss.
  - Strenge URL-Prüfung (`https://`, nur `youtube.com` / `www.youtube.com` / `m.youtube.com` / `music.youtube.com` / `youtu.be`, kein Userinfo, nur Standardport), Kanonisierung auf `https://www.youtube.com/watch?v=<id>`, `--no-playlist` (nur Einzelvideos; reine Playlist-URLs werden klar abgewiesen), `--` vor der URL, keine freien Nutzer-Flags und keine Cookie-/DRM-/Paywall-Umgehung.
  - Fünf Qualitäts-Presets (*Beste Qualität*, *Full HD (1080p)*, *HD (720p)*, *SD (480p)*, *MP4-kompatibel*), konfigurierbarer Zielordner (Standard: `~/Videos/Filmspind`, sofort per `QSettings` gespeichert) und optionale direkte Zuordnung zu einer lokalen Playlist.
  - Live-Fortschritt (Prozent, Geschwindigkeit, ETA, Titel) via `--newline`, `--progress` und `--progress-template`, automatisches Mitladen von `.info.json` und Thumbnail-Sidecar, saubere Prozessgruppen-Beendigung (`setpgid`/`killpg`) inkl. `ffmpeg`-Kindprozess, Pfad-Prüfung innerhalb des Zielordners sowie Einzeln abbrechen, erneut versuchen, entfernen, *Erledigte leeren* und *Alle abbrechen*.
  - Direkter Einzeldatei-Import nach asynchroner `probe()`-Analyse (`Library::importProbedMedia()`), inkl. sofortiger Aufnahme in die gewählte Playlist und Kanalnamen-Tag-Vorschlag – ohne das gesamte Verzeichnis neu zu scannen.
  - Automatische Erkennung vorhandener JavaScript-Runtimes (`deno` als Standard; `node` und `quickjs`/`qjs` werden bei Bedarf automatisch per `--js-runtimes` übergeben) sowie Statusanzeige für `ffmpeg`.
- **Hybrider `yt-dlp`-Update-Button (`src/downloader.{hpp,cpp}`, `qml/SettingsDialog.qml`, `qml/DownloadDialog.qml`):**
  - Anzeige von `yt-dlp`-Version, Pfad, Quelle (*User-Binary*, *Beschreibbar*, *System/Paket*), `ffmpeg`- und JS-Runtime-Status sowie **Aktualisieren**- bzw. **Installieren**-Button (gesperrt während laufender Downloads).
  - Bei beschreibbarem Binary läuft `yt-dlp --update`. Bei schreibgeschützter Installation (z. B. Flatpak `/app/bin/yt-dlp` oder System-`/usr/bin/yt-dlp`), fehlendem `yt-dlp` oder Paketmanager-Sperre lädt Filmspind das neueste offizielle Release per HTTPS (Tag-Pinning, strenge Redirect-Allowlist `github.com/yt-dlp/yt-dlp/`, `release-assets.githubusercontent.com`, `objects.githubusercontent.com`, keine ignorierten TLS-Fehler), prüft die **SHA-256-Prüfsumme** gegen `SHA2-256SUMS`, testet die Ausführbarkeit (`--version`) und installiert atomar nach `$XDG_DATA_HOME/Filmspind/bin/yt-dlp`.
  - Option **Zurücksetzen** entfernt das benutzerverwaltete Binary und wechselt wieder auf die System-/Paket-Version.
- **Datenbank-Schema `v2` & Vorab-Duplikaterkennung (`src/database.{hpp,cpp}`, `src/media.{hpp,cpp}`, `qml/VideoDetailDialog.qml`):**
  - Automatische, transaktionale Migration `v1 → v2` (sowie `v0 → v1 → v2`) mit neuen Spalten `video_id` und `source_url` sowie partiellem Index `idx_videos_video_id` (`WHERE video_id <> ''`). Read-only-Datenbanken auf Schema `v2` bleiben weiterhin schreibfrei.
  - `probe()` übernimmt validierte `https://`-`webpage_url` sowie YouTube-`id` (bei passendem `extractor_key` bzw. YouTube-Host) aus `yt-dlp`-`.info.json`-Dateien.
  - Vor jedem Download prüft Filmspind `video_id` gegen die Bibliothek und die aktive Warteschlange und markiert bereits vorhandene Videos sofort als *Vorhanden*.
  - Im Video-Detaildialog erscheint bei hinterlegter `https://`-Quell-URL ein zusätzlicher Button zum Öffnen im Browser (`Library::openSourceUrl()`).
- **Paketierung (`packaging/io.github.filmspind.Filmspind.yml`, `packaging/appimage.sh`):**
  - Flatpak-Manifest um `--share=network` (ausschließlich für nutzergestartete Downloads/Updates) sowie gepinnte Module für `yt-dlp` (`2026.12.12`) und `deno` (`v2.9.9`, `x86_64` und `aarch64`) mit verifizierten SHA-256-Prüfsummen ergänzt.
  - `appimage.sh` unterstützt optional `BUNDLE_YTDLP=1` (kopiert `yt-dlp` direkt als ausführbare Datei nach `usr/bin/yt-dlp`).
- **Tests:**
  - Neue Offline-Testsuite `tests/test_downloader.cpp` mit lokalen Fake-`yt-dlp`-Skripten und injiziertem Update-Fetcher (URL-Validierung, Fortschritt/Fehler, Warteschlange & Playlist-Import, Abbruch, Vorab-Duplikat, hybrides Update via `--update` und SHA-256-geprüftem User-Binary-Fallback inkl. Prüfsumme-Fehler und Zurücksetzen).
  - Erweiterte Tests für Schema-Migration `v1 → v2`, `video_id`/`source_url` aus `.info.json`, `importProbedMedia()` und `Downloader`-QML-Anbindung.

### Geändert & Behoben
- **README-Darstellung (`README.md`, `README.en.md`):** Zentrierten GitHub-Header beibehalten, Hero- und alle 6 Unter-Screenshots (inkl. neuem `docs/screenshot-downloads.png`) auf reines Markdown (`![alt](pfad)`) in drei gleichmäßigen 2-Spalten-Tabellen ohne verzerrte `%`-Breiten (`width="100%"` / `width="60%"`) und ohne alleinstehende 1-Spalten-Tabelle umgestellt; CommonMark-Kantenfall `**16:9-Karten-**` in `README.md` zu `**16:9-Kartenansicht**` korrigiert.
- `AboutDialog.qml`, `ShortcutsDialog.qml`, `Features.md`, `README.md`, `README.en.md` und AppStream-Metadaten auf Version `0.5.0` aktualisiert.
- `CMakeLists.txt` bindet `Qt6::Network` (aus `qtbase`) ein; der `QNetworkAccessManager` wird erst bei explizitem Klick auf das Update verzögert angelegt.

## [0.4.2]

### Behoben
- **Thumbnail-Cache & `Image`-Aktualisierung:**
  - `Library::thumbnailUrl()` ersetzt das für `QtQuick.Image` wirkungslose `QPixmapCache::clear()` durch URL-Query-Versionierung (`?v=<epoch>-<hashEpoch>` via `QUrl::setQuery`, bei Epoche `0-0` unverändert). Beim Leeren des Caches, Wechseln des Cache-Verzeichnisses oder Entfernen eines Videos werden neu erzeugte Thumbnails zuverlässig statt veralteter GPU-/QML-Cache-Einträge geladen.
  - `ThumbnailCache` schreibt `ffmpeg`-Ausgaben nun mit `-nostdin` und `-f mjpeg` statt `-f image2` (keine Fehlinterpretation von `%` im Cache-Pfad als Bildsequenz-Muster, keine `-update 1`-Warnung) und setzt `tmpPath` ohne verkettetes `QString::arg()` zusammen (ebenso `uniquePlaylistName()` in `database.cpp`), damit `%1`–`%99` in Pfaden oder Playlist-Namen nicht umgeschrieben werden.
  - Die einmalige `ffmpeg`-Suche (`QStandardPaths::findExecutable`) wurde aus `ThumbnailCache::request()` (UI-Thread) unter Mutex in den Worker (`generateThumbnail()`) verschoben.
  - `ThumbnailCache::setCacheDir()` normalisiert nicht-leere Pfade auf `QDir(dir).absolutePath()` (gültige `file://`-URLs auch bei relativen Pfaden).
  - `saveScaledImage()` tauscht die Zielmaße der Vorskalierung bei `TransformationRotate90` (EXIF-Orientierung) und komponiert Sidecars mit Alpha-Kanal vor dem JPEG-Export auf `Theme.bgSurface` (`#141a22`) statt auf uninitialisiertes Schwarz.
  - Sidecar-, Cache- und Video-Prüfungen in `ThumbnailCache` sowie `sha256()`, `.info.json`-Lesen (`media.cpp`) und `Library::play()` prüfen nun gezielt mit `QFileInfo::isFile()` statt `exists()` (Verzeichnisse mit passendem Namen werden sauber übersprungen bzw. abgelehnt).
- **Fenster-Lebenszyklus & Qt-Quick-Stil (`src/main.cpp`, `qml/Main.qml`):**
  - `QQuickStyle::setStyle("Material")` wird nun gemäß Qt-Dokumentation *vor* `QApplication` aufgerufen.
  - `Main.qml` startet mit `visible: false`; `main.cpp` ruft `showMaximized()` bzw. `show()` erst nach dem Wiederherstellen von Größe und Maximiert-Zustand auf (kein initiales Flackern).
  - Normalgröße und Maximiert-Zustand werden über `visibilityChanged`/`widthChanged`/`heightChanged` mitgeführt (unter Ignorieren von `Hidden`/`Minimized` beim Schließen über das Fenster-X), statt erst in `aboutToQuit` abgefragt zu werden (wo `visibility()` bereits `Hidden` ist).
  - Sicherheits-Timeout von `--smoke-test` auf `3000 ms` erhöht (robuster unter Software-Rendering / langsamen Runnern).
- **Medien-Analyse, Importer & Export (`src/media.cpp`, `src/importer.cpp`):**
  - `probe()` wartet beim Start von `ffprobe` in einer kurzen Poll-Schleife und prüft `std::stop_token` sowie das Gesamt-Timeout, sodass Abbrüche auch bei langsamem Prozessstart sofort greifen.
  - Negative `size`-, `width`- und `height`-Werte aus Metadaten werden auf `>= 0` geklemmt.
  - Der M3U/M3U8-Export nutzt `std::llround` und klemmt endliche positive Dauern auf `1e12` (kein UB mehr bei extremen `double`-Werten wie `1e100`).
  - `Importer` nutzt `qsizetype` für Zähler/Schleifen (behebt `-Wconversion`/`-Wsign-conversion`) und sortiert gefundene Dateien deterministisch (`files.sort()`).
- **Datenbank & Bibliothek (`src/database.cpp`, `src/library.{hpp,cpp}`):**
  - `Database::open()` prüft vor `PRAGMA journal_mode = WAL` zusätzlich, ob das übergeordnete Verzeichnis beschreibbar ist (`dirInfo.isWritable()`).
  - `Database::hasRequiredSchemaObjects()` prüft nun alle 14 erforderlichen Schema-Objekte (5 Basistabellen + `fts` + 5 Indizes + 3 Trigger); `Database::migrate()` lehnt `user_version < 0` ab, meldet fehlende Kerntabellen auf Schema v1 explizit und baut `fts` nur bei fehlender Tabelle neu auf (`rebuildFts = !tableExists("fts")`).
  - `migrateToV1()` entfernt Kommas aus Alt-Tags vor dem Übernehmen; alle 8 bislang ungeprüften `QSqlQuery::prepare()`-Aufrufe prüfen nun ihren Rückgabewert.
  - `Database::batchInsert()` ergänzt `AND path<>?` beim Pfad-Update (unveränderte Pfade zählen nicht mehr als `moved`) und sammelt in `newChannels` den exakten (nicht-getrimmten) Kanalnamen, sodass `tagChannel()` ihn auch bei Rand-Leerzeichen findet.
  - Pauschales `INSERT OR IGNORE` in `addTag()`, `tagChannel()`, `renameTag()` und `addToPlaylist()` wurde durch gezieltes `ON CONFLICT(...) DO NOTHING` ersetzt (Foreign-Key-Fehler werden nicht mehr verschluckt).
  - `createPlaylist()`, `renamePlaylist()` (inkl. Fehler bei 0 geänderten Zeilen) und `moveInPlaylist()` (Transaktion bereits *vor* dem `SELECT`, `qsizetype`) laufen nun vollständig innerhalb von `ScopedTransaction` mit geprüften `exec()`-Aufrufen.
  - `Library::open()` räumt bei fehlgeschlagenem Öffnen veralteten Modell-/Metadaten-Zustand via `clearState()` ab und setzt `progress` nach abgebrochenem Import auf `0.0` zurück; `importFolder()` prüft `m_db.isOpen()`.
  - `Library::addTag()`/`removeTag()` nutzen `hasParsedTags()` (mit `std::ranges::any_of`) statt `!m_filter.tags.isEmpty()` (keine unnötigen Voll-Resets bei leeren Komma-Listen).
  - `Library::move()` prüft `from >= 0 && (delta == 1 || delta == -1)` *vor* `from + delta` (kein Signed-Overflow bei `INT_MIN`/`INT_MAX`).
  - `formatStatsLine()` prüft `std::isfinite` / `>= 0` und skaliert konsistent zu `Format.qml` über `B`, `KiB`, `MiB`, `GiB`, `TiB`.
  - `Library::status()`, `statusKind()` und `stats()` liefern `const QString&` zurück (`Q_PROPERTY`-Getter; `Q_INVOKABLE libraryPath()` bleibt wegen Qt-6-QML-Rückgabesemantik bewusst Rückgabe per Wert).
- **QML-Korrektheit, Sicherheit & Layout:**
  - Dynamische Tooltips (`ActiveFilterBar`, `FilterBar`, `Sidebar`) verwenden nun explizit `textFormat: Text.PlainText` im `contentItem` (verhindert HTML-Interpretation durch `Qt::AutoText`).
  - `Format.qml` ergänzt `isFinite`-Prüfungen (`formatDuration`, `formatHoursLong`, `formatSize`, `withAlpha`), validiert Hex-Farben in `withAlpha()` (`#RRGGBB`/`#RRGGBBAA`) und bietet `Format.hasKey()` (`Object.prototype.hasOwnProperty.call`), um Kollisionen mit `Object.prototype`-Schlüsseln (z. B. `toString`, `constructor`) in `Icons`, `FilterBar`, `VideoDetailDialog`, `SuggestionsDialog` und `StatsDialog` auszuschließen.
  - `Main.qml`: schließt `contextMenu` bei `videoRemoved`, klemmt `grid.cellWidth` auf `>= 100`, lässt `stats`- und `status`-Label in der Statusleiste sauber mit `fillWidth`/`elide` teilen und bricht den Untertitel im Drop-Overlay um.
  - `StatsDialog`: dedupliziert identisch gekürzte Kanalnamen auf `BarCategoryAxis`, begrenzt/kürzt lange `tagPill`-Einträge und bündelt doppelte `refresh()`-Signale via `Qt.callLater()`.
  - `VideoDetailDialog`: nutzt `detailScroll.availableWidth`, kürzt lange Kanalnamen, Tag- und Vorschlags-Chips, markiert `tagField` bei Fehlern mit `Theme.danger` und verwendet ein internes Platzhalter-`Label` in `descArea`.
  - `SuggestionsDialog`: nutzt `sugScroll.availableWidth`, kürzt lange Kanal-Chips und zeigt getrimmte Namen an (während intern der exakte Kanalname übergeben wird).
  - `Sidebar`: zieht bei sichtbarer `plScroll`-Scrollbar 10 px von der `plRow`-Breite ab; `TopBar`: leicht mehr Spielraum im Kompakt-Layout; `VideoContextMenu`: `-64 px` Textbreite bei Einträgen mit `subMenu`; `VideoCard` & `VideoListRow`: `visible: opacity > 0.01` auf dem Hover-Overlay; `ActiveFilterBar`: `Boolean(...)` für `hasChips`.
  - `SettingsDialog`, `ShortcutsDialog`, `AboutDialog`, `TagManagerDialog`, `AppDialogs`, `SuggestionsDialog`, `StatsDialog`, `Main`: Zeilenumbruch/Elide für schmale Dialogbreiten, doppeltes `refresh()` in `SettingsDialog` entfernt, konsistente 4-Leerzeichen-Einrückung in den `ScrollView`-Spalten sowie einheitliche `Schließen`-Tooltips auf allen Schließen-Buttons.

### Geändert & Verbessert
- **Build, CI, Paketierung, Tests & Dokumentation:**
  - `CMakeLists.txt`: Version `0.4.2`, isolierte `XDG_{DATA,CONFIG,CACHE}_HOME`-Verzeichnisse auch für die Tests `qml` und `unit`.
  - `.github/workflows/ci.yml`: `sh -n packaging/appimage.sh` ergänzt und `appstreamcli validate --no-net --override url-homepage-missing=info` gesetzt (behebt Exit-Code 3 bei fehlender öffentlicher Homepage-URL).
  - `packaging/appimage.sh`: prüft `[ -f CMakeLists.txt ]` vor dem Start und dokumentiert optionales `ffmpeg` auf dem Zielsystem; `packaging/io.github.filmspind.Filmspind.yml`: Hinweis zu `ffprobe` und optionalem `ffmpeg` ergänzt; `packaging/io.github.filmspind.Filmspind.metainfo.xml`: `side="longest"` an `display_length` und Release-Eintrag `0.4.2`.
  - Neue Regressionstests in `tests/test_{media,database,thumbnails,library}.cpp` und `tests/qml/tst_filter.qml` (u. a. M3U `1e100`, `>16 MiB`- & Verzeichnis-`.info.json`, Verzeichnis-`sha256`, negative Maße, Read-only-Verzeichnis-DB, `user_version=-1`, fehlende v1-Kerntabelle, ungetrimmter Kanal, unveränderter `moved`-Zähler, FK-Fehler bei `addTag`, v0-Komma-Tag, `renamePlaylist` mit unbekannter ID, Verzeichnis-Sidecar, Alpha-PNG auf `#141a22`, `%` im `cacheDir` mit Fake-`ffmpeg`, absolutes `setCacheDir`, `thumbnailUrl`-Cache-Busting, fehlgeschlagenes `open()`, `importFolder()` vor `open()`, `move()` mit `INT_MIN`/`INT_MAX`, `Format`- und `Object.prototype`-Schlüssel).
  - `README.md`, `README.en.md`, `Features.md` und alle 6 Screenshots in `docs/` auf `0.4.2` aktualisiert.

## [0.4.1]

### Behoben
- **Playlists & Filter:**
  - Das Löschen einer *anderen* Playlist setzt die aktuell angezeigte Playlist nicht mehr zurück (`AppDialogs.playlistDeleted(playlistId)` und `FilterBar.playlistMissing()`).
  - *Alle zurücksetzen* in `ActiveFilterBar` leert nur noch Suche und aktive Filter-Chips (`resetFiltersOnly()`), statt die aktuelle Sidebar-Ansicht oder Playlist zu verlassen.
  - Das Umsortieren von Playlist-Einträgen im Kontextmenü ist bei aktiven Filtern oder Suche deaktiviert (`Library.playlistFiltered`); `Library::move()` lädt bei gesetzten Filtern sauber nach, statt Modellzeilen zu desynchronisieren.
  - `FilterBar` stoppt `tagTimer` erst *nach* dem programmatischen Setzen von `tagsField.text`, `TopBar.clearSearch()` analog `debounce` – keine verspäteten Doppel-Abfragen mehr.
  - `FilterBar.activeFilterCount` orientiert sich an `debouncedTags` und ignoriert leere Einträge (z. B. `","`); `activeChips` dedupliziert Tags case- und NFC-unabhängig; `setChannelFilter()` trimmt Kanalnamen nicht mehr; `onChannelItemsChanged` ruft `syncChannelIndex()` über `Qt.callLater()` auf.
- **Modale Dialoge, Tastenkürzel & Drag & Drop:**
  - Globale Tastenkürzel (`Ctrl+F/I/B/G/L/,/1/2/3`, `F1`, `Escape`) und `DropArea` sind bei offenen modalen Dialogen, Dateidialogen oder Kontextmenüs gesperrt (`Main.modalOpen` inkl. `AppDialogs.anyOpen`).
  - `Left`/`Right` im `VideoDetailDialog` reagieren nicht mehr bei geöffneten Untermenüs, `ColorDialog` oder übergeordneten modalen Dialogen.
  - `TagManagerDialog` schließt Umbenennen-/Lösch-Dialoge nur noch bei Erfolg, zeigt einen direkten Hinweis bei Kommas, nutzt `parent: Overlay.overlay` und `Qt.callLater()` für Fokus/Auswahl.
  - `SuggestionsDialog.adoptAll()` markiert nur die tatsächlich erfolgreich übernommenen Kanäle (Rückgabewert `QStringList` von `Library::tagChannels()`) und verwendet korrekten Singular/Plural.
  - `VideoContextMenu` und `VideoDetailDialog` werten `Library::PlaylistAddResult` (`PlaylistAdded` / `PlaylistAlreadyExists` / `PlaylistAddError`) aus, sodass Datenbankfehler keinen falschen „Bereits in …“-Toast mehr erzeugen.
  - `Main.qml` nutzt `Library.statusKind` (`info` / `success` / `warning` / `error`) für Abschluss-Toasts nach dem Import.
  - `ColorDialog`-Ausgaben werden über `Format.toOpaqueHex()` auf striktes `#rrggbb` normalisiert (passend zu `Database::isValidHexColor()`).
  - `Library::firstDirectoryUrl()` gibt nun ein `QUrl` zurück (vermeidet doppelte Prozent-Kodierung bzw. Probleme bei `#`/`%` in Ordnernamen).
- **Datenbank, Medien-Analyse & Export:**
  - `Database::migrate()` überspringt DDL-Anweisungen auf bereits aktuellen Datenbanken (sofern alle erforderlichen Tabellen und Trigger vorhanden sind) und verwendet `CREATE TRIGGER IF NOT EXISTS`; `Database::open()` schließt bei ungültigem Treiber sauber und prüft Schreibrechte vor `PRAGMA journal_mode = WAL`.
  - `Database::stats().totalSize` nutzt `coalesce(sum(size), 0)` (kein `NULL`-Wert bei leerer Datenbank); `Database::batchInsert()` setzt `duplicates = 0` bei fehlgeschlagenem Commit und nutzt `nonNull()`; `Database::renameTag()` prüft `delOld.numRowsAffected() > 0`.
  - `Database::isValidHexColor()` akzeptiert strikt `#RRGGBB` (ohne 8-stelliges Alpha).
  - `src/media.cpp`: Endlichkeitsprüfung (`std::isfinite`) in `parseFrameRate()`, `parseDuration()` und M3U-Export, UB-freies `streamRotation()`, korrektes Escapen von `\n` im CSV-Export, absolut aufgelöste Pfade für `ffprobe -i` (Schutz gegen führendes `-`) und `sha256()`, 16-MiB-Obergrenze für `.info.json`-Dateien sowie robuste Leseschleife in `sha256()`.
- **Thumbnails, Importer & Lebenszyklus:**
  - `ThumbnailCache` verwendet Generationszähler (`m_generation`), Abbruchverfolgung für aktive Hashes (`remove()` bereinigt Queue und laufenden Job), eindeutige `.jpg.part`-Zwischendateien mit atomarem `std::rename` unter Mutex und erneute Cache-Prüfung im `ready`-Signal.
  - `ffmpeg`-Extraktion nutzt absolute Pfade, `std::isfinite(duration)`, `-c:v mjpeg` und `scale=min(480\,iw):min(270\,ih):force_original_aspect_ratio=decrease` (korrekte Proportionen ohne Hochskalieren).
  - `Library` bündelt `thumbnailsChanged` über einen 40-ms-Timer und leert bei `clearThumbnailCache()` zusätzlich `QPixmapCache`; `open()` stoppt zuerst laufende Importe und setzt `cacheDir` erst nach erfolgreichem DB-Open; `revealInFileManager()` ignoriert `":memory:"`.
  - `Importer` ergänzt `stopAndWait()` (auch im Destruktor), schützt alle queued Signals mit `m_session` und unterdrückt `scanFinished` nach Abbruch.
  - `src/main.cpp`: deklariert `QSettings` vor `QQmlApplicationEngine`, speichert `viewMode`/`sidebarCollapsed`/`cardDensity` direkt bei Änderung über einen 0-ms-Single-Shot-`QTimer`, überspringt `Maximized` und `FullScreen` beim Sichern der Fenstergröße und bevorzugt deutsche Qt-Übersetzungen vor dem System-Locale.

### Geändert & Verbessert
- **Oberfläche & Theme:**
  - `FilterBar`: `ODER`-Checkbox im einheitlichen Dark-Studio-Stil; Chip-Farben nutzen `Theme.*` statt harter Hex-Werte; gebündelte Filter-Updates (`beginBatch()`/`endBatch()`) vermeiden unnötige Mehrfach-Abfragen.
  - `ActiveFilterBar`: lange Chip-Werte werden begrenzt und mit Ellipsis gekürzt (inkl. Tooltip); *Alle zurücksetzen* prüft zusätzlich `hasChips`.
  - `TopBar`: Suchfeld über die gesamte Höhe anklickbar inkl. `preeditText`-Beachtung; Tooltip der deaktivierten Sortierbox in Playlists über Wrapper-`HoverHandler`; kompakteres Layout für schmale Fensterbreiten (~644–670 px).
  - `AppComboBox`: `availableWidth - 6` für Delegates, `popup.margins: 6` und `textFormat: Text.PlainText` im `contentItem`.
  - `VideoCard` & `VideoListRow`: `HoverHandler` hält den Hover-Zustand auch über Tag-Chips stabil.
  - `VideoDetailDialog`, `AboutDialog`, `StatsDialog`, `SettingsDialog`, `ShortcutsDialog`, `AppDialogs`: einheitliche `AppButton`-Nutzung, `AppScrollBar` (inkl. Beschreibungsfeld und *Über*), saubere `ScrollView`-Wrapper-`Item`s, Live-Aktualisierung in *Statistiken* und *Einstellungen*, `Theme.*`-Diagrammfarben, `Space` + *Suche leeren* in *Tastenkürzel*, an die Fensterbreite geklemmte Modalbreiten, gestylter Leer-Eintrag im Playlist-Menü, rechter Scrollbar-Abstand in `listView` (`Main.qml`) und `TagManagerDialog`.
  - `Icons.qml`: interne `strokes`/`fills`-Tabellen ausgelagert und Data-URIs / `cornerMask` gecacht.
  - Einheitliche Singular-/Plural-Texte im Import-Status, bei Tag-Vorschlägen und beim Löschen.
- **Build, Tests, Paketierung & Dokumentation:**
  - `CMakeLists.txt`: Version `0.4.1`, `QT_QUICK_BACKEND=software` für `smoke` und `qml`, getrennte `SMOKE_DIR/{data,config,cache}`-Verzeichnisse, eigenes `XDG_CACHE_HOME` für `unit`, präzise Fehlermeldung bei fehlendem `Catch2 v3` bzw. `Qt6::Test`.
  - `CMakePresets.json` & `.github/workflows/ci.yml`: `release`-Preset setzt `BUILD_TESTING: OFF` direkt.
  - `packaging/`: `display_length` in `metainfo.xml` auf `880` angeglichen + Release-Eintrag `0.4.1`; `StartupWMClass=io.github.filmspind.Filmspind` in `.desktop`; erweiterte `skip`-Liste im Flatpak-Manifest (`.cache`, `.vscode`, `.idea`, `*.user`, `compile_commands.json`); automatisches `trap`-Aufräumen in `appimage.sh` (mit `CLEAN_BUILD=0` abschaltbar).
  - Neue Regressionstests in `tests/test_{media,database,thumbnails,library}.cpp` und `tests/qml/tst_filter.qml`.
  - `README.md`, `README.en.md`, `Features.md`, `AboutDialog.qml` und alle 6 Screenshots in `docs/` auf `0.4.1` aktualisiert.

### Entfernt
- Ungenutzte Token/Helfer entfernt: `Theme.bgOverlay`, `Theme.warningSubtle`, `Theme.purpleSubtle`, `Icons.eye`, `Icons.upload`, `Format.escapeMnemonic()`.

## [0.4.0]

### Hinzugefügt
- Wiederverwendbares Dark-Studio-Komponentensystem (`AppButton`, `AppComboBox`, `AppScrollBar`, `ActiveFilterBar`, `ToastOverlay`) sowie 15 zusätzliche SVG-Icons in `Icons.qml`.
- Neuer Einstellungsdialog (`SettingsDialog`, `Ctrl+,`) für Standard-Ansicht, Kartendichte, Sidebar-Zustand, Speicherpfade der Datenbank sowie Thumbnail-Cache-Statistik und -Leeren.
- Neuer Tastenkürzel-Dialog (`ShortcutsDialog`, `F1`) mit kompakter Übersicht aller Shortcuts und Maus-Aktionen.
- Einklappbare Navigations-Sidebar (`Ctrl+B`, 236 ↔ 64 px) mit Live-Zählern für *Top bewertet* und jede Playlist (weichen beim Hover elegant den Bearbeiten-/Löschen-Buttons).
- Aktive-Filter-Chips (`ActiveFilterBar`) mit einzelnem Entfernen und globalem *Alle zurücksetzen* – auch bei geschlossenem Filter-Panel sichtbar.
- Karten-Dichteregler (`S` / `M` / `L` – *Kompakt*, *Normal*, *Groß*) in Statusleiste und Einstellungen, dauerhaft gespeichert in `filmspind.ini` zusammen mit `sidebarCollapsed`.
- Direktes Umschalten des Gesehen-Status per 1-Klick auf Karte und Listen-Zeile sowie Klick auf Kanalname oder Tag-Pill zum sofortigen Filtern.
- Vor-/Zurück-Navigation (`‹` / `›`, Pfeiltasten `←` / `→`, Positionsanzeige `1 / N`), Playlist-Auswahlmenü und klickbarer Kanalname im Detaildialog.
- Dezente Toast-Benachrichtigungen für Quick-Aktionen (Gesehen, Playlist, Pfad kopiert, Import abgeschlossen, Export, Cache geleert).
- Drag & Drop von Video-Ordnern direkt ins Hauptfenster inklusive visuellem Drop-Overlay.
- Weitere Tastenkürzel: `Ctrl+B` (Sidebar), `Ctrl+G` (Karten), `Ctrl+L` (Liste), `Ctrl+,` (Einstellungen), `Ctrl+1/2/3` (Schnell-Ansichten), `F1` (Tastenkürzel) und `Esc` (Suchfeld leeren bzw. Filter schließen).
- C++-Erweiterungen: `topRatedCount` und Playlist-Videoanzahl (`n`) in `Database`, `ThumbnailCache::stats()`, sowie `revealInFileManager()` (ordnerfähig), `thumbnailCacheInfo()`, `libraryPath()`, `prettyPath()` und `firstDirectoryUrl()` in `Library`.

### Geändert
- Dark-Studio-Farbpalette (`Theme.qml`) mit feiner abgestuften Oberflächen-, Popup-, Rahmen- und Akzent-Tokens verfeinert.
- Alle verbleibenden Standard-Material-Dialoge und -Popups (`VideoContextMenu`, `AppDialogs`, `SuggestionsDialog`, `TagManagerDialog`, Fehlerdialog sowie alle Dropdowns und Scrollbars) auf das einheitliche Dark-Studio-Design umgestellt.
- Filter-Panel öffnet und schließt nun weich animiert; Suchfeld reagiert auf `Esc` zum Leeren und Fokus-Entfernen.
- Kartenansicht ergänzt eine dezente grüne Abschlusslinie bei gesehenen Videos; Listenansicht nutzt einen festen Auflösungs-Slot und ein `+N`-Badge ab mehr als 4 Tags.
- Dokumentation (`README.md`, `README.en.md`, `Features.md`) und Screenshots unter `docs/` (inkl. Einstellungsdialog) auf `0.4.0` aktualisiert.

### Behoben
- `Library::rate()` aktualisiert nun `topRatedCount` unmittelbar; `addToPlaylist()`, `removeFromPlaylist()` und `deleteVideo()` aktualisieren die Playlist-Zähler sofort.
- `revealInFileManager()` öffnet übergebene Verzeichnisse direkt statt ihres Elternordners.
- Eck-Masken (`cornerMask`) in der Listenansicht vermeiden graue Rahmen-Artefakte beim Hover durch direkte Bindung an die nicht-animierte Zielfarbe.

## [0.3.0]

### Hinzugefügt
- Asynchroner Thumbnail-Cache (`src/thumbnails.{hpp,cpp}`) unter `$XDG_CACHE_HOME/Filmspind/thumbs` mit `std::jthread`, `yt-dlp`-Sidecar-Laden (`.webp`/`.jpg`/`.png`), optionalem `ffmpeg`-Fallback und atomarem Schreiben (`QSaveFile`).
- Linke Navigations-Sidebar (`Sidebar.qml`), einzeilige Kopfleiste (`TopBar.qml`), ausklappbares Filter-Panel (`FilterBar.qml`) mit Zähler-Badge sowie umschaltbare 16:9-Karten- und Listenansicht (gespeichert in `filmspind.ini`).
- Moderner „Über Filmspind“-Dialog (`AboutDialog.qml`) mit App-Icon, Version, Entwicklerangabe, Lizenzhinweis und X-Link.
- Zweisprachige Dokumentation (`README.md`, `README.en.md`) mit Screenshots unter `docs/` sowie formatierte `LICENSE.md` (GNU GPL-3.0-or-later).
- Catch2-Unit-Tests für `ThumbnailCache` (`tests/test_thumbnails.cpp`).

### Geändert
- Komplette Neugestaltung im dunklen Studio-Look mit Design-Tokens (`Theme.qml`) und SVG-Vektor-Icons (`Icons.qml`, `Icon.qml`).
- Überarbeiteter Detaildialog (16:9-Banner, Metadaten-Kacheln, Tag-Pills) und Statistikdialog (3 KPI-Karten, dunkler Chart-Hintergrund, Tag-Wolke).
- Tastatur-Fokusrahmen wird gezielt erst bei Tastaturnavigation eingeblendet.
- `ci.yml` um `qtimageformats` und `packaging/appimage.sh` um `EXTRA_QT_PLUGINS` (`svg;imageformats`) erweitert; `metainfo.xml` auf `0.3.0` aktualisiert.

### Entfernt
- Veraltete `qml/AppToolBar.qml` (ersetzt durch `TopBar.qml`) und unformatierte `LICENSE` (ersetzt durch `LICENSE.md`).

## [0.2.0]

### Hinzugefügt
- Abbrechbarer Batch-Import mit detaillierter Zusammenfassung und Schutz vor Pfad-Updates bei abgesteckten Wechselmedien.
- Globale Tag-Verwaltung (Umbenennen inkl. Zusammenführen, Löschen, freie Farbauswahl), Playlist-Umbenennung und Entfernen von Videos aus der Bibliothek.
- Klickbare 5-Sterne-Bewertung, kopierbarer Dateipfad, *Im Dateimanager zeigen*, Bewertungsfilter *Unbewertet*, *Alle übernehmen* bei Kanal-Vorschlägen und lückenlose 12-Monats-Zeitreihe.
- Neues Filmspind-Icon (SVG + 256×256-PNG), `LICENSE`, `metainfo.xml`, `CMakePresets.json`, gehärtetes `appimage.sh` und GitHub-Actions-CI.
- Umfangreiche Catch2-Unit-Tests (`media`, `database` inkl. v0→v1-Migration, `library`) und `Qt6::QuickTest`-Suite.

### Geändert
- Modulare Aufteilung in `media`, `database`, `importer` und `library` (C++) sowie spezialisierte QML-Komponenten mit gezielten Model-Updates und gecachten Filter-Listen.
- Automatische Datenbank-Migration auf Schema v1 mit Foreign Keys (`ON DELETE CASCADE`), Indizes, FTS5-Triggern und Unicode-normalisiertem Tag-Matching (`t_norm`).
- Flatpak-Manifest auf `org.kde.Platform` 6.11 aktualisiert; Exportformate (JSON, M3U, CSV) standardkonform erweitert.
- Dynamische, modale Dialoggrößen, grafische Fehlerdialoge (`QMessageBox`) statt `qFatal` beim Start sowie Persistenz von Fenstergröße und Maximiert-Zustand.

### Behoben
- FTS5-Syntaxfehler bei Whitespace, stummes Verschlucken von Suchfehlern und 30-s-Wartezeiten von `ffprobe` beim Abbruch.
- Cover-Bilder (`attached_pic`), Stream-Rotation und `r_frame_rate`-Fallback beim Auslesen von Videometadaten.
- Fehleranfälliges `exportTo()` bei Punkten im Ordnernamen, leere `tagChannel()`-Aufrufe und ungeclampte Bewertungen in `rate()`.

## [0.1.0]

### Hinzugefügt
- Erste MVP-Version von Filmspind mit lokalem SQLite-Archiv, FTS5-Suche, Tags, Playlists und Import.
