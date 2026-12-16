pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Dialogs
import QtQuick.Layouts
import Filmspind

Dialog {
    id: dlg

    required property Library lib
    property real maxWidth: 540
    property real maxHeight: 560

    signal feedback(string message, string kind)

    readonly property var filteredTags: {
        const needle = Format.normalizeKey(filterField.text)
        const all = lib ? lib.tags : []
        if (!needle) {
            return all
        }
        return all.filter(t => Format.normalizeKey(String(t.name || "")).indexOf(needle) >= 0)
    }

    objectName: "tagManager"
    modal: true
    anchors.centerIn: parent
    width: Math.min(540, Math.max(400, maxWidth))
    height: Math.min(560, Math.max(360, maxHeight))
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

    onClosed: filterField.clear()

    contentItem: ColumnLayout {
        spacing: 0

        RowLayout {
            Layout.fillWidth: true
            Layout.leftMargin: 20
            Layout.rightMargin: 12
            Layout.topMargin: 14
            Layout.bottomMargin: 12
            spacing: 9

            Icon { name: "tag"; size: 17; color: Theme.accentText }
            Label {
                text: L10n.manageTags
                font.pixelSize: 16
                font.weight: Font.Bold
                color: Theme.textPrimary
            }
            Rectangle {
                visible: dlg.lib.tags.length > 0
                color: Theme.bgSurfaceElevated
                radius: Theme.radiusPill
                Layout.preferredHeight: 20
                Layout.preferredWidth: Math.max(22, totalTagLbl.implicitWidth + 12)
                Label {
                    id: totalTagLbl
                    anchors.centerIn: parent
                    text: String(dlg.lib.tags.length)
                    font.pixelSize: 11
                    font.weight: Font.DemiBold
                    color: Theme.textSecondary
                }
            }
            Item { Layout.fillWidth: true }
            AppButton {
                iconName: "close"
                variant: "ghost"
                size: "sm"
                tooltip: L10n.close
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
            Layout.margins: 16
            spacing: 10

            TextField {
                id: filterField
                Layout.fillWidth: true
                Layout.preferredHeight: 36
                Accessible.name: L10n.t("Tags filtern …", "Filter tags …")
                font.pixelSize: 13
                color: Theme.textPrimary
                leftPadding: 12
                rightPadding: 12
                verticalAlignment: TextInput.AlignVCenter
                background: Rectangle {
                    radius: Theme.radiusSm
                    color: Theme.bgInput
                    border.width: 1
                    border.color: filterField.activeFocus ? Theme.borderAccent : Theme.borderDefault
                }
                Label {
                    anchors.verticalCenter: parent.verticalCenter
                    anchors.left: parent.left; anchors.leftMargin: 12
                    anchors.right: parent.right; anchors.rightMargin: 12
                    visible: filterField.text.length === 0 && !filterField.preeditText
                    text: L10n.t("Tags filtern …", "Filter tags …")
                    elide: Text.ElideRight
                    font.pixelSize: 13
                    color: Theme.textMuted
                }
            }

            Item {
                Layout.fillWidth: true
                Layout.fillHeight: true

                ListView {
                    id: listView
                    anchors.fill: parent
                    clip: true
                    spacing: 6
                    model: dlg.filteredTags
                    ScrollBar.vertical: AppScrollBar { id: tagListScroll }

                    delegate: Rectangle {
                        id: tagRow
                        required property var modelData
                        readonly property string tagName: String(modelData.name || "")
                        readonly property int tagCount: Number(modelData.n || 0)
                        readonly property string tagColor: dlg.lib.colorRevision >= 0
                            ? dlg.lib.color(tagName) : "#58a6ff"

                        width: Math.max(0, listView.width - (tagListScroll.visible ? 12 : 0))
                        height: 44
                        radius: Theme.radiusSm
                        color: Theme.bgSurface
                        border.width: 1
                        border.color: Theme.borderSubtle

                        RowLayout {
                            anchors.fill: parent
                            anchors.leftMargin: 12
                            anchors.rightMargin: 8
                            spacing: 10

                            Rectangle {
                                id: dotBtn
                                Layout.preferredWidth: 16
                                Layout.preferredHeight: 16
                                radius: 8
                                color: tagRow.tagColor
                                border.width: dotBtn.activeFocus ? 2 : 1
                                border.color: dotBtn.activeFocus ? Theme.accentText : "#33ffffff"
                                activeFocusOnTab: true
                                Accessible.role: Accessible.Button
                                Accessible.name: L10n.t("Farbe ändern", "Change color") + ": " + tagRow.tagName
                                Accessible.onPressAction: {
                                    colorDlg.targetTag = tagRow.tagName
                                    colorDlg.selectedColor = tagRow.tagColor
                                    colorDlg.open()
                                }
                                Keys.onReturnPressed: event => {
                                    colorDlg.targetTag = tagRow.tagName
                                    colorDlg.selectedColor = tagRow.tagColor
                                    colorDlg.open()
                                    event.accepted = true
                                }
                                Keys.onEnterPressed: event => {
                                    colorDlg.targetTag = tagRow.tagName
                                    colorDlg.selectedColor = tagRow.tagColor
                                    colorDlg.open()
                                    event.accepted = true
                                }
                                Keys.onSpacePressed: event => {
                                    if (!event.isAutoRepeat) {
                                        colorDlg.targetTag = tagRow.tagName
                                        colorDlg.selectedColor = tagRow.tagColor
                                        colorDlg.open()
                                    }
                                    event.accepted = true
                                }
                                MouseArea {
                                    id: dotMouse
                                    anchors.fill: parent
                                    hoverEnabled: true
                                    cursorShape: Qt.PointingHandCursor
                                    onClicked: {
                                        dotBtn.forceActiveFocus()
                                        colorDlg.targetTag = tagRow.tagName
                                        colorDlg.selectedColor = tagRow.tagColor
                                        colorDlg.open()
                                    }
                                }
                                ToolTip.visible: dotMouse.containsMouse
                                ToolTip.delay: 250
                                ToolTip.text: L10n.t("Farbe ändern", "Change color")
                            }

                            Label {
                                Layout.fillWidth: true
                                text: tagRow.tagName
                                textFormat: Text.PlainText
                                elide: Text.ElideRight
                                font.pixelSize: 13
                                font.weight: Font.Medium
                                color: Theme.textPrimary
                            }

                            Rectangle {
                                color: Theme.bgSurfaceElevated
                                radius: Theme.radiusPill
                                Layout.preferredHeight: 20
                                Layout.preferredWidth: Math.max(24, cntLbl.implicitWidth + 12)
                                Label {
                                    id: cntLbl
                                    anchors.centerIn: parent
                                    text: String(tagRow.tagCount)
                                    font.pixelSize: 11
                                    color: Theme.textSecondary
                                }
                            }

                            AppButton {
                                text: L10n.t("Farbe", "Color")
                                variant: "secondary"
                                size: "sm"
                                onClicked: {
                                    colorDlg.targetTag = tagRow.tagName
                                    colorDlg.selectedColor = tagRow.tagColor
                                    colorDlg.open()
                                }
                            }
                            AppButton {
                                text: L10n.rename
                                variant: "secondary"
                                size: "sm"
                                onClicked: {
                                    renameDlg.oldTag = tagRow.tagName
                                    renameField.text = tagRow.tagName
                                    renameDlg.open()
                                    Qt.callLater(() => {
                                        renameField.forceActiveFocus()
                                        renameField.selectAll()
                                    })
                                }
                            }
                            AppButton {
                                iconName: "trash"
                                variant: "danger"
                                size: "sm"
                                tooltip: L10n.t("Tag löschen", "Delete tag")
                                onClicked: {
                                    deleteDlg.targetTag = tagRow.tagName
                                    deleteDlg.open()
                                }
                            }
                        }
                    }
                }

                Label {
                    anchors.centerIn: parent
                    visible: dlg.filteredTags.length === 0
                    color: Theme.textMuted
                    font.pixelSize: 13
                    text: dlg.lib.tags.length === 0 ? L10n.noTagsYet : L10n.t("Keine passenden Tags.", "No matching tags.")
                }
            }
        }
    }

    Dialog {
        id: renameDlg
        property string oldTag: ""
        readonly property bool hasComma: renameField.text.indexOf(",") >= 0
        readonly property bool valid: renameField.text.trim().length > 0 && !hasComma
        function submit(): void {
            if (!valid) {
                return
            }
            if (dlg.lib.renameTag(oldTag, renameField.text)) {
                dlg.feedback(L10n.t("Tag umbenannt", "Tag renamed"), "success")
                accept()
            }
        }
        parent: Overlay.overlay
        modal: true
        anchors.centerIn: parent
        width: Math.min(400, Overlay.overlay ? Math.max(300, Overlay.overlay.width - 36) : dlg.width - 32)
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
                Layout.margins: 16
                spacing: 8
                Icon { name: "edit"; size: 15; color: Theme.accentText }
                Label { Layout.fillWidth: true; text: L10n.t("Tag umbenennen", "Rename tag"); font.pixelSize: 15; font.weight: Font.Bold; color: Theme.textPrimary }
                AppButton { iconName: "close"; variant: "ghost"; size: "sm"; tooltip: L10n.close; onClicked: renameDlg.reject() }
            }
            Rectangle { Layout.fillWidth: true; Layout.leftMargin: 1; Layout.rightMargin: 1; Layout.preferredHeight: 1; color: Theme.borderSubtle }
            ColumnLayout {
                Layout.fillWidth: true
                Layout.margins: 16
                spacing: 8
                TextField {
                    id: renameField
                    Layout.fillWidth: true
                    Layout.preferredHeight: 36
                    font.pixelSize: 13
                    color: Theme.textPrimary
                    leftPadding: 10
                    rightPadding: 10
                    verticalAlignment: TextInput.AlignVCenter
                    background: Rectangle {
                        radius: Theme.radiusSm
                        color: Theme.bgInput
                        border.width: 1
                        border.color: renameDlg.hasComma ? Theme.danger
                                    : (renameField.activeFocus ? Theme.borderAccent : Theme.borderDefault)
                    }
                    Label {
                        anchors.verticalCenter: parent.verticalCenter
                        anchors.left: parent.left; anchors.leftMargin: 10
                        anchors.right: parent.right; anchors.rightMargin: 10
                        visible: renameField.text.length === 0 && !renameField.preeditText
                        text: L10n.t("Neuer Tag-Name (ohne Komma)", "New tag name (no comma)")
                        elide: Text.ElideRight
                        font.pixelSize: 13
                        color: Theme.textMuted
                    }
                    onAccepted: renameDlg.submit()
                }
                Label {
                    visible: renameDlg.hasComma
                    Layout.fillWidth: true
                    wrapMode: Text.Wrap
                    font.pixelSize: 11
                    color: Theme.danger
                    text: L10n.t("Tags dürfen kein Komma enthalten.", "Tags must not contain commas.")
                }
                Label {
                    Layout.fillWidth: true
                    wrapMode: Text.Wrap
                    font.pixelSize: 11
                    color: Theme.textSecondary
                    text: L10n.t("Existiert der Zielname bereits, werden beide Tags zusammengeführt.", "If the target name already exists, both tags are merged.")
                }
            }
            RowLayout {
                Layout.fillWidth: true
                Layout.leftMargin: 16; Layout.rightMargin: 16; Layout.bottomMargin: 14
                spacing: 8
                Item { Layout.fillWidth: true }
                AppButton { text: L10n.cancel; variant: "secondary"; size: "sm"; onClicked: renameDlg.reject() }
                AppButton { text: L10n.save; variant: "primary"; size: "sm"; enabled: renameDlg.valid; onClicked: renameDlg.submit() }
            }
        }

        onClosed: renameField.clear()
    }

    Dialog {
        id: deleteDlg
        property string targetTag: ""
        function submit(): void {
            if (dlg.lib.deleteTag(targetTag)) {
                dlg.feedback(L10n.tagDeleted, "info")
                accept()
            }
        }
        parent: Overlay.overlay
        modal: true
        anchors.centerIn: parent
        width: Math.min(400, Overlay.overlay ? Math.max(300, Overlay.overlay.width - 36) : dlg.width - 32)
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
                Layout.margins: 16
                spacing: 8
                Icon { name: "trash"; size: 15; color: Theme.danger }
                Label { Layout.fillWidth: true; text: L10n.t("Tag löschen?", "Delete tag?"); font.pixelSize: 15; font.weight: Font.Bold; color: Theme.textPrimary }
                AppButton { iconName: "close"; variant: "ghost"; size: "sm"; tooltip: L10n.close; onClicked: deleteDlg.reject() }
            }
            Rectangle { Layout.fillWidth: true; Layout.leftMargin: 1; Layout.rightMargin: 1; Layout.preferredHeight: 1; color: Theme.borderSubtle }
            Label {
                Layout.fillWidth: true
                Layout.margins: 16
                wrapMode: Text.Wrap
                textFormat: Text.PlainText
                font.pixelSize: 13
                color: Theme.textSecondary
                text: L10n.t("Der Tag „%1“ wird von allen Videos entfernt.", "Tag “%1” will be removed from all videos.").replace("%1", deleteDlg.targetTag)
            }
            RowLayout {
                Layout.fillWidth: true
                Layout.leftMargin: 16; Layout.rightMargin: 16; Layout.bottomMargin: 14
                spacing: 8
                Item { Layout.fillWidth: true }
                AppButton { text: L10n.cancel; variant: "secondary"; size: "sm"; onClicked: deleteDlg.reject() }
                AppButton { text: L10n.deleteLabel; variant: "dangerSolid"; size: "sm"; onClicked: deleteDlg.submit() }
            }
        }
    }

    ColorDialog {
        id: colorDlg
        property string targetTag: ""
        title: L10n.t("Tag-Farbe wählen", "Choose tag color")
        onAccepted: dlg.lib.setColor(targetTag, Format.toOpaqueHex(selectedColor))
    }
}
