import QtQuick
import QtTest
import Filmspind

TestCase {
    name: "FilmspindQml"

    FilterBar {
        id: bar
    }

    ToastOverlay {
        id: testToast
    }

    function test_toast_action() {
        let calls = 0
        testToast.show("Entfernt", "info", "Rückgängig", () => { calls += 1 })
        compare(testToast.shown, true)
        compare(testToast.actionText, "Rückgängig")
        testToast.triggerAction()
        compare(calls, 1)
        compare(testToast.shown, false)
        compare(testToast.actionText, "")
        testToast.show("Normal", "success")
        compare(testToast.actionText, "")
        compare(testToast.shown, true)
        testToast.dismiss()
    }

    function test_library_qml_strings() {
        compare(typeof testLib.libraryPath(), "string")
        compare(testLib.libraryPath(), ":memory:")
        compare(typeof testLib.status, "string")
        compare(typeof testLib.statusKind, "string")
        compare(typeof testLib.stats, "string")
    }

    function test_filter_defaults() {
        compare(bar.values.channel, "")
        compare(bar.values.tags, "")
        compare(bar.values.any, false)
        compare(bar.values.minDur, 0)
        compare(bar.values.maxDur, 0)
        compare(bar.values.height, 0)
        compare(bar.values.watched, 0)
        compare(bar.values.rating, 0)
        compare(bar.values.missing, 0)
        compare(bar.values.days, 0)
        compare(bar.values.playlist, 0)
        compare(bar.hasActiveFilter, false)
    }

    function test_filter_mappings_and_reset() {
        const lengthBox = findChild(bar, "lengthBox")
        const resBox = findChild(bar, "resBox")
        const seenBox = findChild(bar, "seenBox")
        const starsBox = findChild(bar, "starsBox")
        const fileBox = findChild(bar, "fileBox")
        const ageBox = findChild(bar, "ageBox")
        const anyBox = findChild(bar, "anyBox")

        lengthBox.currentIndex = 1
        compare(bar.values.minDur, 0)
        compare(bar.values.maxDur, 300)
        lengthBox.currentIndex = 2
        compare(bar.values.minDur, 300)
        compare(bar.values.maxDur, 1200)
        lengthBox.currentIndex = 3
        compare(bar.values.minDur, 1200)
        compare(bar.values.maxDur, 0)

        resBox.currentIndex = 2
        compare(bar.values.height, 1080)

        seenBox.currentIndex = 2
        compare(bar.values.watched, 2)

        fileBox.currentIndex = 2
        compare(bar.values.missing, 2)
        compare(bar.activeChips.some(c => c.key === "file"), true)
        bar.removeFilterKey("file")
        compare(bar.values.missing, 0)

        starsBox.currentIndex = 1 // Unbewertet
        compare(bar.values.rating, -1)
        starsBox.currentIndex = 6 // 5 Sterne
        compare(bar.values.rating, 5)

        ageBox.currentIndex = 3
        compare(bar.values.days, 365)

        anyBox.checked = true
        compare(bar.values.any, true)

        bar.setTagFilter("Linux")
        compare(bar.values.tags, "Linux")
        compare(bar.hasActiveFilter, true)

        bar.playlist = 42
        compare(bar.values.playlist, 42)
        bar.clearPlaylist()
        compare(bar.values.playlist, 0)

        bar.reset()
        test_filter_defaults()
    }

    function test_format_helpers() {
        compare(Format.formatDuration(0), "0:00")
        compare(Format.formatDuration(65), "1:05")
        compare(Format.formatDuration(3661), "1:01:01")
        compare(Format.formatDuration(10800), "3:00:00")
        compare(Format.formatDuration(-5), "0:00")

        compare(Format.formatSize(512), "512 B")
        compare(Format.formatSize(1024), "1,0 KiB")
        compare(Format.formatSize(1024 * 1024 * 1.5), "1,5 MiB")

        compare(Format.clampRating(-2), 0)
        compare(Format.clampRating(3), 3)
        compare(Format.clampRating(99), 5)

        compare(Format.truncate("Kurz", 10), "Kurz")
        compare(Format.truncate("Sehr langer Kanalname", 6), "Sehr …")

        compare(Format.normalizeKey("  Über  "), Format.normalizeKey("u\u0308ber"))
        compare(Format.normalizeKey("LINUX"), "linux")
        compare(Format.toOpaqueHex("#ff00aa"), "#ff00aa")
        compare(Format.toOpaqueHex("#80ff00aa"), "#ff00aa")

        // Nicht-endliche Zahlen, ungültige Farben und hasKey
        compare(Format.formatDuration(NaN), "0:00")
        compare(Format.formatDuration(Infinity), "0:00")
        compare(Format.formatDuration(-Infinity), "0:00")
        compare(Format.formatHoursLong(NaN), "0 min")
        compare(Format.formatHoursLong(Infinity), "0 min")
        compare(Format.formatSize(NaN), "0 B")
        compare(Format.formatSize(Infinity), "0 B")
        compare(Format.withAlpha("ungueltig", NaN), Qt.color("#58a6ff").toString())
        compare(Format.withAlpha("#00ff00", 0.5).length > 0, true)
        compare(Format.hasKey({ a: 1 }, "a"), true)
        compare(Format.hasKey({ a: 1 }, "toString"), false)
        compare(Format.hasKey({ a: 1 }, "constructor"), false)
        compare(Format.hasKey(null, "a"), false)
        verify(Icons.uri("toString", "#ffffff").startsWith("data:image/svg+xml"))
    }

    function test_filter_regressions() {
        bar.reset()
        // Leere Tag-Einträge (nur Kommas/Leerzeichen) zählen nicht als aktiver Filter
        bar.setTagFilter(" , , ")
        compare(bar.activeFilterCount, 0)
        compare(bar.activeChips.length, 0)

        // Case- und NFC-Deduplizierung in activeChips
        bar.setTagFilter("Über, u\u0308ber, Linux, LINUX")
        compare(bar.activeFilterCount, 1)
        compare(bar.activeChips.length, 2)

        // addTagFilter ignoriert NFC-Duplikate
        bar.addTagFilter("ÜBER")
        compare(bar.activeChips.length, 2)

        // removeFilterKey entfernt NFC-normalisiert
        bar.removeFilterKey("tag:" + Format.normalizeKey("über"))
        compare(bar.activeChips.length, 1)
        compare(bar.activeChips[0].value, "Linux")

        // resetFiltersOnly behält die aktive Sidebar-Ansicht und Playlist bei
        bar.selectSection("unwatched")
        bar.resetFiltersOnly()
        compare(bar.activeFilterCount, 0)
        compare(bar.section, "unwatched")
        compare(bar.quickWatched, 2)
        bar.selectPlaylist(7)
        bar.resetFiltersOnly()
        compare(bar.section, "playlist")
        compare(bar.playlist, 7)

        // Gebündeltes Reset löst filtersUpdated höchstens einmal aus
        bar.setTagFilter("Qt")
        let emitted = 0
        const handler = () => { emitted += 1 }
        bar.filtersUpdated.connect(handler)
        bar.reset()
        bar.filtersUpdated.disconnect(handler)
        compare(emitted, 1)

        // Object.prototype-Schlüsselnamen als Tags kollidieren nicht
        bar.setTagFilter("toString, constructor, hasOwnProperty")
        compare(bar.activeChips.length, 3)
        bar.reset()
        test_filter_defaults()
    }

    function test_filter_section_and_conflict_sync() {
        bar.reset()
        const seenBox = findChild(bar, "seenBox")
        const starsBox = findChild(bar, "starsBox")

        seenBox.currentIndex = 1
        starsBox.currentIndex = 1
        bar.selectSection("unwatched")
        compare(bar.section, "unwatched")
        compare(seenBox.currentIndex, 0)
        compare(starsBox.currentIndex, 0)
        compare(bar.values.watched, 2)
        compare(bar.values.rating, 0)
        compare(bar.quickWatched, 2)
        compare(bar.quickRating, 0)

        // Ein widersprechender Status hebt die Sidebar-Ansicht auf.
        seenBox.currentIndex = 1
        compare(bar.section, "all")
        compare(bar.quickWatched, 0)
        compare(bar.values.watched, 1)

        bar.selectSection("topRated")
        compare(bar.section, "topRated")
        compare(bar.values.rating, 4)
        starsBox.currentIndex = 5 // 4 Sterne: weiterhin Top bewertet
        compare(bar.section, "topRated")
        compare(bar.values.rating, 4)
        starsBox.currentIndex = 1 // Unbewertet widerspricht Top bewertet
        compare(bar.section, "all")
        compare(bar.quickRating, 0)
        compare(bar.values.rating, -1)

        // Zurücksetzen der Filter behält die aktive Sidebar-Ansicht.
        bar.selectSection("unwatched")
        seenBox.currentIndex = 2
        bar.resetFiltersOnly()
        compare(bar.section, "unwatched")
        compare(bar.values.watched, 2)
        bar.reset()
        test_filter_defaults()
    }

    function test_filter_section_playlist_sync() {
        bar.reset()
        const seenBox = findChild(bar, "seenBox")
        const starsBox = findChild(bar, "starsBox")

        seenBox.currentIndex = 1
        starsBox.currentIndex = 1
        bar.selectPlaylist(42)
        compare(bar.section, "playlist")
        compare(bar.values.playlist, 42)
        compare(bar.values.watched, 0)
        compare(bar.values.rating, 0)

        bar.clearPlaylist()
        compare(bar.section, "all")
        compare(bar.values.playlist, 0)
        bar.reset()
        test_filter_defaults()
    }

    SuggestionsDialog {
        id: sugDlg
        lib: testLib
    }

    function test_downloader_qml_strings() {
        compare(typeof testDownloader.defaultDownloadDirPath(), "string")
        compare(typeof testDownloader.managedBinaryPath(), "string")
        compare(typeof testDownloader.qualityLabel("1080"), "string")
        compare(testDownloader.qualityLabel("mp4"), "MP4-kompatibel")
        compare(testDownloader.qualityOptions.length, 5)
        compare(testDownloader.count, 0)
        compare(testDownloader.busy, false)
        compare(testDownloader.statusLabel, undefined)
        const bad = testDownloader.enqueue("http://example.com/nope")
        compare(bad.ok, false)
        compare(bad.kind, "error")
        verify(Theme.warningSubtle.a > 0)

        // SuggestionsDialog führt neue Kanäle zusammen, wenn er bereits offen ist
        sugDlg.present(["Kanal A", "Kanal B"])
        compare(sugDlg.channels.length, 2)
        sugDlg.present(["Kanal B", "Kanal C"])
        compare(sugDlg.channels.length, 3)
        compare(sugDlg.channels[2], "Kanal C")
        sugDlg.close()
    }


    function test_l10n_default_and_switch() {
        // Default in singleton may vary; force both directions
        L10n.language = "de"
        compare(L10n.language, "de")
        compare(L10n.isEnglish, false)
        compare(L10n.close, "Schließen")
        compare(L10n.cancel, "Abbrechen")
        compare(L10n.allVideos, "Alle Videos")
        compare(L10n.importFolderTitle, "Video-Ordner importieren")
        compare(L10n.exportDialogTitle, "Aktuelle Ansicht exportieren")
        compare(L10n.dropImportHint, "Unterordner und yt-dlp-Metadaten werden automatisch erfasst.")
        compare(L10n.t("Hallo", "Hello"), "Hallo")

        L10n.language = "en"
        compare(L10n.language, "en")
        compare(L10n.isEnglish, true)
        compare(L10n.close, "Close")
        compare(L10n.cancel, "Cancel")
        compare(L10n.allVideos, "All videos")
        compare(L10n.importFolderTitle, "Import video folder")
        compare(L10n.exportDialogTitle, "Export current view")
        compare(L10n.dropImportHint, "Subfolders and yt-dlp metadata are detected automatically.")
        compare(L10n.t("Hallo", "Hello"), "Hello")
    }

    function test_l10n_filter_and_sort_lists() {
        L10n.language = "de"
        compare(L10n.durationLabels.length, 4)
        compare(L10n.durationLabels[0], "Jede Dauer")
        compare(L10n.sortLabels[0], "Importdatum")
        compare(L10n.seenLabels[2], "Ungesehen")
        compare(L10n.anyChannel, "Alle Kanäle")
        compare(L10n.tagCommaHint, "Tags dürfen kein Komma enthalten.")

        L10n.language = "en"
        compare(L10n.durationLabels[0], "Any duration")
        compare(L10n.sortLabels[0], "Import date")
        compare(L10n.seenLabels[2], "Unwatched")
        compare(L10n.resLabels[2], "≥ 1080p")
        compare(L10n.anyChannel, "Any channel")
        compare(L10n.tagCommaHint, "Tags must not contain commas.")
    }

    function test_l10n_download_strings() {
        L10n.language = "de"
        compare(L10n.enqueue, "Einreihen")
        compare(L10n.writable, "Beschreibbar")
        compare(L10n.systemPackage, "System/Paket")
        compare(L10n.install, "Installieren")
        compare(L10n.queueEmpty.length > 0, true)

        L10n.language = "en"
        compare(L10n.enqueue, "Enqueue")
        compare(L10n.writable, "Writable")
        compare(L10n.systemPackage, "System/package")
        compare(L10n.install, "Install")
        compare(L10n.needYoutubeUrl.indexOf("YouTube") >= 0, true)
        compare(L10n.youtubeDownloads.indexOf("YouTube") >= 0, true)
    }
}
