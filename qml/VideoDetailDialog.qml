pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Filmspind

Dialog {
    id: dlg

    required property Library lib
    property var video: ({})
    property int rowIndex: -1
    property int totalVisible: 0
    property real maxWidth: 660
    property real maxHeight: 740
    property bool shortcutsBlocked: false

    signal deleteRequested()
    signal stepRequested(int delta)
    signal channelClicked(string channelName)
    signal feedback(string message, string kind)

    readonly property bool canPrev: rowIndex > 0
    readonly property bool canNext: rowIndex >= 0 && rowIndex < totalVisible - 1
    readonly property var playlists: lib ? lib.playlists : []

    readonly property int videoId: Number(video.id || 0)
    readonly property string videoHash: String(video.hash || "")
    readonly property string videoPath: String(video.path || "")
    readonly property string videoSourceUrl: String(video.source_url || "")
    readonly property real videoDuration: Number(video.duration || 0)
    readonly property int videoWidth: Number(video.width || 0)
    readonly property int videoHeight: Number(video.height || 0)
    readonly property int currentRating: Format.clampRating(Number(video.rating || 0))
    readonly property bool isWatched: Boolean(Number(video.watched || 0))
    readonly property bool isMissing: Boolean(Number(video.missing || 0))
    readonly property var paletteColors: Theme.channelPalette(String(video.channel || video.title || ""))
    readonly property string thumbSource: (visible && lib && lib.thumbnailRevision >= 0 && videoHash)
        ? lib.thumbnailUrl(videoHash, videoPath, videoDuration)
        : ""
    readonly property var currentTags: video.tags ? String(video.tags).split(", ").filter(t => t.length > 0) : []

    objectName: "details"
    modal: true
    anchors.centerIn: parent
    width: Math.min(660, Math.max(400, maxWidth))
    height: Math.min(732, Math.max(400, maxHeight))
    padding: 0
    topPadding: 0
    bottomPadding: 0
    leftPadding: 0
    rightPadding: 0

    background: Rectangle {
        radius: Theme.radiusLg
        color: Theme.bgSidebar
        border.width: 1
        border.color: Theme.borderStrong
    }

    Overlay.modal: Rectangle {
        color: Theme.bgModalDim
    }

    readonly property bool navShortcutsEnabled: dlg.visible && !dlg.shortcutsBlocked &&
        !playlistMenu.visible && !tagActions.open &&
        !tagsSection.editing && !pathField.activeFocus && !descArea.activeFocus

    Shortcut {
        sequence: "Left"
        enabled: dlg.navShortcutsEnabled && dlg.canPrev
        onActivated: dlg.stepRequested(-1)
    }
    Shortcut {
        sequence: "Right"
        enabled: dlg.navShortcutsEnabled && dlg.canNext
        onActivated: dlg.stepRequested(1)
    }

    onVideoIdChanged: tagsSection.clear()
    onClosed: tagsSection.clear()

    component MetaTile: Rectangle {
        id: tile
        property string caption: ""
        property string val: ""
        Layout.fillWidth: true
        Layout.preferredHeight: 46
        radius: Theme.radiusSm
        color: Theme.bgSurface
        border.width: 1
        border.color: Theme.borderSubtle

        ColumnLayout {
            anchors.centerIn: parent
            spacing: 1
            Label {
                Layout.alignment: Qt.AlignHCenter
                text: tile.caption
                font.pixelSize: 10
                color: Theme.textMuted
            }
            Label {
                Layout.alignment: Qt.AlignHCenter
                text: tile.val
                textFormat: Text.PlainText
                font.pixelSize: 12
                font.weight: Font.DemiBold
                color: Theme.textPrimary
            }
        }
    }

    contentItem: ColumnLayout {
        spacing: 0

        // Scrollbarer Hauptteil inkl. Banner
        ScrollView {
            id: detailScroll
            Layout.fillWidth: true
            Layout.fillHeight: true
            contentWidth: availableWidth
            clip: true
            ScrollBar.vertical: AppScrollBar {}

            ColumnLayout {
                id: detailCol
                width: detailScroll.availableWidth
                spacing: 0

                VideoDetailBanner {
                    library: dlg.lib
                    videoId: dlg.videoId
                    videoPath: dlg.videoPath
                    thumbSource: dlg.thumbSource
                    paletteColors: dlg.paletteColors
                    rowIndex: dlg.rowIndex
                    totalVisible: dlg.totalVisible
                    canPrev: dlg.canPrev
                    canNext: dlg.canNext
                    videoHeight: dlg.videoHeight
                    videoDuration: dlg.videoDuration
                    onStepRequested: delta => dlg.stepRequested(delta)
                    onCloseRequested: dlg.close()
                }

                // Detail-Inhalt
                ColumnLayout {
                    Layout.fillWidth: true
                    Layout.leftMargin: 20
                    Layout.rightMargin: 20
                    Layout.topMargin: 14
                    Layout.bottomMargin: 16
                    spacing: 12

                    ColumnLayout {
                        Layout.fillWidth: true
                        spacing: 3
                        Label {
                            Layout.fillWidth: true
                            text: String(dlg.video.title || "")
                            textFormat: Text.PlainText
                            wrapMode: Text.Wrap
                            font.pixelSize: 18
                            font.weight: Font.Bold
                            color: Theme.textPrimary
                        }
                        Rectangle {
                            visible: dlg.isMissing
                            Layout.preferredHeight: 22
                            Layout.preferredWidth: missingRow.implicitWidth + 14
                            radius: 5
                            color: Theme.dangerSubtle
                            border.width: 1
                            border.color: Theme.danger

                            RowLayout {
                                id: missingRow
                                anchors.centerIn: parent
                                spacing: 5
                                Icon { name: "alertCircle"; size: 12; color: Theme.danger }
                                Label {
                                    text: L10n.fileMissing
                                    font.pixelSize: 11
                                    font.weight: Font.Bold
                                    color: Theme.danger
                                }
                            }
                        }
                        Label {
                            id: chLink
                            Layout.fillWidth: false
                            Layout.maximumWidth: Math.max(80, detailCol.width - 40)
                            text: dlg.video.channel ? String(dlg.video.channel) : L10n.unknownChannel
                            textFormat: Text.PlainText
                            elide: Text.ElideRight
                            font.pixelSize: 13
                            font.underline: Boolean(dlg.video.channel) && (chLinkMouse.containsMouse || chLink.activeFocus)
                            color: dlg.video.channel ? Theme.accentText : Theme.textMuted
                            activeFocusOnTab: Boolean(dlg.video.channel)
                            Accessible.role: Accessible.Link
                            Accessible.name: L10n.filterByChannel
                            Accessible.description: String(dlg.video.channel || "")
                            Accessible.onPressAction: {
                                dlg.channelClicked(String(dlg.video.channel))
                                dlg.close()
                            }
                            Keys.onReturnPressed: event => {
                                dlg.channelClicked(String(dlg.video.channel))
                                dlg.close()
                                event.accepted = true
                            }
                            Keys.onEnterPressed: event => {
                                dlg.channelClicked(String(dlg.video.channel))
                                dlg.close()
                                event.accepted = true
                            }
                            Keys.onSpacePressed: event => {
                                if (!event.isAutoRepeat) {
                                    dlg.channelClicked(String(dlg.video.channel))
                                    dlg.close()
                                }
                                event.accepted = true
                            }

                            MouseArea {
                                id: chLinkMouse
                                anchors.fill: parent
                                hoverEnabled: Boolean(dlg.video.channel)
                                enabled: Boolean(dlg.video.channel)
                                cursorShape: enabled ? Qt.PointingHandCursor : Qt.ArrowCursor
                                onClicked: {
                                    chLink.forceActiveFocus()
                                    dlg.channelClicked(String(dlg.video.channel))
                                    dlg.close()
                                }
                            }
                            ToolTip.visible: chLinkMouse.containsMouse && Boolean(dlg.video.channel)
                            ToolTip.delay: 300
                            ToolTip.text: L10n.filterByChannel
                        }
                    }

                    // Interaktionszeile: Sterne + Gesehen + Abspielen
                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 12

                        Rectangle {
                            Layout.preferredHeight: 36
                            Layout.preferredWidth: starRow.implicitWidth + 14
                            radius: Theme.radiusSm
                            color: Theme.bgSurface
                            border.width: 1
                            border.color: Theme.borderSubtle

                            Row {
                                id: starRow
                                anchors.centerIn: parent
                                spacing: 2
                                Repeater {
                                    model: 5
                                    delegate: Item {
                                        id: starItem
                                        required property int index
                                        readonly property int starValue: index + 1
                                        width: 26
                                        height: 26
                                        activeFocusOnTab: true
                                        Accessible.role: Accessible.Button
                                        Accessible.name: L10n.t("Bewertung %1 von 5", "Rating %1 of 5")
                                            .replace("%1", String(starItem.starValue))
                                        Accessible.onPressAction: {
                                            const next = (starItem.starValue === dlg.currentRating) ? 0 : starItem.starValue
                                            dlg.lib.rate(dlg.videoId, next)
                                        }
                                        Keys.onReturnPressed: event => {
                                            const next = (starItem.starValue === dlg.currentRating) ? 0 : starItem.starValue
                                            dlg.lib.rate(dlg.videoId, next)
                                            event.accepted = true
                                        }
                                        Keys.onEnterPressed: event => {
                                            const next = (starItem.starValue === dlg.currentRating) ? 0 : starItem.starValue
                                            dlg.lib.rate(dlg.videoId, next)
                                            event.accepted = true
                                        }
                                        Keys.onSpacePressed: event => {
                                            if (!event.isAutoRepeat) {
                                                const next = (starItem.starValue === dlg.currentRating) ? 0 : starItem.starValue
                                                dlg.lib.rate(dlg.videoId, next)
                                            }
                                            event.accepted = true
                                        }
                                        Label {
                                            anchors.centerIn: parent
                                            text: starItem.starValue <= dlg.currentRating ? "★" : "☆"
                                            font.pixelSize: 18
                                            color: starItem.starValue <= dlg.currentRating ? Theme.warning : Theme.textMuted
                                        }
                                        Rectangle {
                                            anchors.fill: parent
                                            radius: 4
                                            color: "transparent"
                                            border.width: starItem.activeFocus ? 2 : 0
                                            border.color: Theme.accentText
                                        }
                                        MouseArea {
                                            anchors.fill: parent
                                            hoverEnabled: true
                                            cursorShape: Qt.PointingHandCursor
                                            onClicked: {
                                                starItem.forceActiveFocus()
                                                const next = (starItem.starValue === dlg.currentRating) ? 0 : starItem.starValue
                                                dlg.lib.rate(dlg.videoId, next)
                                            }
                                        }
                                    }
                                }
                            }
                        }

                        Rectangle {
                            id: watchBtn
                            Layout.preferredHeight: 36
                            Layout.preferredWidth: watchRow.implicitWidth + 22
                            radius: Theme.radiusSm
                            color: dlg.isWatched ? Theme.successSubtle : Theme.bgSurface
                            border.width: watchBtn.activeFocus ? 2 : 1
                            border.color: watchBtn.activeFocus ? Theme.accentText
                                        : (dlg.isWatched ? Theme.success : Theme.borderSubtle)
                            activeFocusOnTab: true
                            Accessible.role: Accessible.Button
                            Accessible.name: L10n.t("Gesehen-Status umschalten", "Toggle watched status")
                            Accessible.checkable: true
                            Accessible.checked: dlg.isWatched
                            Accessible.onPressAction: dlg.lib.setWatched(dlg.videoId, !dlg.isWatched)
                            Keys.onReturnPressed: event => {
                                dlg.lib.setWatched(dlg.videoId, !dlg.isWatched)
                                event.accepted = true
                            }
                            Keys.onEnterPressed: event => {
                                dlg.lib.setWatched(dlg.videoId, !dlg.isWatched)
                                event.accepted = true
                            }
                            Keys.onSpacePressed: event => {
                                if (!event.isAutoRepeat)
                                    dlg.lib.setWatched(dlg.videoId, !dlg.isWatched)
                                event.accepted = true
                            }

                            Row {
                                id: watchRow
                                anchors.centerIn: parent
                                spacing: 6
                                Icon {
                                    anchors.verticalCenter: parent.verticalCenter
                                    name: dlg.isWatched ? "check" : "eyeOff"
                                    size: 14
                                    color: dlg.isWatched ? Theme.success : Theme.textSecondary
                                }
                                Label {
                                    anchors.verticalCenter: parent.verticalCenter
                                    text: dlg.isWatched ? L10n.watched : L10n.unwatchedStatus
                                    font.pixelSize: 12
                                    font.weight: Font.Medium
                                    color: dlg.isWatched ? Theme.success : Theme.textSecondary
                                }
                            }
                            MouseArea {
                                anchors.fill: parent
                                hoverEnabled: true
                                cursorShape: Qt.PointingHandCursor
                                onClicked: {
                                    watchBtn.forceActiveFocus()
                                    dlg.lib.setWatched(dlg.videoId, !dlg.isWatched)
                                }
                            }
                        }

                        Item { Layout.fillWidth: true }

                        AppButton {
                            id: plAddBtn
                            text: L10n.playlist
                            iconName: "playlistAdd"
                            variant: "secondary"
                            tooltip: L10n.addToPlaylist
                            onClicked: playlistMenu.popup(plAddBtn, 0, plAddBtn.height + 4)
                        }

                        AppButton {
                            text: L10n.play
                            iconName: "play"
                            variant: "primary"
                            onClicked: dlg.lib.play(dlg.videoId, dlg.videoPath)
                        }
                    }

                    // Metadaten-Kacheln
                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 8

                        MetaTile {
                            caption: L10n.resolution
                            val: (dlg.videoWidth > 0 && dlg.videoHeight > 0)
                                 ? (dlg.videoWidth + "×" + dlg.videoHeight) : "–"
                        }
                        MetaTile {
                            caption: "FPS"
                            val: Number(dlg.video.fps || 0) > 0
                                 ? (Math.round(Number(dlg.video.fps)) + " fps") : "–"
                        }
                        MetaTile {
                            caption: L10n.duration
                            val: Format.formatDuration(dlg.videoDuration)
                        }
                        MetaTile {
                            caption: L10n.t("Größe", "Size")
                            val: Format.formatSize(Number(dlg.video.size || 0))
                        }
                        MetaTile {
                            caption: L10n.t("Importiert", "Imported")
                            val: Format.formatDate(String(dlg.video.imported || ""))
                        }
                    }

                    // Dateipfad
                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 6

                        TextField {
                            id: pathField
                            Layout.fillWidth: true
                            Layout.preferredHeight: 34
                            readOnly: true
                            selectByMouse: true
                            text: dlg.videoPath
                            font.pixelSize: 12
                            color: Theme.textSecondary
                            leftPadding: 10
                            rightPadding: 10
                            verticalAlignment: TextInput.AlignVCenter
                            background: Rectangle {
                                radius: Theme.radiusSm
                                color: Theme.bgInput
                                border.width: 1
                                border.color: Theme.borderSubtle
                            }
                        }
                        AppButton {
                            iconName: "copy"
                            variant: "secondary"
                            tooltip: L10n.copyPath
                            onClicked: {
                                dlg.lib.copyToClipboard(dlg.videoPath)
                                dlg.feedback(L10n.pathCopied, "info")
                            }
                        }
                        AppButton {
                            iconName: "folder"
                            variant: "secondary"
                            tooltip: L10n.showInFileManager
                            onClicked: dlg.lib.revealInFileManager(dlg.videoPath)
                        }
                        AppButton {
                            visible: dlg.videoSourceUrl.length > 0
                            iconName: "external"
                            variant: "secondary"
                            tooltip: L10n.openSourceInBrowser
                            onClicked: dlg.lib.openSourceUrl(dlg.videoSourceUrl)
                        }
                    }

                    // Beschreibung
                    Rectangle {
                        Layout.fillWidth: true
                        Layout.preferredHeight: Math.min(130, Math.max(58, descArea.contentHeight + 22))
                        radius: Theme.radiusSm
                        color: Theme.bgSurface
                        border.width: 1
                        border.color: Theme.borderSubtle

                        ScrollView {
                            anchors.fill: parent
                            anchors.margins: 4
                            contentWidth: availableWidth
                            clip: true
                            ScrollBar.vertical: AppScrollBar {}
                            TextArea {
                                id: descArea
                                readOnly: true
                                selectByMouse: true
                                wrapMode: Text.Wrap
                                textFormat: Text.PlainText
                                font.pixelSize: 12
                                color: Theme.textSecondary
                                text: String(dlg.video.description || "")
                                background: null

                                Label {
                                    anchors.left: parent.left
                                    anchors.right: parent.right
                                    anchors.top: parent.top
                                    anchors.leftMargin: descArea.leftPadding
                                    anchors.rightMargin: descArea.rightPadding
                                    anchors.topMargin: descArea.topPadding
                                    visible: descArea.text.length === 0
                                    text: L10n.noDescription
                                    font.pixelSize: 12
                                    color: Theme.textMuted
                                    wrapMode: Text.Wrap
                                }
                            }
                        }
                    }

                    VideoDetailTags {
                        id: tagsSection
                        Layout.fillWidth: true
                        lib: dlg.lib
                        videoId: dlg.videoId
                        tags: dlg.currentTags
                        onTagActionsRequested: tagName => tagActions.popup(tagName)
                    }
                }
            }
        }

        // Footer
        Item {
            Layout.fillWidth: true
            Layout.preferredHeight: 52

            Rectangle {
                anchors.top: parent.top; anchors.left: parent.left; anchors.right: parent.right
                anchors.leftMargin: 1; anchors.rightMargin: 1
                height: 1; color: Theme.borderSubtle
            }

            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 20
                anchors.rightMargin: 20

                AppButton {
                    text: L10n.removeFromLibrary
                    iconName: "trash"
                    variant: "danger"
                    size: "sm"
                    onClicked: dlg.deleteRequested()
                }

                Item { Layout.fillWidth: true }

                AppButton {
                    text: L10n.close
                    variant: "secondary"
                    size: "sm"
                    onClicked: dlg.close()
                }
            }
        }
    }

    Menu {
        id: playlistMenu
        padding: 5
        width: 215
        background: Rectangle {
            radius: Theme.radiusMd
            color: Theme.bgPopup
            border.width: 1
            border.color: Theme.borderStrong
        }
        MenuItem {
            visible: dlg.playlists.length === 0
            implicitHeight: visible ? 30 : 0
            height: visible ? 30 : 0
            enabled: false
            leftPadding: 10
            rightPadding: 10
            contentItem: Text {
                text: L10n.noPlaylistsExist
                textFormat: Text.PlainText
                font.pixelSize: 12
                font.italic: true
                color: Theme.textMuted
                verticalAlignment: Text.AlignVCenter
                elide: Text.ElideRight
            }
            background: Item {}
        }
        Instantiator {
            model: dlg.playlists
            delegate: MenuItem {
                id: pmItem
                required property var modelData
                readonly property int pid: Number(modelData.id)
                readonly property string pname: String(modelData.name || "")
                implicitHeight: 32
                contentItem: Row {
                    spacing: 8
                    Icon { anchors.verticalCenter: parent.verticalCenter; name: "playlist"; size: 13; color: Theme.textSecondary }
                    Text {
                        anchors.verticalCenter: parent.verticalCenter
                        width: Math.max(40, pmItem.width - 42)
                        text: pmItem.pname
                        textFormat: Text.PlainText
                        elide: Text.ElideRight
                        font.pixelSize: 12
                        color: Theme.textPrimary
                    }
                }
                background: Rectangle {
                    radius: 5
                    color: pmItem.highlighted ? Theme.bgSurfaceHover : "transparent"
                }
                onTriggered: {
                    const res = dlg.lib.addToPlaylist(pmItem.pid, dlg.videoId)
                    if (res === Library.PlaylistAdded) {
                        dlg.feedback(L10n.addedToPlaylist.replace("%1", () => pmItem.pname), "success")
                    } else if (res === Library.PlaylistAlreadyExists) {
                        dlg.feedback(L10n.alreadyInPlaylist.replace("%1", () => pmItem.pname), "info")
                    }
                }
            }
            onObjectAdded: (index, object) => playlistMenu.insertItem(index + 1, object)
            onObjectRemoved: (index, object) => playlistMenu.removeItem(object)
        }
    }

    VideoTagMenu {
        id: tagActions
        lib: dlg.lib
        videoId: dlg.videoId
    }
}
