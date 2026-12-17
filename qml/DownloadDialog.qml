pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Dialogs
import QtQuick.Layouts
import Filmspind

Dialog {
    id: dlg

    required property Library lib
    required property Downloader downloader
    property real maxWidth: 680
    property real maxHeight: 680

    property string inlineMessage: ""
    property string inlineKind: "error"
    property int selectedPlaylistId: 0

    signal feedback(string message, string kind)
    signal openVideoRequested(int videoId)

    readonly property var qualityLabels: {
        const opts = downloader ? downloader.qualityOptions : []
        const out = []
        for (let i = 0; i < opts.length; ++i) {
            out.push(String(opts[i].label || ""))
        }
        return out
    }

    readonly property var qualityIds: {
        const opts = downloader ? downloader.qualityOptions : []
        const out = []
        for (let i = 0; i < opts.length; ++i) {
            out.push(String(opts[i].id || "best"))
        }
        return out
    }

    readonly property var playlistLabels: {
        const out = [L10n.noPlaylist]
        const pls = lib ? lib.playlists : []
        for (let i = 0; i < pls.length; ++i) {
            out.push(String(pls[i].name || ""))
        }
        return out
    }

    readonly property var playlistIds: {
        const out = [0]
        const pls = lib ? lib.playlists : []
        for (let i = 0; i < pls.length; ++i) {
            out.push(Number(pls[i].id || 0))
        }
        return out
    }

    objectName: "downloads"
    modal: true
    anchors.centerIn: parent
    width: Math.min(680, Math.max(460, maxWidth))
    height: Math.min(650, Math.max(420, maxHeight))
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
    Overlay.modal: Rectangle { color: Theme.bgModalDim }

    function syncQualityIndex(): void {
        if (!downloader) {
            return
        }
        const idx = qualityIds.indexOf(downloader.quality)
        qualityBox.currentIndex = idx >= 0 ? idx : 0
    }

    function syncPlaylistIndex(): void {
        const idx = playlistIds.indexOf(selectedPlaylistId)
        if (idx >= 0) {
            playlistBox.currentIndex = idx
        } else {
            selectedPlaylistId = 0
            playlistBox.currentIndex = 0
        }
    }

    function show(): void {
        inlineMessage = ""
        syncQualityIndex()
        syncPlaylistIndex()
        if (downloader) {
            downloader.refreshTools()
        }
        open()
        Qt.callLater(() => urlField.forceActiveFocus())
    }

    function submitUrl(): void {
        if (!downloader) {
            return
        }
        const raw = urlField.text.trim()
        if (raw.length === 0) {
            inlineKind = "error"
            inlineMessage = L10n.needYoutubeUrl
            return
        }
        const qId = qualityBox.currentIndex >= 0 && qualityBox.currentIndex < qualityIds.length
            ? qualityIds[qualityBox.currentIndex]
            : downloader.quality
        const res = downloader.enqueue(raw, qId, downloader.downloadDir, selectedPlaylistId)
        if (res.ok) {
            urlField.text = ""
            inlineMessage = ""
            dlg.feedback(String(res.message || L10n.queuedOk), "info")
        } else {
            inlineKind = String(res.kind || "error")
            inlineMessage = String(res.message || L10n.downloadStartFailed)
        }
    }

    function kindColor(kind: string): color {
        if (kind === "success") return Theme.success
        if (kind === "warning") return Theme.warning
        if (kind === "error") return Theme.danger
        return Theme.accentText
    }

    Connections {
        target: dlg.downloader
        function onQualityChanged(): void { dlg.syncQualityIndex() }
    }

    Connections {
        target: dlg.lib
        function onPlaylistsChanged(): void { Qt.callLater(dlg.syncPlaylistIndex) }
    }

    FolderDialog {
        id: targetDirDialog
        title: L10n.pickDownloadDir
        currentFolder: dlg.downloader ? dlg.downloader.downloadDirUrl() : ""
        onAccepted: {
            if (dlg.downloader) {
                dlg.downloader.setDownloadDirUrl(selectedFolder)
            }
        }
    }

    component StatusPill: Rectangle {
        id: pill
        property string label: ""
        property color fg: Theme.textSecondary
        property color bg: Theme.bgSurfaceElevated
        property color bd: "transparent"

        implicitHeight: 22
        implicitWidth: pLbl.implicitWidth + 14
        radius: Theme.radiusPill
        color: bg
        border.width: bd.a > 0 ? 1 : 0
        border.color: bd

        Label {
            id: pLbl
            anchors.centerIn: parent
            text: pill.label
            textFormat: Text.PlainText
            font.pixelSize: 10
            font.weight: Font.DemiBold
            color: pill.fg
        }
    }

    contentItem: ColumnLayout {
        spacing: 0

        // Header
        RowLayout {
            Layout.fillWidth: true
            Layout.leftMargin: 20
            Layout.rightMargin: 12
            Layout.topMargin: 14
            Layout.bottomMargin: 12
            spacing: 9

            Icon { name: "download"; size: 17; color: Theme.accentText }
            Label {
                text: L10n.youtubeDownloads
                font.pixelSize: 16
                font.weight: Font.Bold
                color: Theme.textPrimary
            }
            StatusPill {
                visible: dlg.downloader && dlg.downloader.activeCount > 0
                label: dlg.downloader ? (L10n.activeCount.replace("%1", String(dlg.downloader.activeCount))) : ""
                fg: Theme.accentText
                bg: Theme.accentSubtle
                bd: Theme.borderAccent
            }
            Item { Layout.fillWidth: true }
            AppButton {
                iconName: "close"
                variant: "ghost"
                size: "sm"
                tooltip: L10n.closeDownloadsContinue
                onClicked: dlg.close()
            }
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.leftMargin: 1
            Layout.rightMargin: 1
            Layout.preferredHeight: 1
            color: Theme.borderSubtle
        }

        ColumnLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.margins: 18
            spacing: 12

            DownloadToolSection {
                downloader: dlg.downloader
            }

            // URL-Eingabe & Optionen
            Rectangle {
                Layout.fillWidth: true
                Layout.preferredHeight: inputCol.implicitHeight + 22
                radius: Theme.radiusMd
                color: Theme.bgSurface
                border.width: 1
                border.color: Theme.borderSubtle

                ColumnLayout {
                    id: inputCol
                    anchors.fill: parent
                    anchors.margins: 11
                    spacing: 9

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 8

                        TextField {
                            id: urlField
                            objectName: "downloadUrlField"
                            Layout.fillWidth: true
                            Layout.preferredHeight: 36
                            selectByMouse: true
                            font.pixelSize: 13
                            color: Theme.textPrimary
                            leftPadding: 11
                            rightPadding: 11
                            verticalAlignment: TextInput.AlignVCenter
                            onTextChanged: if (dlg.inlineMessage.length > 0) dlg.inlineMessage = ""
                            onAccepted: dlg.submitUrl()
                            background: Rectangle {
                                radius: Theme.radiusSm
                                color: Theme.bgInput
                                border.width: 1
                                border.color: (dlg.inlineMessage.length > 0 && dlg.inlineKind === "error")
                                    ? Theme.danger : (urlField.activeFocus ? Theme.borderFocus : Theme.borderDefault)
                            }
                            Label {
                                anchors.left: parent.left
                                anchors.right: parent.right
                                anchors.verticalCenter: parent.verticalCenter
                                anchors.leftMargin: urlField.leftPadding
                                anchors.rightMargin: urlField.rightPadding
                                visible: urlField.text.length === 0 && !urlField.preeditText
                                text: L10n.urlPlaceholder
                                elide: Text.ElideRight
                                font.pixelSize: 12
                                color: Theme.textMuted
                            }
                            TapHandler {
                                acceptedButtons: Qt.RightButton
                                onTapped: (eventPoint, button) => {
                                    urlField.forceActiveFocus()
                                    urlContextMenu.popup(urlField, eventPoint.position.x, eventPoint.position.y)
                                }
                            }
                        }

                        AppButton {
                            objectName: "enqueueButton"
                            text: L10n.enqueue
                            iconName: "plus"
                            variant: "primary"
                            size: "md"
                            implicitHeight: 36
                            enabled: dlg.downloader && !dlg.downloader.updating
                            onClicked: dlg.submitUrl()
                        }
                    }

                    Label {
                        visible: dlg.inlineMessage.length > 0
                        Layout.fillWidth: true
                        wrapMode: Text.Wrap
                        text: dlg.inlineMessage
                        textFormat: Text.PlainText
                        font.pixelSize: 11
                        color: dlg.kindColor(dlg.inlineKind)
                    }

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 8

                        AppComboBox {
                            id: qualityBox
                            objectName: "downloadQualityBox"
                            Layout.preferredWidth: 164
                            Layout.minimumWidth: 110
                            Layout.fillWidth: dlg.width < 560
                            accentWhenSelected: false
                            model: dlg.qualityLabels
                            onActivated: idx => {
                                if (dlg.downloader && idx >= 0 && idx < dlg.qualityIds.length) {
                                    dlg.downloader.quality = dlg.qualityIds[idx]
                                }
                            }
                        }

                        AppComboBox {
                            id: playlistBox
                            objectName: "downloadPlaylistBox"
                            Layout.preferredWidth: 166
                            Layout.minimumWidth: 110
                            Layout.fillWidth: dlg.width < 560
                            leadingIcon: "playlist"
                            accentWhenSelected: true
                            model: dlg.playlistLabels
                            onActivated: idx => {
                                if (idx >= 0 && idx < dlg.playlistIds.length) {
                                    dlg.selectedPlaylistId = dlg.playlistIds[idx]
                                }
                            }
                        }

                        Rectangle {
                            Layout.fillWidth: true
                            Layout.minimumWidth: 110
                            Layout.preferredHeight: 34
                            radius: Theme.radiusSm
                            color: Theme.bgInput
                            border.width: 1
                            border.color: Theme.borderSubtle

                            RowLayout {
                                anchors.fill: parent
                                anchors.leftMargin: 9
                                anchors.rightMargin: 3
                                spacing: 6
                                Icon { name: "folder"; size: 13; color: Theme.textMuted }
                                Label {
                                    id: targetDirLbl
                                    Layout.fillWidth: true
                                    text: dlg.downloader && dlg.lib
                                        ? dlg.lib.prettyPath(dlg.downloader.downloadDir) : ""
                                    textFormat: Text.PlainText
                                    elide: Text.ElideMiddle
                                    font.pixelSize: 11
                                    color: Theme.textSecondary
                                    HoverHandler { id: targetDirHover }
                                    ToolTip {
                                        id: targetDirTip
                                        visible: targetDirLbl.truncated && targetDirHover.hovered
                                        delay: 300
                                        text: targetDirLbl.text
                                        padding: 6
                                        leftPadding: 9
                                        rightPadding: 9
                                        contentItem: Text {
                                            text: targetDirTip.text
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
                                AppButton {
                                    iconName: "folderOpen"
                                    variant: "ghost"
                                    size: "sm"
                                    implicitHeight: 26
                                    implicitWidth: 26
                                    tooltip: L10n.changeTargetDir
                                    onClicked: targetDirDialog.open()
                                }
                            }
                        }
                    }
                }
            }

            DownloadQueueSection {
                downloader: dlg.downloader
                onOpenVideoRequested: videoId => {
                    dlg.close()
                    dlg.openVideoRequested(videoId)
                }
            }

        }

        // Footer
        Item {
            Layout.fillWidth: true
            Layout.preferredHeight: 52

            Rectangle {
                anchors.top: parent.top
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.leftMargin: 1
                anchors.rightMargin: 1
                height: 1
                color: Theme.borderSubtle
            }

            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 20
                anchors.rightMargin: 20
                spacing: 12

                Label {
                    Layout.fillWidth: true
                    wrapMode: Text.Wrap
                    text: L10n.downloadDisclaimer
                    font.pixelSize: 11
                    color: Theme.textMuted
                }
                AppButton {
                    text: L10n.close
                    variant: "secondary"
                    onClicked: dlg.close()
                }
            }
        }
    }

    Menu {
        id: urlContextMenu
        objectName: "downloadUrlContextMenu"
        width: 164
        padding: 5

        background: Rectangle {
            radius: Theme.radiusMd
            color: Theme.bgPopup
            border.width: 1
            border.color: Theme.borderStrong
        }

        MenuItem {
            id: pasteItem
            objectName: "downloadUrlPasteItem"
            text: L10n.paste
            implicitHeight: 32
            leftPadding: 10
            rightPadding: 10
            enabled: urlField.canPaste
            opacity: enabled ? 1.0 : 0.42

            contentItem: Text {
                text: pasteItem.text
                textFormat: Text.PlainText
                font.pixelSize: 12
                font.weight: Font.Medium
                color: Theme.textPrimary
                verticalAlignment: Text.AlignVCenter
                elide: Text.ElideRight
            }

            background: Rectangle {
                radius: 5
                color: pasteItem.highlighted ? Theme.bgSurfaceHover : "transparent"
            }

            onTriggered: {
                urlField.forceActiveFocus()
                urlField.paste()
            }
        }
    }
}
