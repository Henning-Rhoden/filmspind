pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import Filmspind

Flow {
    id: bar

    property Library lib: null
    property string selectedChannel: ""
    property string debouncedTags: ""
    property int playlist: 0
    // Aktive Sidebar-Ansicht: "all" | "unwatched" | "topRated" | "playlist"
    property string section: "all"
    property bool batching: false
    property bool updatePending: false
    property bool reconciling: false

    signal filtersUpdated()

    readonly property var channelItems: lib ? lib.channels : []
    readonly property var playlistItems: lib ? lib.playlists : []
    readonly property var durationLabels: L10n.durationLabels
    readonly property var resLabels: L10n.resLabels
    readonly property var seenLabels: L10n.seenLabels
    readonly property var fileStatusLabels: L10n.fileStatusLabels
    readonly property var starLabels: L10n.starLabels
    readonly property var ageLabels: L10n.ageLabels

    readonly property string playlistName: {
        for (let i = 0; i < playlistItems.length; ++i) {
            if (Number(playlistItems[i].id) === playlist) {
                return String(playlistItems[i].name || "")
            }
        }
        return ""
    }

    readonly property int quickWatched: section === "unwatched" ? 2 : 0
    readonly property int quickRating: section === "topRated" ? 4 : 0
    readonly property int explicitWatched: seenBox.currentIndex
    readonly property int explicitRating: [0, -1, 1, 2, 3, 4, 5][Math.max(0, starsBox.currentIndex)]
    readonly property int effectiveWatched: explicitWatched > 0 ? explicitWatched : quickWatched
    readonly property int effectiveRating: explicitRating !== 0 ? explicitRating : quickRating

    readonly property var values: ({
        channel: selectedChannel,
        tags: debouncedTags,
        any: anyBox.checked,
        minDur: [0, 0, 300, 1200][Math.max(0, lengthBox.currentIndex)],
        maxDur: [0, 300, 1200, 0][Math.max(0, lengthBox.currentIndex)],
        height: [0, 720, 1080, 2160][Math.max(0, resBox.currentIndex)],
        watched: effectiveWatched,
        rating: effectiveRating,
        missing: [0, 1, 2][Math.max(0, fileBox.currentIndex)],
        days: [0, 7, 30, 365][Math.max(0, ageBox.currentIndex)],
        playlist: playlist
    })

    readonly property var parsedDebouncedTags: parseTags(debouncedTags)

    readonly property int activeFilterCount:
        (selectedChannel !== "" ? 1 : 0) +
        (parsedDebouncedTags.length > 0 ? 1 : 0) +
        (lengthBox.currentIndex > 0 ? 1 : 0) +
        (resBox.currentIndex > 0 ? 1 : 0) +
        (seenBox.currentIndex > 0 ? 1 : 0) +
        (fileBox.currentIndex > 0 ? 1 : 0) +
        (starsBox.currentIndex > 0 ? 1 : 0) +
        (ageBox.currentIndex > 0 ? 1 : 0)

    readonly property bool hasActiveFilter: activeFilterCount > 0 || playlist > 0 ||
                                            quickWatched > 0 || quickRating > 0

    readonly property var activeChips: {
        const out = []
        if (selectedChannel !== "") {
            out.push({ key: "channel", label: L10n.channel, value: selectedChannel, accent: Theme.accentText.toString() })
        }
        const parts = parsedDebouncedTags
        for (let i = 0; i < parts.length; ++i) {
            const col = (lib && lib.colorRevision >= 0) ? lib.color(parts[i]) : Theme.accentText.toString()
            out.push({ key: "tag:" + Format.normalizeKey(parts[i]), label: L10n.tag, value: parts[i], accent: col })
        }
        if (lengthBox.currentIndex > 0) {
            out.push({ key: "length", label: L10n.duration, value: durationLabels[lengthBox.currentIndex], accent: Theme.textSecondary.toString() })
        }
        if (resBox.currentIndex > 0) {
            out.push({ key: "res", label: L10n.resolution, value: resLabels[resBox.currentIndex], accent: Theme.purple.toString() })
        }
        if (seenBox.currentIndex > 0) {
            out.push({ key: "seen", label: L10n.status, value: seenLabels[seenBox.currentIndex], accent: Theme.success.toString() })
        }
        if (fileBox.currentIndex > 0) {
            out.push({ key: "file", label: L10n.fileStatus, value: fileStatusLabels[fileBox.currentIndex],
                       accent: (fileBox.currentIndex === 2 ? Theme.danger : Theme.success).toString() })
        }
        if (starsBox.currentIndex > 0) {
            out.push({ key: "stars", label: L10n.rating, value: starLabels[starsBox.currentIndex], accent: Theme.warning.toString() })
        }
        if (ageBox.currentIndex > 0) {
            out.push({ key: "age", label: L10n.period, value: ageLabels[ageBox.currentIndex], accent: Theme.textSecondary.toString() })
        }
        return out
    }

    spacing: 6

    onValuesChanged: {
        if (batching) {
            updatePending = true
            return
        }
        if (reconciling) {
            return
        }
        reconciling = true
        reconcileSection()
        reconciling = false
        filtersUpdated()
    }

    function beginBatch(): void {
        batching = true
    }

    function endBatch(emitNow: bool): void {
        batching = false
        const shouldEmit = emitNow && updatePending
        updatePending = false
        if (shouldEmit) {
            if (!reconciling) {
                reconciling = true
                reconcileSection()
                reconciling = false
            }
            filtersUpdated()
        }
    }

    function reconcileSection(): void {
        // Ein ausdrücklich gewählter Status oder eine Bewertung hebt eine
        // widersprechende Sidebar-Ansicht auf, damit Anzeige und Liste passen.
        if (section === "unwatched" && explicitWatched === 1) {
            section = "all"
        } else if (section === "topRated" && explicitRating !== 0 && explicitRating < 4) {
            section = "all"
        }
    }

    function parseTags(raw: string): var {
        const parts = String(raw || "").split(",")
        const out = []
        const seen = ({})
        for (let i = 0; i < parts.length; ++i) {
            const clean = parts[i].trim()
            if (!clean) {
                continue
            }
            const key = Format.normalizeKey(clean)
            if (!key || Format.hasKey(seen, key)) {
                continue
            }
            seen[key] = true
            out.push(clean)
        }
        return out
    }

    function selectSection(sectionName: string): void {
        const next = (sectionName === "unwatched" || sectionName === "topRated") ? sectionName : "all"
        const wasBatching = batching
        if (!wasBatching) {
            beginBatch()
        }
        seenBox.currentIndex = 0
        starsBox.currentIndex = 0
        playlist = 0
        section = next
        if (!wasBatching) {
            endBatch(true)
        }
    }

    function selectPlaylist(playlistId: int): void {
        if (playlistId <= 0) {
            selectSection("all")
            return
        }
        const wasBatching = batching
        if (!wasBatching) {
            beginBatch()
        }
        seenBox.currentIndex = 0
        starsBox.currentIndex = 0
        section = "playlist"
        playlist = playlistId
        if (!wasBatching) {
            endBatch(true)
        }
    }

    function clearPlaylist(): void {
        const wasBatching = batching
        if (!wasBatching) {
            beginBatch()
        }
        playlist = 0
        if (section === "playlist") {
            section = "all"
        }
        if (!wasBatching) {
            endBatch(true)
        }
    }

    function setChannelFilter(channelName: string): void {
        selectedChannel = String(channelName || "")
        syncChannelIndex()
    }

    function setTagFilter(tagName: string): void {
        tagsField.text = tagName
        tagTimer.stop()
        debouncedTags = tagName
    }

    function addTagFilter(tagName: string): void {
        const clean = String(tagName || "").trim()
        const key = Format.normalizeKey(clean)
        if (!key) {
            return
        }
        const existing = parseTags(tagsField.text)
        if (existing.some(t => Format.normalizeKey(t) === key)) {
            if (debouncedTags !== tagsField.text) {
                tagTimer.stop()
                debouncedTags = tagsField.text
            }
            return
        }
        existing.push(clean)
        const joined = existing.join(", ")
        tagsField.text = joined
        tagTimer.stop()
        debouncedTags = joined
    }

    function removeFilterKey(key: string): void {
        if (key === "channel") {
            selectedChannel = ""
            channelBox.currentIndex = 0
        } else if (key.startsWith("tag:")) {
            const target = Format.normalizeKey(key.slice(4))
            const kept = parseTags(tagsField.text).filter(t => Format.normalizeKey(t) !== target)
            const joined = kept.join(", ")
            tagsField.text = joined
            tagTimer.stop()
            debouncedTags = joined
        } else if (key === "length") {
            lengthBox.currentIndex = 0
        } else if (key === "res") {
            resBox.currentIndex = 0
        } else if (key === "seen") {
            seenBox.currentIndex = 0
        } else if (key === "file") {
            fileBox.currentIndex = 0
        } else if (key === "stars") {
            starsBox.currentIndex = 0
        } else if (key === "age") {
            ageBox.currentIndex = 0
        }
    }

    function resetFiltersOnly(): void {
        const wasBatching = batching
        if (!wasBatching) {
            beginBatch()
        }
        selectedChannel = ""
        channelBox.currentIndex = 0
        tagsField.text = ""
        tagTimer.stop()
        debouncedTags = ""
        anyBox.checked = false
        lengthBox.currentIndex = 0
        resBox.currentIndex = 0
        seenBox.currentIndex = 0
        fileBox.currentIndex = 0
        starsBox.currentIndex = 0
        ageBox.currentIndex = 0
        if (!wasBatching) {
            endBatch(true)
        }
    }

    function reset(): void {
        const wasBatching = batching
        if (!wasBatching) {
            beginBatch()
        }
        resetFiltersOnly()
        playlist = 0
        section = "all"
        if (!wasBatching) {
            endBatch(true)
        }
    }

    function syncChannelIndex(): void {
        if (!selectedChannel) {
            channelBox.currentIndex = 0
            return
        }
        const idx = channelItems.findIndex(c => String(c.name) === selectedChannel)
        if (idx >= 0) {
            channelBox.currentIndex = idx + 1
        } else {
            selectedChannel = ""
            channelBox.currentIndex = 0
        }
    }

    function syncPlaylistExists(): void {
        if (playlist <= 0) {
            return
        }
        const idx = playlistItems.findIndex(p => Number(p.id) === playlist)
        if (idx < 0) {
            const wasBatching = batching
            if (!wasBatching) {
                beginBatch()
            }
            playlist = 0
            if (section === "playlist") {
                section = "all"
            }
            if (!wasBatching) {
                endBatch(true)
            }
        }
    }

    onChannelItemsChanged: Qt.callLater(syncChannelIndex)
    onPlaylistItemsChanged: syncPlaylistExists()

    Timer {
        id: tagTimer
        interval: 180
        onTriggered: bar.debouncedTags = tagsField.text
    }

    AppComboBox {
        id: channelBox
        objectName: "channelBox"
        width: 128
        model: [L10n.anyChannel].concat(bar.channelItems.map(c => String(c.name)))
        onActivated: index => {
            bar.selectedChannel = index > 0 ? String(bar.channelItems[index - 1].name) : ""
        }
        ToolTip {
            id: chBoxTip
            visible: channelBox.hovered && channelBox.currentIndex > 0
            delay: 400
            text: channelBox.currentText
            padding: 6
            leftPadding: 9
            rightPadding: 9
            contentItem: Text {
                text: chBoxTip.text
                textFormat: Text.PlainText
                font.pixelSize: 12
                color: Theme.textPrimary
            }
            background: Rectangle {
                radius: Theme.radiusSm
                color: Theme.bgPopup
                border.width: 1
                border.color: Theme.borderStrong
            }
        }
    }

    TextField {
        id: tagsField
        objectName: "tagsField"
        width: 122
        height: 34
        font.pixelSize: 12
        color: Theme.textPrimary
        leftPadding: 10
        rightPadding: 10
        verticalAlignment: TextInput.AlignVCenter
        background: Rectangle {
            radius: Theme.radiusSm
            color: Theme.bgInput
            border.width: 1
            border.color: (bar.parseTags(tagsField.text).length > 0 || tagsField.activeFocus)
                        ? Theme.borderAccent : Theme.borderDefault
        }
        Label {
            anchors.verticalCenter: parent.verticalCenter
            anchors.left: parent.left
            anchors.leftMargin: 10
            anchors.right: parent.right
            anchors.rightMargin: 10
            visible: tagsField.text.length === 0 && !tagsField.preeditText
            text: L10n.tagsComma
            elide: Text.ElideRight
            font.pixelSize: 12
            color: Theme.textMuted
        }
        onTextChanged: tagTimer.restart()
        onAccepted: {
            tagTimer.stop()
            bar.debouncedTags = text
        }
    }

    CheckBox {
        id: anyBox
        objectName: "anyBox"
        height: 34
        leftPadding: 9
        rightPadding: 10
        spacing: 6
        font.pixelSize: 12
        text: L10n.orLabel
        hoverEnabled: true

        background: Rectangle {
            radius: Theme.radiusSm
            color: anyBox.checked ? Theme.accentSubtle
                 : (anyBox.hovered ? Theme.bgSurfaceHover : Theme.bgInput)
            border.width: 1
            border.color: anyBox.checked ? Theme.borderAccent
                        : (anyBox.hovered ? Theme.borderStrong : Theme.borderDefault)
            Behavior on color { ColorAnimation { duration: 100 } }
            Behavior on border.color { ColorAnimation { duration: 100 } }
        }

        indicator: Rectangle {
            x: anyBox.leftPadding
            y: (anyBox.height - height) / 2
            implicitWidth: 15
            implicitHeight: 15
            radius: 4
            color: anyBox.checked ? Theme.accent : Theme.bgSurface
            border.width: 1
            border.color: anyBox.checked ? Theme.accent : Theme.borderStrong

            Icon {
                anchors.centerIn: parent
                visible: anyBox.checked
                name: "check"
                size: 10
                color: "#ffffff"
            }
        }

        contentItem: Label {
            leftPadding: anyBox.indicator.width + anyBox.spacing
            text: anyBox.text
            font.pixelSize: anyBox.font.pixelSize
            font.weight: anyBox.checked ? Font.DemiBold : Font.Medium
            color: anyBox.checked ? Theme.accentText : Theme.textSecondary
            verticalAlignment: Text.AlignVCenter
        }

        HoverHandler {
            cursorShape: Qt.PointingHandCursor
        }

        ToolTip.visible: hovered
        ToolTip.delay: 300
        ToolTip.text: L10n.orTip
    }

    AppComboBox {
        id: lengthBox
        objectName: "lengthBox"
        width: 108
        model: bar.durationLabels
    }

    AppComboBox {
        id: resBox
        objectName: "resBox"
        width: 134
        model: bar.resLabels
    }

    AppComboBox {
        id: seenBox
        objectName: "seenBox"
        width: 106
        model: bar.seenLabels
    }

    AppComboBox {
        id: fileBox
        objectName: "fileBox"
        width: 124
        model: bar.fileStatusLabels
    }

    AppComboBox {
        id: starsBox
        objectName: "starsBox"
        width: 152
        model: bar.starLabels
    }

    AppComboBox {
        id: ageBox
        objectName: "ageBox"
        width: 134
        model: bar.ageLabels
    }
}
