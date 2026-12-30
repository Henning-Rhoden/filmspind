pragma Singleton

import QtQuick

QtObject {
    // "de" | "en" — set from Main / Settings via QSettings
    property string language: "de"

    readonly property bool isEnglish: language === "en"

    function t(deText, enText) {
        // Explicit dependency so property bindings using t() refresh on language change
        const _lang = language
        return _lang === "en" ? (enText || deText) : deText
    }

    // Common verbs / navigation
    readonly property string close: t("Schließen", "Close")
    readonly property string cancel: t("Abbrechen", "Cancel")
    readonly property string save: t("Speichern", "Save")
    readonly property string deleteLabel: t("Löschen", "Delete")
    readonly property string settings: t("Einstellungen", "Settings")
    readonly property string about: t("Über Filmspind", "About Filmspind")
    readonly property string shortcuts: t("Tastenkürzel", "Keyboard shortcuts")
    readonly property string search: t("Suchen…", "Search…")
    readonly property string importFolder: t("Ordner importieren", "Import folder")
    readonly property string importFolderTitle: t("Video-Ordner importieren", "Import video folder")
    readonly property string exportDialogTitle: t("Aktuelle Ansicht exportieren", "Export current view")
    readonly property string dropImportHint: t("Unterordner und yt-dlp-Metadaten werden automatisch erfasst.",
                                               "Subfolders and yt-dlp metadata are detected automatically.")
    readonly property string downloads: t("Downloads", "Downloads")
    readonly property string allVideos: t("Alle Videos", "All videos")
    readonly property string unwatched: t("Ungesehen", "Unwatched")
    readonly property string topRated: t("Top bewertet", "Top rated")
    readonly property string checkFiles: t("Bestand prüfen", "Check files")
    readonly property string checkFilesTip: t("Prüft, ob alle Videodateien noch vorhanden sind",
                                            "Checks whether all video files still exist")
    readonly property string fileStatus: t("Dateistatus", "File status")
    readonly property string fileMissing: t("Datei fehlt", "File missing")
    readonly property string undo: t("Rückgängig", "Undo")
    readonly property string removedOneToast: t("Video aus der Bibliothek entfernt.",
                                                  "Video removed from library.")
    readonly property string removedManyToast: t("%1 Videos aus der Bibliothek entfernt.",
                                                  "%1 videos removed from library.")
    readonly property string restoredOneToast: t("Video wiederhergestellt.", "Video restored.")
    readonly property string restoredManyToast: t("%1 Videos wiederhergestellt.", "%1 videos restored.")
    readonly property string playlists: t("Playlists", "Playlists")
    readonly property string anyChannel: t("Alle Kanäle", "Any channel")
    readonly property string tags: t("Tags", "Tags")
    readonly property string stats: t("Statistiken", "Statistics")
    readonly property string resetFilters: t("Filter zurücksetzen", "Reset filters")
    readonly property string clearAllFilters: t("Alle zurücksetzen", "Clear all")
    readonly property string emptyHint: t("Passe Suche, Filter oder die gewählte Ansicht an.",
                                          "Adjust search, filters, or the selected view.")
    readonly property string openQueue: t("Download-Warteschlange öffnen", "Open download queue")
    readonly property string largeCards: t("Große Karten", "Large cards")
    readonly property string normalCards: t("Normale Karten", "Normal cards")
    readonly property string compactCards: t("Kompakte Karten", "Compact cards")

    // Top bar
    readonly property string searchPlaceholder: t("Suchen … (#tag filtert)", "Search … (#tag filters)")
    readonly property string filter: t("Filter", "Filter")
    readonly property string filterShow: t("Filter einblenden", "Show filters")
    readonly property string filterHide: t("Filter ausblenden", "Hide filters")
    readonly property string playlistSortHint: t("In Playlists gilt die eigene Reihenfolge.",
                                                "Playlists use their own order.")
    readonly property string gridViewTip: t("Kartenansicht (Ctrl+G)", "Card view (Ctrl+G)")
    readonly property string listViewTip: t("Listenansicht (Ctrl+L)", "List view (Ctrl+L)")
    readonly property string exportView: t("Aktuelle Ansicht exportieren", "Export current view")
    readonly property string sidebarShow: t("Seitenleiste einblenden (Ctrl+B)", "Show sidebar (Ctrl+B)")
    readonly property string sidebarHide: t("Seitenleiste einklappen (Ctrl+B)", "Collapse sidebar (Ctrl+B)")
    readonly property string sortImport: t("Importdatum", "Import date")
    readonly property string sortTitle: t("Titel", "Title")
    readonly property string sortChannel: t("Kanal", "Channel")
    readonly property string sortDuration: t("Dauer", "Duration")
    readonly property string sortRating: t("Bewertung", "Rating")

    // Filter bar labels / options
    readonly property string channel: t("Kanal", "Channel")
    readonly property string tag: t("Tag", "Tag")
    readonly property string duration: t("Dauer", "Duration")
    readonly property string resolution: t("Auflösung", "Resolution")
    readonly property string status: t("Status", "Status")
    readonly property string rating: t("Bewertung", "Rating")
    readonly property string period: t("Zeitraum", "Period")
    readonly property string tagsComma: t("Tags, mit Komma", "Tags, comma-separated")
    readonly property string orLabel: t("ODER", "OR")
    readonly property string orTip: t("Mindestens einer der Tags muss passen (sonst alle).",
                                      "Match any selected tag (otherwise all).")
    readonly property var durationLabels: [
        t("Jede Dauer", "Any duration"),
        t("< 5 min", "< 5 min"),
        t("5–20 min", "5–20 min"),
        t("≥ 20 min", "≥ 20 min")
    ]
    readonly property var resLabels: [
        t("Jede Auflösung", "Any resolution"),
        t("≥ 720p", "≥ 720p"),
        t("≥ 1080p", "≥ 1080p"),
        t("≥ 2160p", "≥ 2160p")
    ]
    readonly property var seenLabels: [
        t("Alle Status", "Any status"),
        t("Gesehen", "Watched"),
        t("Ungesehen", "Unwatched")
    ]
    readonly property var fileStatusLabels: [
        t("Alle Dateien", "Any file"),
        t("Vorhanden", "Available"),
        t("Fehlt", "Missing")
    ]
    readonly property var starLabels: [
        t("Jede Bewertung", "Any rating"),
        t("Unbewertet", "Unrated"),
        t("≥ 1 ★", "≥ 1 ★"),
        t("≥ 2 ★", "≥ 2 ★"),
        t("≥ 3 ★", "≥ 3 ★"),
        t("≥ 4 ★", "≥ 4 ★"),
        t("5 ★", "5 ★")
    ]
    readonly property var ageLabels: [
        t("Jedes Datum", "Any date"),
        t("7 Tage", "7 days"),
        t("30 Tage", "30 days"),
        t("1 Jahr", "1 year")
    ]
    readonly property var sortLabels: [
        t("Importdatum", "Import date"),
        t("Titel", "Title"),
        t("Kanal", "Channel"),
        t("Dauer", "Duration"),
        t("Bewertung", "Rating")
    ]

    // Downloads dialog
    readonly property string youtubeDownloads: t("YouTube-Downloads", "YouTube downloads")
    readonly property string closeDownloadsContinue: t("Schließen (Downloads laufen weiter)",
                                                       "Close (downloads keep running)")
    readonly property string pickDownloadDir: t("Download-Zielordner wählen", "Choose download folder")
    readonly property string needYoutubeUrl: t("Bitte eine YouTube-Video-URL einfügen.",
                                               "Please paste a YouTube video URL.")
    readonly property string queuedOk: t("Zur Warteschlange hinzugefügt", "Added to queue")
    readonly property string downloadStartFailed: t("Download konnte nicht gestartet werden.",
                                                    "Could not start download.")
    readonly property string ytdlpMissing: t("yt-dlp fehlt", "yt-dlp missing")
    readonly property string ytdlpReady: t("yt-dlp bereit", "yt-dlp ready")
    readonly property string ffmpegMissing: t("ffmpeg fehlt", "ffmpeg missing")
    readonly property string noJsRuntime: t("Keine JS-Runtime", "No JS runtime")
    readonly property string userBinary: t("User-Binary", "User binary")
    readonly property string update: t("Aktualisieren", "Update")
    readonly property string loadYtdlp: t("yt-dlp laden", "Get yt-dlp")
    readonly property string updateAfterDownloads: t("Erst nach Abschluss laufender Downloads möglich",
                                                     "Available after active downloads finish")
    readonly property string updateYtdlpTip: t("yt-dlp auf die neueste Version aktualisieren",
                                               "Update yt-dlp to the latest version")
    readonly property string fetchYtdlpTip: t("Neuestes offizielles yt-dlp herunterladen (SHA-256-geprüft)",
                                              "Download latest official yt-dlp (SHA-256 verified)")
    readonly property string urlPlaceholder: t("https://www.youtube.com/watch?v=… oder https://youtu.be/…",
                                               "https://www.youtube.com/watch?v=… or https://youtu.be/…")
    readonly property string enqueue: t("Einreihen", "Enqueue")
    readonly property string paste: t("Einfügen", "Paste")
    readonly property string changeTargetDir: t("Zielordner ändern", "Change target folder")
    readonly property string queue: t("WARTESCHLANGE", "QUEUE")
    readonly property string clearFinished: t("Erledigte leeren", "Clear finished")
    readonly property string cancelAll: t("Alle abbrechen", "Cancel all")
    readonly property string openVideoDetails: t("Video-Details öffnen", "Open video details")
    readonly property string cancelDownload: t("Download abbrechen", "Cancel download")
    readonly property string retry: t("Erneut versuchen", "Retry")
    readonly property string removeFromList: t("Aus Liste entfernen", "Remove from list")
    readonly property string queueEmpty: t("Noch keine Downloads in der Warteschlange",
                                           "No downloads in the queue yet")
    readonly property string queueEmptyHint: t(
        "Füge oben einen YouTube-Link ein. Bereits archivierte Videos werden vorab per Video-ID erkannt. Du kannst den Dialog jederzeit schließen und weiter browsen.",
        "Paste a YouTube link above. Already archived videos are detected by video ID before downloading. You can close this dialog anytime and keep browsing.")
    readonly property string downloadDisclaimer: t(
        "Nur für eigene, frei lizenzierte oder berechtigte Downloads. Läuft im Hintergrund weiter.",
        "Only for your own, openly licensed, or otherwise authorized downloads. Continues in the background.")
    readonly property string noPlaylist: t("Keine Playlist", "No playlist")
    readonly property string activeCount: t("%1 aktiv", "%1 active")
    readonly property string currentDownload: t("Aktueller Download", "Current download")

    // Settings
    readonly property string settingsTitle: t("Einstellungen & Speicher", "Settings & storage")
    readonly property string sectionDisplay: t("DARSTELLUNG", "DISPLAY")
    readonly property string viewModeLabel: t("Ansichtsmodus", "View mode")
    readonly property string viewModeHint: t("Zwischen 16:9-Karten und kompakter Liste wechseln",
                                             "Switch between 16:9 cards and compact list")
    readonly property string cards: t("Karten", "Cards")
    readonly property string list: t("Liste", "List")
    readonly property string cardDensity: t("Karten-Dichte", "Card density")
    readonly property string cardDensityHint: t("Bestimmt die Kachelgröße in der Kartenansicht",
                                                "Controls tile size in card view")
    readonly property string compact: t("Kompakt", "Compact")
    readonly property string normal: t("Normal", "Normal")
    readonly property string large: t("Groß", "Large")
    readonly property string collapseSidebar: t("Seitenleiste einklappen", "Collapse sidebar")
    readonly property string collapseSidebarHint: t("Als schmale Icon-Leiste anzeigen (Ctrl+B)",
                                                    "Show as a narrow icon rail (Ctrl+B)")
    readonly property string sectionDownloads: t("DOWNLOADS & YT-DLP", "DOWNLOADS & YT-DLP")
    readonly property string downloadTargetFolder: t("Download-Zielordner", "Download target folder")
    readonly property string openFolder: t("Ordner öffnen", "Open folder")
    readonly property string change: t("Ändern", "Change")
    readonly property string defaultQuality: t("Standard-Qualität", "Default quality")
    readonly property string defaultQualityHint: t("Voreinstellung für neue YouTube-Downloads (nur Einzelvideos)",
                                                   "Preset for new YouTube downloads (single videos only)")
    readonly property string reset: t("Zurücksetzen", "Reset")
    readonly property string resetManagedYtdlp: t("Benutzerverwaltetes yt-dlp entfernen und System-/Paket-Version nutzen",
                                                  "Remove managed yt-dlp and use system/package version")
    readonly property string sectionStorage: t("SPEICHER & THUMBNAIL-CACHE", "STORAGE & THUMBNAIL CACHE")
    readonly property string thumbnailCache: t("Thumbnail-Cache", "Thumbnail cache")
    readonly property string notConfigured: t("Nicht konfiguriert", "Not configured")
    readonly property string openCacheFolder: t("Cache-Ordner öffnen", "Open cache folder")
    readonly property string clearCache: t("Leeren", "Clear")
    readonly property string sqliteLibrary: t("SQLite-Bibliothek", "SQLite library")
    readonly property string settingsAutoSave: t("Einstellungen werden automatisch gespeichert.",
                                                 "Settings are saved automatically.")
    readonly property string pickDefaultDownloadDir: t("Standard-Download-Ordner wählen",
                                                       "Choose default download folder")
    readonly property string targetPrefix: t("Ziel: ", "Target: ")
    readonly property string checksumVerified: t(" (SHA-256-geprüft)", " (SHA-256 verified)")
    readonly property string writable: t("Beschreibbar", "Writable")
    readonly property string systemPackage: t("System/Paket", "System/package")
    readonly property string install: t("Installieren", "Install")
    readonly property string updateYtdlpActionTip: t("Führt yt-dlp -U aus oder lädt bei schreibgeschützter Installation ein SHA-256-geprüftes User-Binary",
                                                     "Runs yt-dlp -U or downloads a SHA-256-verified user binary for read-only installs")
    readonly property string ffmpegReady: t("ffmpeg: bereit", "ffmpeg: available")
    readonly property string ffmpegMissingMerges: t("ffmpeg: fehlt (für 1080p+-Merges)", "ffmpeg: missing (for 1080p+ merges)")
    readonly property string jsRuntimeLabel: t("JS-Runtime: ", "JS runtime: ")
    readonly property string jsRuntimeMissing: t("JS-Runtime: fehlt (deno empfohlen)", "JS runtime: missing (deno recommended)")
    readonly property string channelTagAdoptedOne: t("1 Kanal-Tag übernommen", "1 channel tag adopted")
    readonly property string channelTagsAdopted: t("%1 Kanal-Tags übernommen", "%1 channel tags adopted")
    readonly property string tagDeleted: t("Tag gelöscht", "Tag deleted")
    readonly property string tagCommaHint: t("Tags dürfen kein Komma enthalten.", "Tags must not contain commas.")

    // Sidebar
    readonly property string localArchive: t("Lokales Videoarchiv", "Local video archive")
    readonly property string importing: t("Importiert …", "Importing …")
    readonly property string librarySection: t("MEDIATHEK", "LIBRARY")
    readonly property string playlistsSection: t("PLAYLISTS", "PLAYLISTS")
    readonly property string newPlaylist: t("Neue Playlist erstellen", "Create new playlist")
    readonly property string rename: t("Umbenennen", "Rename")
    readonly property string noPlaylists: t("Noch keine Playlists", "No playlists yet")
    readonly property string manageTags: t("Tags verwalten", "Manage tags")
    readonly property string importFolderTip: t("Ordner importieren (Ctrl+I)", "Import folder (Ctrl+I)")

    // Detail dialog
    readonly property string prevVideo: t("Vorheriges Video (←)", "Previous video (←)")
    readonly property string nextVideo: t("Nächstes Video (→)", "Next video (→)")
    readonly property string unknownChannel: t("Unbekannter Kanal", "Unknown channel")
    readonly property string filterByChannel: t("Nach diesem Kanal filtern", "Filter by this channel")
    readonly property string watched: t("Gesehen", "Watched")
    readonly property string unwatchedStatus: t("Ungesehen", "Unwatched")
    readonly property string playlist: t("Playlist", "Playlist")
    readonly property string addToPlaylist: t("Zu Playlist hinzufügen", "Add to playlist")
    readonly property string play: t("Abspielen", "Play")
    readonly property string copyPath: t("Pfad kopieren", "Copy path")
    readonly property string showInFileManager: t("Im Dateimanager zeigen", "Show in file manager")
    readonly property string openSourceInBrowser: t("Quelle im Browser öffnen", "Open source in browser")
    readonly property string noDescription: t("Keine Beschreibung vorhanden.", "No description available.")
    readonly property string tagsSection: t("TAGS", "TAGS")
    readonly property string addTagPlaceholder: t("Tag hinzufügen + Enter (ohne Komma)",
                                                  "Add tag + Enter (no comma)")
    readonly property string add: t("Hinzufügen", "Add")
    readonly property string removeFromLibrary: t("Aus Bibliothek entfernen", "Remove from library")
    readonly property string removeFromLibraryEllipsis: t("Aus Bibliothek entfernen …", "Remove from library …")
    readonly property string noPlaylistsExist: t("(Keine Playlists vorhanden)", "(No playlists available)")
    readonly property string colorBlue: t("Blau", "Blue")
    readonly property string colorGreen: t("Grün", "Green")
    readonly property string colorYellow: t("Gelb", "Yellow")
    readonly property string colorRed: t("Rot", "Red")
    readonly property string colorPurple: t("Violett", "Purple")
    readonly property string colorOrange: t("Orange", "Orange")

    // Context menu
    readonly property string openWithSystemPlayer: t("Öffnen mit System-Player", "Open with system player")
    readonly property string pathCopied: t("Dateipfad kopiert", "File path copied")
    readonly property string markUnwatched: t("Als ungesehen markieren", "Mark as unwatched")
    readonly property string markWatched: t("Als gesehen markieren", "Mark as watched")
    readonly property string markedWatched: t("Als gesehen markiert", "Marked as watched")
    readonly property string markedUnwatched: t("Als ungesehen markiert", "Marked as unwatched")
    readonly property string openDetails: t("Details öffnen", "Open details")
    readonly property string addedToPlaylist: t("Zu „%1“ hinzugefügt", "Added to “%1”")
    readonly property string alreadyInPlaylist: t("Bereits in „%1“", "Already in “%1”")
    readonly property string removeFromPlaylist: t("Aus Playlist entfernen", "Remove from playlist")
    readonly property string removedFromPlaylist: t("Aus Playlist entfernt", "Removed from playlist")
    readonly property string movePlaylistUp: t("In Playlist nach vorn", "Move up in playlist")
    readonly property string movePlaylistDown: t("In Playlist nach hinten", "Move down in playlist")

    // Stats
    readonly property string statistics: t("Statistiken", "Statistics")
    readonly property string videosTotal: t("Videos gesamt", "Total videos")
    readonly property string totalDuration: t("Gesamtdauer", "Total duration")
    readonly property string diskSpace: t("Speicherplatz", "Disk space")
    readonly property string topChannels: t("Top-Kanäle", "Top channels")
    readonly property string noChannelsYet: t("Noch keine Kanäle vorhanden.", "No channels yet.")
    readonly property string videosWord: t("Videos", "Videos")
    readonly property string videoWord: t("Video", "Video")
    readonly property string tagCloud: t("Tag-Wolke", "Tag cloud")
    readonly property string clickFilters: t("· Klick filtert", "· click to filter")
    readonly property string noTagsYet: t("Noch keine Tags vorhanden.", "No tags yet.")
    readonly property string importsPerMonth: t("Importe pro Monat (letzte 12 Monate)",
                                                "Imports per month (last 12 months)")
    readonly property string noImportsYet: t("Noch keine Importe vorhanden.", "No imports yet.")
    readonly property string importsWord: t("Importe", "Imports")

    // Selection / bulk actions
    readonly property string selectMode: t("Auswählen", "Select")
    readonly property string exitSelectionMode: t("Auswahl beenden", "Exit selection")
    readonly property string selectAll: t("Alle auswählen", "Select all")
    readonly property string selectAllShort: t("Alle", "All")
    readonly property string clearSelection: t("Auswahl aufheben", "Clear selection")
    readonly property string clearSelectionShort: t("Aufheben", "Clear")
    readonly property string selectedCount: t("%1 ausgewählt", "%1 selected")
    readonly property string selectedStatus: t("Ausgewählt", "Selected")
    readonly property string notSelectedStatus: t("Nicht ausgewählt", "Not selected")
    readonly property string bulkRate: t("Bewerten", "Rate")
    readonly property string bulkWatched: t("Gesehen-Status", "Watched status")
    readonly property string bulkTag: t("Tag hinzufügen", "Add tag")
    readonly property string bulkPlaylist: t("Playlist", "Playlist")
    readonly property string bulkRemove: t("Entfernen", "Remove")
    readonly property string removeFromCurrentPlaylist: t("Aus aktueller Playlist entfernen",
                                                           "Remove from current playlist")
    readonly property string unrated: t("Unbewertet", "Unrated")

    // Pagination / empty states / misc
    readonly property string searchChip: t("Suche", "Search")
    readonly property string shownCount: t("%1 angezeigt", "%1 shown")
    readonly property string emptyLibraryTitle: t("Dein Filmspind ist noch leer", "Your Filmspind is still empty")
    readonly property string emptyLibraryHint: t("Importiere einen Ordner (Ctrl+I) oder ziehe ihn einfach in dieses Fenster.",
                                                 "Import a folder (Ctrl+I) or drag one into this window.")
    readonly property string noVideosFound: t("Keine Videos gefunden", "No videos found")
    readonly property string cancellingImport: t("Bricht ab …", "Cancelling …")
    readonly property string cancelImport: t("Abbrechen", "Cancel")

    // Sidebar / settings details
    readonly property string videoDownload: t("Video herunterladen", "Download video")
    readonly property string videoDownloadTip: t("YouTube-Video via yt-dlp laden (Ctrl+D)",
                                                  "Download YouTube video via yt-dlp (Ctrl+D)")
    readonly property string videoDownloadTipShort: t("Video herunterladen (Ctrl+D)", "Download video (Ctrl+D)")
    readonly property string downloadsWithCount: t("Downloads (%1)", "Downloads (%1)")
    readonly property string downloadsActiveTip: t("Downloads (%1 aktiv, Ctrl+D)", "Downloads (%1 active, Ctrl+D)")
    readonly property string ytdlpNotInstalledFull: t("yt-dlp · nicht installiert", "yt-dlp · not installed")
    readonly property string ytdlpReadyFull: t("yt-dlp · bereit", "yt-dlp · ready")
    readonly property string imageSingular: t("Bild", "Image")
    readonly property string imagePlural: t("Bilder", "Images")

    // Shortcuts
    readonly property string shortcutsTip: t("Tipp: Ziehe einen Ordner direkt ins Fenster zum Importieren.",
                                             "Tip: Drag a folder into the window to import.")
}
