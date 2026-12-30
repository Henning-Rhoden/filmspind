pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts
import Filmspind

ApplicationWindow {
    id: win

    required property Library lib
    property string uiLanguage: "de"
    required property Downloader downloader
    property string viewMode: "grid"        // "grid" | "list"
    property string cardDensity: "normal"   // "compact" | "normal" | "large"
    property bool sidebarCollapsed: false
    property bool filterOpen: false
    property bool keyboardNav: false
    property var currentVideo: ({})
    property int currentRow: -1
    property real savedScrollY: 0
    property bool scrollToTopPending: false
    property bool wasBusy: false
    property bool dropActive: false
    property bool selectionMode: false
    property bool selectionHadItems: false
    property int selectionAnchor: -1

    readonly property string sectionHeading: {
        if (filters.section === "unwatched") return L10n.unwatched
        if (filters.section === "topRated") return L10n.topRated
        if (filters.section === "playlist") return filters.playlistName || L10n.t("Playlist", "Playlist")
        return L10n.allVideos
    }

    onUiLanguageChanged: {
        L10n.language = uiLanguage
        if (lib) lib.setUiLanguage(uiLanguage)
        if (downloader) downloader.retranslate()
    }
    Component.onCompleted: {
        L10n.language = uiLanguage
        if (lib) lib.setUiLanguage(uiLanguage)
    }

    readonly property bool modalOpen: details.visible || stats.visible || tagManager.visible ||
        about.visible || settings.visible || shortcuts.visible || suggestions.visible ||
        downloads.visible || errorBox.visible || dialogs.anyOpen || contextMenu.visible ||
        fileDialogs.anyOpen
    property var pendingSuggestions: []

    function enqueueSuggestions(channels: var): void {
        const incoming = channels || []
        if (incoming.length === 0) {
            return
        }
        if (suggestions.visible) {
            suggestions.present(incoming)
            return
        }
        if (!modalOpen) {
            suggestions.present(incoming)
            return
        }
        const seen = ({})
        const merged = []
        for (let i = 0; i < pendingSuggestions.length; ++i) {
            const c = String(pendingSuggestions[i])
            if (!Format.hasKey(seen, c)) {
                seen[c] = true
                merged.push(c)
            }
        }
        for (let j = 0; j < incoming.length; ++j) {
            const n = String(incoming[j])
            if (!Format.hasKey(seen, n)) {
                seen[n] = true
                merged.push(n)
            }
        }
        pendingSuggestions = merged
    }

    function flushPendingSuggestions(): void {
        if (modalOpen || pendingSuggestions.length === 0) {
            return
        }
        const batch = pendingSuggestions
        pendingSuggestions = []
        suggestions.present(batch)
    }

    onModalOpenChanged: {
        if (!modalOpen && pendingSuggestions.length > 0) {
            Qt.callLater(flushPendingSuggestions)
        }
    }

    readonly property var combinedFilterChips: {
        const out = []
        const q = topBar.searchText.trim()
        if (q.length > 0) {
            out.push({ key: "search", label: L10n.searchChip, value: q, accent: Theme.accentText.toString() })
        }
        const fc = filters.activeChips
        for (let i = 0; i < fc.length; ++i) {
            out.push(fc[i])
        }
        return out
    }

    width: 1280
    height: 800
    minimumWidth: 880
    minimumHeight: 580
    visible: false
    title: "Filmspind"
    color: Theme.bgCanvas

    Material.theme: Material.Dark
    Material.accent: Theme.accent
    Material.primary: Theme.bgSidebar
    Material.foreground: Theme.textPrimary
    Material.background: Theme.bgSidebar

    function showToast(message: string, kind: string): void {
        toast.show(message, kind || "info")
    }

    function showUndoToast(count: int): void {
        const msg = count === 1
            ? L10n.removedOneToast
            : L10n.removedManyToast.replace("%1", String(count))
        toast.show(msg, "info", L10n.undo, () => win.undoLastDelete())
    }

    function undoLastDelete(): void {
        if (lib.undoDelete()) {
            showToast(lib.status, "success")
        }
    }

    function checkLibraryFiles(): void {
        const before = lib.status
        lib.checkFiles()
        if (lib.status.length > 0 && lib.status !== before) {
            showToast(lib.status, lib.statusKind)
        }
    }

    function applyFilter(goTop: bool): void {
        scrollToTopPending = goTop
        lib.setFilter(filters.values)
        scrollToTopPending = false
    }

    function selectSection(section: string): void {
        filters.selectSection(section)
    }

    function selectPlaylist(playlistId: int): void {
        filters.selectPlaylist(playlistId)
    }

    function openVideoAt(row: int): void {
        if (row >= lib.visibleCount - 3 && lib.hasMore) {
            lib.loadMore()
        }
        if (row < 0 || row >= lib.visibleCount) {
            return
        }
        currentRow = row
        grid.currentIndex = row
        listView.currentIndex = row
        currentVideo = lib.get(row)
        if (!details.visible) {
            details.open()
        }
    }

    function openContextAt(row: int): void {
        if (row < 0 || row >= lib.visibleCount) {
            return
        }
        currentRow = row
        grid.currentIndex = row
        listView.currentIndex = row
        currentVideo = lib.get(row)
        contextMenu.popup()
    }

    function toggleWatchedAt(id: int, currentlyWatched: bool): void {
        const next = !currentlyWatched
        if (lib.setWatched(id, next)) {
            showToast(next ? L10n.markedWatched : L10n.markedUnwatched, "success")
        }
    }

    function toggleSelectionMode(): void {
        if (selectionMode) {
            exitSelectionMode()
            return
        }
        selectionMode = true
        selectionAnchor = -1
        selectionHadItems = false
        Qt.callLater(() => {
            if (viewMode === "grid") {
                grid.forceActiveFocus()
            } else {
                listView.forceActiveFocus()
            }
        })
    }

    function exitSelectionMode(): void {
        selectionMode = false
        selectionHadItems = false
        selectionAnchor = -1
        lib.clearSelection()
    }

    function selectAllMatches(): void {
        if (lib.matchedCount <= 0) {
            return
        }
        if (!selectionMode) {
            selectionMode = true
            selectionAnchor = -1
            selectionHadItems = false
        }
        lib.selectAll()
    }

    function activateRow(row: int, modifiers: int): void {
        if (row < 0 || row >= lib.visibleCount) {
            return
        }
        const hasModifier = (modifiers & (Qt.ControlModifier | Qt.MetaModifier | Qt.ShiftModifier)) !== 0
        if (selectionMode || hasModifier) {
            handleSelection(row, modifiers)
            return
        }
        keyboardNav = false
        openVideoAt(row)
    }

    function handleSelection(row: int, modifiers: int): void {
        if (row < 0 || row >= lib.visibleCount) {
            return
        }
        const item = lib.get(row)
        const id = Number(item.id || 0)
        if (id <= 0) {
            return
        }
        const shift = (modifiers & Qt.ShiftModifier) !== 0
        if (!selectionMode) {
            selectionMode = true
            selectionAnchor = -1
            selectionHadItems = lib.selectionCount > 0
        }
        if (shift && selectionAnchor >= 0) {
            lib.setRangeSelected(selectionAnchor, row, true)
        } else if (shift) {
            if (!lib.isSelected(id)) {
                lib.toggleSelected(id)
            }
            selectionAnchor = row
        } else {
            lib.toggleSelected(id)
            selectionAnchor = row
        }
    }

    function filterByChannel(channelName: string): void {
        if (!channelName) {
            return
        }
        filters.beginBatch()
        filters.setChannelFilter(channelName)
        filters.endBatch(false)
        applyFilter(true)
    }

    function filterByTag(tagName: string): void {
        if (!tagName) {
            return
        }
        filters.beginBatch()
        filters.addTagFilter(tagName)
        filters.endBatch(false)
        applyFilter(true)
    }

    function removeChipKey(key: string): void {
        if (key === "search") {
            topBar.clearSearch()
        } else {
            filters.beginBatch()
            filters.removeFilterKey(key)
            filters.endBatch(false)
            applyFilter(true)
        }
    }

    function clearActiveFilters(): void {
        topBar.clearSearch()
        filters.beginBatch()
        filters.resetFiltersOnly()
        filters.endBatch(false)
        applyFilter(true)
    }

    function resetAllFilters(): void {
        topBar.clearSearch()
        filters.beginBatch()
        filters.reset()
        filters.endBatch(false)
        applyFilter(true)
    }

    function findRowById(id: int): int {
        return lib.indexOfVideo(id)
    }

    function openVideoById(id: int): void {
        if (id <= 0) {
            return
        }
        const row = findRowById(id)
        if (row >= 0) {
            openVideoAt(row)
            return
        }
        const item = lib.byId(id)
        if (item.id) {
            currentRow = -1
            currentVideo = item
            if (!details.visible) {
                details.open()
            }
        }
    }

    // Tastenkürzel (bei offenen modalen Dialogen/Menüs deaktiviert)
    Shortcut { sequence: "Ctrl+F"; enabled: !win.modalOpen; onActivated: topBar.focusSearch() }
    Shortcut { sequence: "Ctrl+I"; enabled: !win.modalOpen && !win.lib.busy; onActivated: fileDialogs.openImport() }
    Shortcut { sequence: "Ctrl+D"; enabled: !win.modalOpen; onActivated: downloads.show() }
    Shortcut { sequence: "Ctrl+B"; enabled: !win.modalOpen; onActivated: win.sidebarCollapsed = !win.sidebarCollapsed }
    Shortcut { sequence: "Ctrl+G"; enabled: !win.modalOpen; onActivated: win.viewMode = "grid" }
    Shortcut { sequence: "Ctrl+L"; enabled: !win.modalOpen; onActivated: win.viewMode = "list" }
    Shortcut { sequence: "Ctrl+,"; enabled: !win.modalOpen; onActivated: settings.show() }
    Shortcut { sequence: "F1"; enabled: !win.modalOpen; onActivated: shortcuts.open() }
    Shortcut { sequence: "Ctrl+1"; enabled: !win.modalOpen; onActivated: win.selectSection("all") }
    Shortcut { sequence: "Ctrl+2"; enabled: !win.modalOpen; onActivated: win.selectSection("unwatched") }
    Shortcut { sequence: "Ctrl+3"; enabled: !win.modalOpen; onActivated: win.selectSection("topRated") }
    Shortcut {
        sequence: "Ctrl+Z"
        enabled: !win.modalOpen && !topBar.searchFocused && win.lib.undoAvailable
        onActivated: win.undoLastDelete()
    }
    Shortcut { sequence: "Ctrl+Q"; onActivated: Qt.quit() }
    Shortcut {
        sequence: "Ctrl+Shift+A"
        enabled: !win.modalOpen && !topBar.searchFocused
        onActivated: win.toggleSelectionMode()
    }
    Shortcut {
        sequence: "Ctrl+A"
        enabled: !win.modalOpen && !topBar.searchFocused && win.lib.matchedCount > 0
        onActivated: win.selectAllMatches()
    }
    Shortcut {
        sequence: "Escape"
        enabled: !win.modalOpen && !topBar.searchFocused && (win.selectionMode || win.filterOpen)
        onActivated: {
            if (win.selectionMode) {
                win.exitSelectionMode()
            } else {
                win.filterOpen = false
            }
        }
    }

    MainFileDialogs {
        id: fileDialogs
        lib: win.lib
        onFeedback: (msg, kind) => win.showToast(msg, kind)
    }

    Connections {
        target: win.lib

        function onBusyChanged(): void {
            if (win.wasBusy && !win.lib.busy && win.lib.status.length > 0) {
                win.showToast(win.lib.status, win.lib.statusKind)
            }
            win.wasBusy = win.lib.busy
        }

        function onModelAboutToBeReset(): void {
            win.savedScrollY = (win.viewMode === "grid") ? grid.contentY : listView.contentY
        }

        function onModelReset(): void {
            win.selectionAnchor = -1
            const goTop = win.scrollToTopPending
            win.scrollToTopPending = false
            Qt.callLater(() => {
                if (win.viewMode === "grid") {
                    grid.forceLayout()
                    if (goTop) {
                        grid.positionViewAtBeginning()
                    } else {
                        const maxY = Math.max(grid.originY, grid.originY + grid.contentHeight - grid.height)
                        grid.contentY = Math.max(grid.originY, Math.min(win.savedScrollY, maxY))
                    }
                } else {
                    listView.forceLayout()
                    if (goTop) {
                        listView.positionViewAtBeginning()
                    } else {
                        const maxY = Math.max(listView.originY, listView.originY + listView.contentHeight - listView.height)
                        listView.contentY = Math.max(listView.originY, Math.min(win.savedScrollY, maxY))
                    }
                }
            })
            if (details.visible && win.currentVideo.id) {
                const cid = Number(win.currentVideo.id)
                const updated = win.lib.byId(cid)
                if (updated.id) {
                    win.currentVideo = updated
                    win.currentRow = win.findRowById(cid)
                } else {
                    details.close()
                }
            }
        }

        function onVideoUpdated(id: var): void {
            if (details.visible && Number(win.currentVideo.id) === Number(id)) {
                const updated = win.lib.byId(Number(id))
                if (updated.id) {
                    win.currentVideo = updated
                }
            }
        }

        function onVideoRemoved(id: var): void {
            if (Number(win.currentVideo.id) === Number(id)) {
                contextMenu.close()
                details.close()
                win.currentVideo = ({})
                win.currentRow = -1
            }
        }

        function onSelectionChanged(): void {
            if (win.lib.selectionCount > 0) {
                win.selectionHadItems = true
                if (!win.selectionMode) {
                    win.selectionMode = true
                }
            } else if (win.selectionMode && win.selectionHadItems) {
                win.selectionMode = false
                win.selectionHadItems = false
                win.selectionAnchor = -1
            }
        }

        function onSuggest(channels: var): void {
            win.enqueueSuggestions(channels)
        }

        function onError(message: string): void {
            errorText.text = message
            errorBox.open()
        }
    }

    Connections {
        target: win.downloader

        function onDownloadFinished(id: int, title: string, added: bool, message: string): void {
            if (added) {
                win.showToast(L10n.t("Download fertig: ", "Download finished: ") + Format.truncate(title, 42), "success")
            } else if (!downloads.visible && message.length > 0) {
                win.showToast(Format.truncate(title, 32) + " – " + message, "warning")
            }
        }

        function onUpdateFinished(ok: bool, message: string): void {
            if (!downloads.visible && !settings.visible && message.length > 0) {
                const kind = win.downloader ? win.downloader.updateStatusKind : ""
                win.showToast(message, kind.length > 0 ? kind : (ok ? "success" : "error"))
            }
        }
    }

    RowLayout {
        anchors.fill: parent
        spacing: 0

        Sidebar {
            id: sidebar
            Layout.fillHeight: true
            Layout.preferredWidth: win.sidebarCollapsed
                ? Theme.sidebarCollapsedWidth
                : (win.width < 1000 ? 210 : Theme.sidebarWidth)
            Behavior on Layout.preferredWidth {
                NumberAnimation { duration: 170; easing.type: Easing.OutCubic }
            }
            lib: win.lib
            collapsed: win.sidebarCollapsed
            activeSection: filters.section
            activePlaylistId: filters.playlist
            activeDownloads: win.downloader.activeCount
            onSectionSelected: section => win.selectSection(section)
            onPlaylistSelected: (playlistId, name) => win.selectPlaylist(playlistId)
            onImportRequested: fileDialogs.openImport()
            onDownloadsRequested: downloads.show()
            onNewPlaylistRequested: dialogs.openNewPlaylist()
            onRenamePlaylistRequested: (playlistId, currentName) =>
                dialogs.openRenamePlaylist(playlistId, currentName)
            onDeletePlaylistRequested: (playlistId, name) =>
                dialogs.openDeletePlaylist(playlistId, name)
            onCheckFilesRequested: win.checkLibraryFiles()
            onTagsRequested: tagManager.open()
            onStatsRequested: stats.show()
            onSettingsRequested: settings.show()
            onShortcutsRequested: shortcuts.open()
            onAboutRequested: about.open()
        }

        ColumnLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            spacing: 0

            TopBar {
                id: topBar
                Layout.fillWidth: true
                heading: win.sectionHeading
                itemCount: win.lib.matchedCount
                playlistActive: filters.playlist > 0
                filterOpen: win.filterOpen
                activeFilterCount: filters.activeFilterCount
                viewMode: win.viewMode
                sidebarCollapsed: win.sidebarCollapsed
                selectionMode: win.selectionMode
                onSearchCommitted: (text, sort) => {
                    win.scrollToTopPending = true
                    win.lib.search(text, sort)
                    win.scrollToTopPending = false
                }
                onToggleFilter: win.filterOpen = !win.filterOpen
                onToggleSidebar: win.sidebarCollapsed = !win.sidebarCollapsed
                onViewModeSelected: mode => win.viewMode = mode
                onExportRequested: fileDialogs.openExport()
                onToggleSelectionMode: win.toggleSelectionMode()
                onExitSelectionRequested: win.exitSelectionMode()
            }

            BulkActionBar {
                id: bulkBar
                Layout.fillWidth: true
                Layout.preferredHeight: win.selectionMode ? implicitHeight : 0
                visible: win.selectionMode
                lib: win.lib
                activePlaylistId: filters.playlist
                onTagRequested: dialogs.openBulkTag()
                onDeleteRequested: dialogs.openDeleteVideos(win.lib.selectionCount)
                onExitRequested: win.exitSelectionMode()
                onFeedback: (msg, kind) => win.showToast(msg, kind)
            }

            // Animiertes ausklappbares Filter-Panel
            Rectangle {
                id: filterPanel
                Layout.fillWidth: true
                Layout.preferredHeight: win.filterOpen ? (filters.implicitHeight + 20) : 0
                visible: Layout.preferredHeight > 0
                color: Theme.bgSurface
                clip: true

                Behavior on Layout.preferredHeight {
                    NumberAnimation { duration: 160; easing.type: Easing.OutCubic }
                }

                Rectangle {
                    anchors.left: parent.left
                    anchors.right: parent.right
                    anchors.bottom: parent.bottom
                    height: 1
                    color: Theme.borderSubtle
                }

                FilterBar {
                    id: filters
                    objectName: "filterBar"
                    anchors.left: parent.left
                    anchors.right: parent.right
                    anchors.top: parent.top
                    anchors.leftMargin: 20
                    anchors.rightMargin: 20
                    anchors.topMargin: 10
                    lib: win.lib
                    onFiltersUpdated: win.applyFilter(true)
                }
            }

            // Aktive-Filter-Chips (auch bei eingeklapptem Filter-Panel sichtbar)
            ActiveFilterBar {
                Layout.fillWidth: true
                chips: win.combinedFilterChips
                onRemoveChip: key => win.removeChipKey(key)
                onClearAll: win.clearActiveFilters()
            }

            // Haupt-Content: Grid, Liste oder Leerzustand
            Item {
                Layout.fillWidth: true
                Layout.fillHeight: true

                GridView {
                    id: grid
                    objectName: "grid"
                    visible: win.viewMode === "grid"
                    anchors.fill: parent
                    anchors.leftMargin: 20
                    anchors.rightMargin: 8
                    anchors.topMargin: 16
                    anchors.bottomMargin: 8
                    clip: true
                    focus: visible
                    keyNavigationEnabled: true
                    keyNavigationWraps: false
                    boundsBehavior: Flickable.StopAtBounds
                    model: win.lib
                    readonly property int minCardW: Theme.cardMinWidth(win.cardDensity)
                    readonly property int cols: Math.max(2, Math.floor((width - 4) / minCardW))
                    readonly property int metaHeight: win.cardDensity === "compact" ? 100 : 114
                    cellWidth: Math.max(100, (width - 8) / cols)
                    cellHeight: Math.round((cellWidth - 14) * 0.54) + metaHeight
                    ScrollBar.vertical: AppScrollBar {}
                    onAtYEndChanged: {
                        if (atYEnd && win.lib.hasMore) {
                            win.lib.loadMore()
                        }
                    }

                    Keys.onPressed: event => {
                        if (event.key === Qt.Key_Left || event.key === Qt.Key_Right ||
                            event.key === Qt.Key_Up || event.key === Qt.Key_Down ||
                            event.key === Qt.Key_Tab || event.key === Qt.Key_Backtab) {
                            win.keyboardNav = true
                        }
                    }
                    Keys.onReturnPressed: win.activateRow(currentIndex, 0)
                    Keys.onEnterPressed: win.activateRow(currentIndex, 0)
                    Keys.onSpacePressed: win.activateRow(currentIndex, 0)

                    delegate: Item {
                        id: cell
                        required property var model

                        width: grid.cellWidth
                        height: grid.cellHeight

                        VideoCard {
                            anchors.fill: parent
                            anchors.rightMargin: 14
                            anchors.bottomMargin: 14
                            lib: win.lib
                            compact: win.cardDensity === "compact"
                            videoHash: String(cell.model.hash || "")
                            videoPath: String(cell.model.path || "")
                            videoTitle: String(cell.model.title || "")
                            videoChannel: String(cell.model.channel || "")
                            videoDuration: Number(cell.model.duration || 0)
                            videoHeight: Number(cell.model.height || 0)
                            videoWatched: Boolean(Number(cell.model.watched || 0))
                            videoMissing: Boolean(Number(cell.model.missing || 0))
                            videoRating: Number(cell.model.rating || 0)
                            videoTags: cell.model.tags ? String(cell.model.tags) : ""
                            isCurrent: win.keyboardNav && grid.activeFocus && grid.currentIndex === Number(cell.model.index)
                            selectionMode: win.selectionMode
                            selected: Boolean(cell.model.selected)

                            onActivated: modifiers => win.activateRow(Number(cell.model.index), modifiers)
                            onPlayRequested: { win.keyboardNav = false; win.lib.play(Number(cell.model.id), String(cell.model.path || "")) }
                            onContextRequested: { win.keyboardNav = false; win.openContextAt(Number(cell.model.index)) }
                            onToggleWatchedRequested: win.toggleWatchedAt(Number(cell.model.id), Boolean(Number(cell.model.watched || 0)))
                            onChannelClicked: ch => win.filterByChannel(ch)
                            onTagClicked: tg => win.filterByTag(tg)
                        }
                    }
                }

                ListView {
                    id: listView
                    objectName: "listView"
                    visible: win.viewMode === "list"
                    anchors.fill: parent
                    anchors.leftMargin: 20
                    anchors.rightMargin: 8
                    anchors.topMargin: 14
                    anchors.bottomMargin: 10
                    clip: true
                    spacing: 8
                    focus: visible
                    keyNavigationEnabled: true
                    boundsBehavior: Flickable.StopAtBounds
                    model: win.lib
                    ScrollBar.vertical: AppScrollBar {}
                    onAtYEndChanged: {
                        if (atYEnd && win.lib.hasMore) {
                            win.lib.loadMore()
                        }
                    }

                    Keys.onPressed: event => {
                        if (event.key === Qt.Key_Up || event.key === Qt.Key_Down ||
                            event.key === Qt.Key_Tab || event.key === Qt.Key_Backtab) {
                            win.keyboardNav = true
                        }
                    }
                    Keys.onReturnPressed: win.activateRow(currentIndex, 0)
                    Keys.onEnterPressed: win.activateRow(currentIndex, 0)
                    Keys.onSpacePressed: win.activateRow(currentIndex, 0)

                    delegate: VideoListRow {
                        id: lrow
                        required property var model

                        width: Math.max(0, listView.width - 12)
                        lib: win.lib
                        videoHash: String(lrow.model.hash || "")
                        videoPath: String(lrow.model.path || "")
                        videoTitle: String(lrow.model.title || "")
                        videoChannel: String(lrow.model.channel || "")
                        videoDuration: Number(lrow.model.duration || 0)
                        videoHeight: Number(lrow.model.height || 0)
                        videoSize: Number(lrow.model.size || 0)
                        videoWatched: Boolean(Number(lrow.model.watched || 0))
                        videoMissing: Boolean(Number(lrow.model.missing || 0))
                        videoRating: Number(lrow.model.rating || 0)
                        videoTags: lrow.model.tags ? String(lrow.model.tags) : ""
                        isCurrent: win.keyboardNav && listView.activeFocus && listView.currentIndex === Number(lrow.model.index)
                        selectionMode: win.selectionMode
                        selected: Boolean(lrow.model.selected)

                        onActivated: modifiers => win.activateRow(Number(lrow.model.index), modifiers)
                        onPlayRequested: { win.keyboardNav = false; win.lib.play(Number(lrow.model.id), String(lrow.model.path || "")) }
                        onContextRequested: { win.keyboardNav = false; win.openContextAt(Number(lrow.model.index)) }
                        onToggleWatchedRequested: win.toggleWatchedAt(Number(lrow.model.id), Boolean(Number(lrow.model.watched || 0)))
                        onChannelClicked: ch => win.filterByChannel(ch)
                        onTagClicked: tg => win.filterByTag(tg)
                    }
                }

                // Moderner Leerzustand
                ColumnLayout {
                    anchors.centerIn: parent
                    visible: win.lib.visibleCount === 0
                    spacing: 12

                    Rectangle {
                        Layout.alignment: Qt.AlignHCenter
                        Layout.preferredWidth: 56
                        Layout.preferredHeight: 56
                        radius: Theme.radiusLg
                        color: Theme.bgSurface
                        border.width: 1
                        border.color: Theme.borderSubtle

                        Icon {
                            anchors.centerIn: parent
                            name: win.lib.totalCount === 0 ? "film" : "search"
                            size: 26
                            color: Theme.textMuted
                        }
                    }

                    Label {
                        Layout.alignment: Qt.AlignHCenter
                        font.pixelSize: 16
                        font.weight: Font.DemiBold
                        color: Theme.textPrimary
                        text: win.lib.totalCount === 0
                            ? L10n.emptyLibraryTitle
                            : L10n.noVideosFound
                    }

                    Label {
                        Layout.alignment: Qt.AlignHCenter
                        font.pixelSize: 13
                        color: Theme.textSecondary
                        text: win.lib.totalCount === 0
                            ? L10n.emptyLibraryHint
                            : L10n.emptyHint
                    }

                    AppButton {
                        Layout.alignment: Qt.AlignHCenter
                        Layout.topMargin: 4
                        visible: win.lib.totalCount === 0 && !win.lib.busy
                        text: L10n.importFolder
                        iconName: "plus"
                        variant: "primary"
                        onClicked: fileDialogs.openImport()
                    }

                    AppButton {
                        Layout.alignment: Qt.AlignHCenter
                        Layout.topMargin: 4
                        visible: win.lib.totalCount > 0 && (filters.hasActiveFilter || topBar.searchText.trim().length > 0)
                        text: L10n.resetFilters
                        iconName: "rotateCcw"
                        variant: "secondary"
                        onClicked: win.resetAllFilters()
                    }
                }
            }

            // Schlanke Statusleiste inkl. Karten-Dichteregler
            Rectangle {
                Layout.fillWidth: true
                Layout.preferredHeight: Theme.statusBarHeight
                color: Theme.bgSidebar

                Rectangle {
                    anchors.top: parent.top
                    anchors.left: parent.left
                    anchors.right: parent.right
                    height: 1
                    color: Theme.borderSubtle
                }

                RowLayout {
                    anchors.fill: parent
                    anchors.leftMargin: 20
                    anchors.rightMargin: 20
                    spacing: 10

                    Label {
                        Layout.fillWidth: true
                        Layout.minimumWidth: 100
                        elide: Text.ElideRight
                        text: win.lib.matchedCount !== win.lib.totalCount
                            ? (win.lib.stats + "  ·  " + L10n.shownCount.replace("%1", String(win.lib.matchedCount)))
                            : win.lib.stats
                        textFormat: Text.PlainText
                        font.pixelSize: 11
                        color: Theme.textSecondary
                    }
                    Label {
                        visible: win.lib.busy || (win.lib.status.length > 0 && !win.downloader.busy)
                        text: win.lib.status
                        textFormat: Text.PlainText
                        elide: Text.ElideMiddle
                        horizontalAlignment: Text.AlignRight
                        Layout.fillWidth: true
                        Layout.minimumWidth: 0
                        Layout.maximumWidth: 320
                        font.pixelSize: 11
                        color: Theme.textMuted
                    }
                    ProgressBar {
                        visible: win.lib.busy
                        indeterminate: win.lib.busy && win.lib.progress <= 0
                        value: win.lib.progress
                        implicitWidth: 130
                    }
                    AppButton {
                        visible: win.lib.busy
                        enabled: !win.lib.cancelling
                        size: "sm"
                        variant: "ghost"
                        text: win.lib.cancelling ? L10n.cancellingImport : L10n.cancelImport
                        onClicked: win.lib.cancelImport()
                    }

                    // Kompakte Download-Fortschrittsanzeige (Klick öffnet Warteschlange)
                    Rectangle {
                        id: dlPill
                        visible: !win.lib.busy && win.downloader.busy
                        Layout.preferredHeight: 24
                        Layout.preferredWidth: Math.min(280, dlPillRow.implicitWidth + 16)
                        radius: Theme.radiusPill
                        color: (dlPillMouse.containsMouse || dlPill.activeFocus)
                               ? Theme.bgSurfaceActive : Theme.accentSubtle
                        border.width: dlPill.activeFocus ? 2 : 1
                        border.color: dlPill.activeFocus ? Theme.accentText : Theme.borderAccent
                        activeFocusOnTab: true
                        Accessible.role: Accessible.Button
                        Accessible.name: L10n.openQueue
                        Accessible.description: win.downloader.currentSummary
                        Accessible.onPressAction: downloads.show()
                        Keys.onReturnPressed: event => { downloads.show(); event.accepted = true }
                        Keys.onEnterPressed: event => { downloads.show(); event.accepted = true }
                        Keys.onSpacePressed: event => {
                            if (!event.isAutoRepeat) downloads.show()
                            event.accepted = true
                        }

                        RowLayout {
                            id: dlPillRow
                            anchors.fill: parent
                            anchors.leftMargin: 8
                            anchors.rightMargin: 8
                            spacing: 6
                            Icon { name: "download"; size: 12; color: Theme.accentText }
                            Label {
                                Layout.maximumWidth: 160
                                text: win.downloader.currentSummary
                                textFormat: Text.PlainText
                                elide: Text.ElideRight
                                font.pixelSize: 10
                                font.weight: Font.DemiBold
                                color: Theme.accentText
                            }
                            ProgressBar {
                                indeterminate: win.downloader.currentProgress < 0
                                value: Math.max(0, win.downloader.currentProgress)
                                implicitWidth: 56
                            }
                        }
                        MouseArea {
                            id: dlPillMouse
                            anchors.fill: parent
                            hoverEnabled: true
                            cursorShape: Qt.PointingHandCursor
                            onClicked: {
                                dlPill.forceActiveFocus()
                                downloads.show()
                            }
                        }
                        ToolTip.visible: dlPillMouse.containsMouse
                        ToolTip.delay: 300
                        ToolTip.text: L10n.openQueue
                    }

                    // Dezenter Karten-Dichteregler (nur in Kartenansicht)
                    Rectangle {
                        visible: win.viewMode === "grid" && !win.lib.busy
                        Layout.preferredHeight: 22
                        Layout.preferredWidth: densRow.implicitWidth + 6
                        radius: 5
                        color: Theme.bgInput
                        border.width: 1
                        border.color: Theme.borderSubtle

                        Row {
                            id: densRow
                            anchors.centerIn: parent
                            spacing: 1

                            Repeater {
                                model: [
                                    { id: "compact", label: "S", tip: L10n.compactCards },
                                    { id: "normal", label: "M", tip: L10n.normalCards },
                                    { id: "large", label: "L", tip: L10n.largeCards }
                                ]
                                delegate: Rectangle {
                                    id: dBtn
                                    required property var modelData
                                    readonly property string dId: String(modelData.id)
                                    readonly property bool sel: win.cardDensity === dId

                                    width: 22
                                    height: 16
                                    radius: 3
                                    color: sel ? Theme.bgSurfaceElevated
                                         : ((dMouse.containsMouse || dBtn.activeFocus) ? Theme.bgSurface : "transparent")
                                    border.width: dBtn.activeFocus ? 1 : 0
                                    border.color: Theme.accentText
                                    activeFocusOnTab: true
                                    Accessible.role: Accessible.RadioButton
                                    Accessible.name: String(dBtn.modelData.tip)
                                    Accessible.checkable: true
                                    Accessible.checked: dBtn.sel
                                    Accessible.onPressAction: win.cardDensity = dBtn.dId
                                    Keys.onReturnPressed: event => { win.cardDensity = dBtn.dId; event.accepted = true }
                                    Keys.onEnterPressed: event => { win.cardDensity = dBtn.dId; event.accepted = true }
                                    Keys.onSpacePressed: event => {
                                        if (!event.isAutoRepeat) win.cardDensity = dBtn.dId
                                        event.accepted = true
                                    }
                                    Label {
                                        anchors.centerIn: parent
                                        text: String(dBtn.modelData.label)
                                        font.pixelSize: 10
                                        font.weight: dBtn.sel ? Font.Bold : Font.Medium
                                        color: dBtn.sel ? Theme.textPrimary : Theme.textMuted
                                    }
                                    MouseArea {
                                        id: dMouse
                                        anchors.fill: parent
                                        hoverEnabled: true
                                        cursorShape: Qt.PointingHandCursor
                                        onClicked: {
                                            dBtn.forceActiveFocus()
                                            win.cardDensity = dBtn.dId
                                        }
                                    }
                                    ToolTip.visible: dMouse.containsMouse
                                    ToolTip.delay: 300
                                    ToolTip.text: String(dBtn.modelData.tip)
                                }
                            }
                        }
                    }
                }
            }
        }
    }

    // Drag & Drop von Ordnern ins Hauptfenster (bei offenen modalen Dialogen deaktiviert)
    DropArea {
        anchors.fill: parent
        enabled: !win.lib.busy && !win.modalOpen
        onEnabledChanged: if (!enabled) win.dropActive = false
        onEntered: drag => {
            if (drag.hasUrls && win.lib.firstDirectoryUrl(drag.urls).toString().length > 0) {
                drag.acceptProposedAction()
                win.dropActive = true
            } else {
                drag.accepted = false
            }
        }
        onExited: win.dropActive = false
        onDropped: drop => {
            win.dropActive = false
            if (drop.hasUrls) {
                const dirUrl = win.lib.firstDirectoryUrl(drop.urls)
                if (dirUrl.toString().length > 0) {
                    win.lib.importFolder(dirUrl)
                }
            }
        }
    }

    Rectangle {
        anchors.fill: parent
        visible: win.dropActive
        z: 50
        color: "#d4080c12"

        Rectangle {
            anchors.centerIn: parent
            width: 380
            height: 180
            radius: Theme.radiusLg
            color: Theme.bgSidebar
            border.width: 2
            border.color: Theme.accent

            ColumnLayout {
                anchors.centerIn: parent
                spacing: 10
                Rectangle {
                    Layout.alignment: Qt.AlignHCenter
                    Layout.preferredWidth: 52
                    Layout.preferredHeight: 52
                    radius: 26
                    color: Theme.accentSubtle
                    Icon { anchors.centerIn: parent; name: "folderOpen"; size: 24; color: Theme.accentText }
                }
                Label {
                    Layout.alignment: Qt.AlignHCenter
                    text: L10n.t("Ordner zum Importieren ablegen", "Drop folder to import")
                    font.pixelSize: 15
                    font.weight: Font.Bold
                    color: Theme.textPrimary
                }
                Label {
                    Layout.alignment: Qt.AlignHCenter
                    Layout.maximumWidth: 340
                    wrapMode: Text.Wrap
                    horizontalAlignment: Text.AlignHCenter
                    text: L10n.dropImportHint
                    font.pixelSize: 12
                    color: Theme.textSecondary
                }
            }
        }
    }

    // Toast-Benachrichtigung (unten mittig über der Statusleiste)
    ToastOverlay {
        id: toast
        objectName: "toast"
        parent: Overlay.overlay
        anchors.horizontalCenter: parent.horizontalCenter
        anchors.bottom: parent.bottom
        anchors.bottomMargin: win.modalOpen ? 10 : (Theme.statusBarHeight + 14)
        z: 100
    }

    VideoContextMenu {
        id: contextMenu
        lib: win.lib
        video: win.currentVideo
        rowIndex: win.currentRow
        totalVisible: win.lib.matchedCount
        playlistId: filters.playlist
        filtered: win.lib.playlistFiltered
        onDetailsRequested: details.open()
        onDeleteRequested: dialogs.openDeleteVideo(
            Number(win.currentVideo.id), String(win.currentVideo.title || ""))
        onFeedback: (msg, kind) => win.showToast(msg, kind)
    }

    VideoDetailDialog {
        id: details
        parent: Overlay.overlay
        maxWidth: win.width - 48
        maxHeight: win.height - 40
        shortcutsBlocked: dialogs.anyOpen || errorBox.visible || contextMenu.visible
        lib: win.lib
        video: win.currentVideo
        rowIndex: win.currentRow
        totalVisible: win.lib.matchedCount
        onStepRequested: delta => win.openVideoAt(win.currentRow + delta)
        onChannelClicked: ch => win.filterByChannel(ch)
        onDeleteRequested: dialogs.openDeleteVideo(
            Number(win.currentVideo.id), String(win.currentVideo.title || ""))
        onFeedback: (msg, kind) => win.showToast(msg, kind)
    }

    StatsDialog {
        id: stats
        parent: Overlay.overlay
        maxWidth: win.width - 48
        maxHeight: win.height - 40
        lib: win.lib
        onTagSelected: tagName => {
            win.filterOpen = true
            filters.setTagFilter(tagName)
        }
    }

    TagManagerDialog {
        id: tagManager
        parent: Overlay.overlay
        maxWidth: win.width - 56
        maxHeight: win.height - 56
        lib: win.lib
        onFeedback: (msg, kind) => win.showToast(msg, kind)
    }

    SuggestionsDialog {
        id: suggestions
        parent: Overlay.overlay
        maxWidth: win.width - 56
        maxHeight: win.height - 80
        lib: win.lib
        onFeedback: (msg, kind) => win.showToast(msg, kind)
    }

    DownloadDialog {
        id: downloads
        parent: Overlay.overlay
        maxWidth: win.width - 56
        maxHeight: win.height - 56
        lib: win.lib
        downloader: win.downloader
        onFeedback: (msg, kind) => win.showToast(msg, kind)
        onOpenVideoRequested: videoId => win.openVideoById(videoId)
    }

    SettingsDialog {
        id: settings
        parent: Overlay.overlay
        maxWidth: win.width - 56
        maxHeight: win.height - 56
        lib: win.lib
        downloader: win.downloader
        viewMode: win.viewMode
        cardDensity: win.cardDensity
        sidebarCollapsed: win.sidebarCollapsed
        uiLanguage: win.uiLanguage
        onViewModeSelected: mode => win.viewMode = mode
        onCardDensitySelected: density => win.cardDensity = density
        onSidebarCollapsedSelected: collapsed => win.sidebarCollapsed = collapsed
        onUiLanguageSelected: lang => win.uiLanguage = lang
        onFeedback: (msg, kind) => win.showToast(msg, kind)
    }

    ShortcutsDialog {
        id: shortcuts
        parent: Overlay.overlay
        maxWidth: win.width - 56
        maxHeight: win.height - 56
    }

    AboutDialog {
        id: about
        parent: Overlay.overlay
        maxWidth: win.width - 56
        maxHeight: win.height - 56
        lib: win.lib
    }

    AppDialogs {
        id: dialogs
        lib: win.lib
        dialogParent: Overlay.overlay
        onPlaylistDeleted: playlistId => {
            if (filters.playlist === playlistId) {
                filters.clearPlaylist()
            }
        }
        onVideosRemoved: count => win.showUndoToast(count)
        onFeedback: (msg, kind) => win.showToast(msg, kind)
    }

    // Einheitlicher Studio-Fehlerdialog
    Dialog {
        id: errorBox
        parent: Overlay.overlay
        anchors.centerIn: parent
        width: Math.min(520, win.width - 48)
        modal: true
        padding: 0
        background: Rectangle {
            radius: Theme.radiusLg
            color: Theme.bgSidebar
            border.width: 1
            border.color: Theme.borderStrong
        }
        Overlay.modal: Rectangle { color: Theme.bgModalDim }

        contentItem: ColumnLayout {
            spacing: 0

            RowLayout {
                Layout.fillWidth: true
                Layout.leftMargin: 18
                Layout.rightMargin: 12
                Layout.topMargin: 14
                Layout.bottomMargin: 12
                spacing: 9

                Rectangle {
                    Layout.preferredWidth: 28; Layout.preferredHeight: 28; radius: Theme.radiusSm
                    color: Theme.dangerSubtle
                    Icon { anchors.centerIn: parent; name: "alertCircle"; size: 15; color: Theme.danger }
                }
                Label {
                    Layout.fillWidth: true
                    text: L10n.t("Hinweis / Fehler", "Notice / Error")
                    font.pixelSize: 15
                    font.weight: Font.Bold
                    color: Theme.textPrimary
                }
                AppButton {
                    iconName: "close"
                    variant: "ghost"
                    size: "sm"
                    tooltip: L10n.close
                    onClicked: errorBox.close()
                }
            }

            Rectangle {
                Layout.fillWidth: true
                Layout.leftMargin: 1; Layout.rightMargin: 1
                Layout.preferredHeight: 1
                color: Theme.borderSubtle
            }

            ScrollView {
                id: errorScroll
                Layout.fillWidth: true
                Layout.preferredHeight: Math.min(300, Math.max(56, errorText.implicitHeight + 32))
                contentWidth: availableWidth
                clip: true
                ScrollBar.vertical: AppScrollBar {}

                Item {
                    width: errorScroll.availableWidth
                    implicitHeight: errorText.implicitHeight + 32

                    Label {
                        id: errorText
                        width: Math.max(120, errorScroll.availableWidth - 36)
                        x: 18
                        y: 16
                        wrapMode: Text.Wrap
                        textFormat: Text.PlainText
                        font.pixelSize: 13
                        lineHeight: 1.35
                        color: Theme.textSecondary
                    }
                }
            }

            RowLayout {
                Layout.fillWidth: true
                Layout.leftMargin: 18; Layout.rightMargin: 18; Layout.bottomMargin: 14
                Item { Layout.fillWidth: true }
                AppButton {
                    text: L10n.close
                    variant: "secondary"
                    onClicked: errorBox.close()
                }
            }
        }
    }
}
