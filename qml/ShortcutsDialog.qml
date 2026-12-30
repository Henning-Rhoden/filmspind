pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Filmspind

Dialog {
    id: dlg

    property real maxWidth: 640
    property real maxHeight: 490

    readonly property var generalShortcuts: [
        { keys: ["Ctrl", "F"], desc: L10n.t("Suchfeld fokussieren", "Focus search field") },
        { keys: ["Ctrl", "I"], desc: L10n.t("Video-Ordner importieren", "Import video folder") },
        { keys: ["Ctrl", "D"], desc: L10n.t("YouTube-Downloads öffnen", "Open YouTube downloads") },
        { keys: ["Ctrl", "B"], desc: L10n.t("Seitenleiste ein-/ausklappen", "Toggle sidebar") },
        { keys: ["Ctrl", "G"], desc: L10n.t("Kartenansicht wählen", "Switch to card view") },
        { keys: ["Ctrl", "L"], desc: L10n.t("Listenansicht wählen", "Switch to list view") },
        { keys: ["Ctrl", "Shift", "A"], desc: L10n.t("Auswahlmodus ein-/ausschalten", "Toggle selection mode") },
        { keys: ["Ctrl", "A"], desc: L10n.t("Alle Treffer auswählen", "Select all matches") },
        { keys: ["Ctrl", "Z"], desc: L10n.t("Löschen rückgängig machen", "Undo removal") },
        { keys: ["Ctrl", ","], desc: L10n.t("Einstellungen öffnen", "Open settings") },
        { keys: ["F1"], desc: L10n.t("Tastenkürzel anzeigen", "Show keyboard shortcuts") },
        { keys: ["Ctrl", "Q"], desc: L10n.t("Anwendung beenden", "Quit application") }
    ]

    readonly property var navShortcuts: [
        { keys: ["Ctrl", "1"], desc: L10n.t("Alle Videos anzeigen", "Show all videos") },
        { keys: ["Ctrl", "2"], desc: L10n.t("Ungesehene Videos", "Unwatched videos") },
        { keys: ["Ctrl", "3"], desc: L10n.t("Top bewertete Videos", "Top rated videos") },
        { keys: ["↑", "↓", "←", "→"], desc: L10n.t("In Raster / Liste navigieren", "Navigate grid / list") },
        { keys: ["Tab"], desc: L10n.t("Fokus zum nächsten Bedienelement bewegen", "Move focus to the next control") },
        { keys: ["Enter", "Space"], desc: L10n.t("Video-Details öffnen (im Auswahlmodus markieren)",
                                                      "Open video details (toggle selection in selection mode)") },
        { keys: ["←", "→"], desc: L10n.t("Im Detaildialog blättern", "Browse in detail dialog") },
        { keys: ["Esc"], desc: L10n.t("Suche leeren / Filter schließen / Auswahl beenden",
                                         "Clear search / close filters / exit selection") }
    ]

    objectName: "shortcuts"
    modal: true
    anchors.centerIn: parent
    width: Math.min(640, Math.max(420, maxWidth))
    height: Math.min(490, Math.max(340, maxHeight))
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

    component ShortcutGroup: Rectangle {
        id: grp
        property string heading: ""
        property var items: []

        Layout.fillWidth: true
        Layout.alignment: Qt.AlignTop
        Layout.preferredHeight: col.implicitHeight + 24
        radius: Theme.radiusMd
        color: Theme.bgSurface
        border.width: 1
        border.color: Theme.borderSubtle

        ColumnLayout {
            id: col
            anchors.fill: parent
            anchors.margins: 12
            spacing: 8

            Label {
                text: grp.heading
                font.pixelSize: 10
                font.weight: Font.Bold
                font.letterSpacing: 0.8
                color: Theme.textMuted
            }

            Repeater {
                model: grp.items
                delegate: RowLayout {
                    id: sRow
                    required property var modelData
                    Layout.fillWidth: true
                    spacing: 8

                    Label {
                        Layout.fillWidth: true
                        text: String(sRow.modelData.desc || "")
                        textFormat: Text.PlainText
                        elide: Text.ElideRight
                        font.pixelSize: 12
                        color: Theme.textPrimary
                    }

                    Row {
                        spacing: 3
                        Repeater {
                            model: sRow.modelData.keys
                            delegate: Rectangle {
                                id: kbd
                                required property string modelData
                                height: 22
                                width: Math.max(22, kLbl.implicitWidth + 10)
                                radius: 5
                                color: Theme.bgCanvas
                                border.width: 1
                                border.color: Theme.borderDefault
                                Label {
                                    id: kLbl
                                    anchors.centerIn: parent
                                    text: kbd.modelData
                                    font.pixelSize: 10
                                    font.weight: Font.DemiBold
                                    color: Theme.textSecondary
                                }
                            }
                        }
                    }
                }
            }
        }
    }

    contentItem: ColumnLayout {
        spacing: 0

        RowLayout {
            Layout.fillWidth: true
            Layout.leftMargin: 20
            Layout.rightMargin: 12
            Layout.topMargin: 14
            Layout.bottomMargin: 12
            spacing: 9

            Icon { name: "keyboard"; size: 17; color: Theme.accentText }
            Label {
                Layout.fillWidth: true
                text: L10n.shortcuts
                font.pixelSize: 16
                font.weight: Font.Bold
                color: Theme.textPrimary
            }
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

        ScrollView {
            id: shortcutsScroll
            Layout.fillWidth: true
            Layout.fillHeight: true
            contentWidth: availableWidth
            clip: true
            ScrollBar.vertical: AppScrollBar {}

            Item {
                width: shortcutsScroll.availableWidth
                implicitHeight: shortcutsGrid.implicitHeight + 32

                GridLayout {
                    id: shortcutsGrid
                    anchors.left: parent.left
                    anchors.right: parent.right
                    anchors.top: parent.top
                    anchors.leftMargin: 18
                    anchors.rightMargin: 18
                    anchors.topMargin: 16
                    columns: dlg.width >= 540 ? 2 : 1
                    columnSpacing: 12
                    rowSpacing: 12

                    ShortcutGroup {
                        heading: L10n.t("ALLGEMEIN", "GENERAL")
                        items: dlg.generalShortcuts
                    }
                    ShortcutGroup {
                        heading: L10n.t("NAVIGATION", "NAVIGATION")
                        items: dlg.navShortcuts
                    }
                }
            }
        }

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
                Label {
                    Layout.fillWidth: true
                    wrapMode: Text.Wrap
                    text: L10n.shortcutsTip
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
}
