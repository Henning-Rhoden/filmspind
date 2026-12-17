pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Filmspind

Item {
    id: root

    required property Library lib
    property Item dialogParent: null

    readonly property bool anyOpen: newListDlg.visible || renameListDlg.visible ||
                                    deleteListDlg.visible || deleteVideoDlg.visible ||
                                    bulkTagDlg.visible || bulkDeleteDlg.visible

    signal playlistDeleted(int playlistId)
    signal feedback(string message, string kind)

    function openNewPlaylist(): void {
        newNameField.clear()
        newListDlg.open()
        Qt.callLater(() => newNameField.forceActiveFocus())
    }

    function openRenamePlaylist(playlistId: int, currentName: string): void {
        renameListDlg.playlistId = playlistId
        renameNameField.text = currentName
        renameListDlg.open()
        Qt.callLater(() => {
            renameNameField.forceActiveFocus()
            renameNameField.selectAll()
        })
    }

    function openDeletePlaylist(playlistId: int, name: string): void {
        deleteListDlg.playlistId = playlistId
        deleteListDlg.playlistName = name
        deleteListDlg.open()
    }

    function openDeleteVideo(videoId: int, title: string): void {
        deleteVideoDlg.videoId = videoId
        deleteVideoDlg.videoTitle = title
        deleteVideoDlg.open()
    }

    function openBulkTag(): void {
        bulkTagDlg.videoCount = root.lib.selectionCount
        bulkTagField.clear()
        bulkTagDlg.open()
        Qt.callLater(() => bulkTagField.forceActiveFocus())
    }

    function openDeleteVideos(count: int): void {
        bulkDeleteDlg.videoCount = count
        bulkDeleteDlg.open()
    }

    component StudioModal: Dialog {
        id: sm
        property string heading: ""
        property string iconName: ""
        property color iconTint: Theme.accentText
        property string confirmText: L10n.save
        property string confirmVariant: "primary"
        property real preferredWidth: 410
        property bool confirmEnabled: true
        default property alias bodyData: bodySlot.data

        signal confirmed()

        parent: root.dialogParent
        anchors.centerIn: parent
        width: Math.min(preferredWidth, root.dialogParent ? Math.max(300, root.dialogParent.width - 36) : preferredWidth)
        modal: true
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
                    visible: sm.iconName.length > 0
                    Layout.preferredWidth: 28
                    Layout.preferredHeight: 28
                    radius: Theme.radiusSm
                    color: Format.withAlpha(sm.iconTint.toString(), 0.14)
                    Icon {
                        anchors.centerIn: parent
                        name: sm.iconName
                        size: 14
                        color: sm.iconTint
                    }
                }
                Label {
                    Layout.fillWidth: true
                    text: sm.heading
                    font.pixelSize: 15
                    font.weight: Font.Bold
                    color: Theme.textPrimary
                    elide: Text.ElideRight
                }
                AppButton {
                    iconName: "close"
                    variant: "ghost"
                    size: "sm"
                    tooltip: L10n.close
                    onClicked: sm.reject()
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
                id: bodySlot
                Layout.fillWidth: true
                Layout.margins: 18
                spacing: 8
            }

            Item {
                Layout.fillWidth: true
                Layout.preferredHeight: 54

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
                    anchors.leftMargin: 18
                    anchors.rightMargin: 18
                    spacing: 8

                    Item { Layout.fillWidth: true }
                    AppButton {
                        text: L10n.cancel
                        variant: "secondary"
                        onClicked: sm.reject()
                    }
                    AppButton {
                        text: sm.confirmText
                        variant: sm.confirmVariant
                        enabled: sm.confirmEnabled
                        onClicked: sm.confirmed()
                    }
                }
            }
        }
    }

    StudioModal {
        id: newListDlg
        heading: L10n.t("Neue Playlist", "New playlist")
        iconName: "playlistAdd"
        confirmText: L10n.t("Erstellen", "Create")
        confirmEnabled: newNameField.text.trim().length > 0

        TextField {
            id: newNameField
            Layout.fillWidth: true
            Layout.preferredHeight: 36
            font.pixelSize: 13
            color: Theme.textPrimary
            leftPadding: 11
            rightPadding: 11
            verticalAlignment: TextInput.AlignVCenter
            background: Rectangle {
                radius: Theme.radiusSm
                color: Theme.bgInput
                border.width: 1
                border.color: newNameField.activeFocus ? Theme.borderAccent : Theme.borderDefault
            }
            Label {
                anchors.verticalCenter: parent.verticalCenter
                anchors.left: parent.left; anchors.leftMargin: 11
                anchors.right: parent.right; anchors.rightMargin: 11
                visible: newNameField.text.length === 0 && !newNameField.preeditText
                text: L10n.t("Name der Playlist", "Playlist name")
                elide: Text.ElideRight
                font.pixelSize: 13
                color: Theme.textMuted
            }
            onAccepted: if (text.trim().length > 0) newListDlg.confirmed()
        }

        onConfirmed: {
            const name = newNameField.text.trim()
            if (root.lib.createPlaylist(name)) {
                root.feedback(L10n.t("Playlist „%1“ erstellt", "Playlist “%1” created").replace("%1", () => name), "success")
                accept()
            }
        }
        onClosed: newNameField.clear()
    }

    StudioModal {
        id: renameListDlg
        property int playlistId: 0
        heading: L10n.t("Playlist umbenennen", "Rename playlist")
        iconName: "edit"
        confirmText: L10n.rename
        confirmEnabled: renameNameField.text.trim().length > 0

        TextField {
            id: renameNameField
            Layout.fillWidth: true
            Layout.preferredHeight: 36
            font.pixelSize: 13
            color: Theme.textPrimary
            leftPadding: 11
            rightPadding: 11
            verticalAlignment: TextInput.AlignVCenter
            background: Rectangle {
                radius: Theme.radiusSm
                color: Theme.bgInput
                border.width: 1
                border.color: renameNameField.activeFocus ? Theme.borderAccent : Theme.borderDefault
            }
            Label {
                anchors.verticalCenter: parent.verticalCenter
                anchors.left: parent.left; anchors.leftMargin: 11
                anchors.right: parent.right; anchors.rightMargin: 11
                visible: renameNameField.text.length === 0 && !renameNameField.preeditText
                text: L10n.t("Neuer Name", "New name")
                elide: Text.ElideRight
                font.pixelSize: 13
                color: Theme.textMuted
            }
            onAccepted: if (text.trim().length > 0) renameListDlg.confirmed()
        }

        onConfirmed: {
            const name = renameNameField.text.trim()
            if (root.lib.renamePlaylist(playlistId, name)) {
                root.feedback(L10n.t("Playlist umbenannt", "Playlist renamed"), "success")
                accept()
            }
        }
        onClosed: renameNameField.clear()
    }

    StudioModal {
        id: deleteListDlg
        property int playlistId: 0
        property string playlistName: ""
        heading: L10n.t("Playlist löschen?", "Delete playlist?")
        iconName: "trash"
        iconTint: Theme.danger
        confirmText: L10n.deleteLabel
        confirmVariant: "dangerSolid"

        Label {
            Layout.fillWidth: true
            wrapMode: Text.Wrap
            textFormat: Text.PlainText
            font.pixelSize: 13
            lineHeight: 1.35
            color: Theme.textSecondary
            text: L10n.t("Die Playlist „%1“ wird entfernt. Alle Videos bleiben in deiner Bibliothek erhalten.",
                         "Playlist “%1” will be removed. All videos stay in your library.").replace("%1", deleteListDlg.playlistName)
        }

        onConfirmed: {
            if (root.lib.deletePlaylist(playlistId)) {
                root.playlistDeleted(playlistId)
                root.feedback(L10n.t("Playlist gelöscht", "Playlist deleted"), "info")
                accept()
            }
        }
    }

    StudioModal {
        id: deleteVideoDlg
        property int videoId: 0
        property string videoTitle: ""
        preferredWidth: 440
        heading: L10n.t("Video entfernen?", "Remove video?")
        iconName: "trash"
        iconTint: Theme.danger
        confirmText: L10n.t("Entfernen", "Remove")
        confirmVariant: "dangerSolid"

        Label {
            Layout.fillWidth: true
            wrapMode: Text.Wrap
            textFormat: Text.PlainText
            font.pixelSize: 13
            lineHeight: 1.35
            color: Theme.textSecondary
            text: L10n.t("„%1“ aus der Bibliothek entfernen? Die Videodatei auf der Festplatte bleibt unverändert erhalten.",
                         "Remove “%1” from the library? The video file on disk stays unchanged.").replace("%1", deleteVideoDlg.videoTitle)
        }

        onConfirmed: {
            if (root.lib.deleteVideo(videoId)) {
                root.feedback(L10n.t("Aus Bibliothek entfernt", "Removed from library"), "info")
                accept()
            }
        }
    }

    StudioModal {
        id: bulkTagDlg
        objectName: "bulkTagDialog"
        property int videoCount: 0
        heading: L10n.bulkTag
        iconName: "tag"
        confirmText: L10n.add
        confirmEnabled: bulkTagField.text.trim().length > 0 &&
                        bulkTagField.text.indexOf(",") < 0

        Label {
            Layout.fillWidth: true
            wrapMode: Text.Wrap
            textFormat: Text.PlainText
            font.pixelSize: 13
            lineHeight: 1.35
            color: Theme.textSecondary
            text: L10n.t("Tag für %1 Videos hinzufügen:", "Add tag to %1 videos:")
                      .replace("%1", () => String(bulkTagDlg.videoCount))
        }

        TextField {
            id: bulkTagField
            objectName: "bulkTagField"
            Layout.fillWidth: true
            Layout.preferredHeight: 36
            font.pixelSize: 13
            color: Theme.textPrimary
            leftPadding: 11
            rightPadding: 11
            verticalAlignment: TextInput.AlignVCenter
            Accessible.name: L10n.addTagPlaceholder
            background: Rectangle {
                radius: Theme.radiusSm
                color: Theme.bgInput
                border.width: 1
                border.color: bulkTagField.activeFocus
                              ? Theme.borderAccent
                              : (bulkTagField.text.indexOf(",") >= 0 ? Theme.danger : Theme.borderDefault)
            }
            Label {
                anchors.verticalCenter: parent.verticalCenter
                anchors.left: parent.left; anchors.leftMargin: 11
                anchors.right: parent.right; anchors.rightMargin: 11
                visible: bulkTagField.text.length === 0 && !bulkTagField.preeditText
                text: L10n.addTagPlaceholder
                elide: Text.ElideRight
                font.pixelSize: 13
                color: Theme.textMuted
            }
            onAccepted: if (bulkTagDlg.confirmEnabled) bulkTagDlg.confirmed()
        }

        Label {
            Layout.fillWidth: true
            visible: bulkTagField.text.indexOf(",") >= 0
            text: L10n.tagCommaHint
            wrapMode: Text.Wrap
            font.pixelSize: 11
            color: Theme.danger
        }

        onConfirmed: {
            if (root.lib.bulkAddTag(bulkTagField.text.trim())) {
                root.feedback(L10n.t("Tag hinzugefügt", "Tag added"), "success")
                accept()
            }
        }
        onClosed: bulkTagField.clear()
    }

    StudioModal {
        id: bulkDeleteDlg
        objectName: "bulkDeleteDialog"
        property int videoCount: 0
        preferredWidth: 460
        heading: L10n.t("Videos entfernen?", "Remove videos?")
        iconName: "trash"
        iconTint: Theme.danger
        confirmText: L10n.bulkRemove
        confirmVariant: "dangerSolid"

        Label {
            Layout.fillWidth: true
            wrapMode: Text.Wrap
            textFormat: Text.PlainText
            font.pixelSize: 13
            lineHeight: 1.35
            color: Theme.textSecondary
            text: L10n.t("%1 Videos aus der Bibliothek entfernen? Die Videodateien auf der Festplatte bleiben unverändert erhalten.",
                         "Remove %1 videos from the library? The video files on disk stay unchanged.")
                      .replace("%1", () => String(bulkDeleteDlg.videoCount))
        }

        onConfirmed: {
            if (root.lib.bulkDelete()) {
                root.feedback(L10n.t("Aus Bibliothek entfernt", "Removed from library"), "info")
                accept()
            }
        }
    }
}
