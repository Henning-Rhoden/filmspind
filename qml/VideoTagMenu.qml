pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Dialogs
import Filmspind

Item {
    id: root

    required property Library lib
    required property int videoId
    readonly property bool open: tagMenu.visible || colorPicker.visible

    function popup(tagName: string): void {
        tagMenu.tag = tagName
        tagMenu.popup()
    }

    Menu {
        id: tagMenu
        property string tag: ""
        padding: 5
        width: 196
        background: Rectangle {
            radius: Theme.radiusMd
            color: Theme.bgPopup
            border.width: 1
            border.color: Theme.borderStrong
        }

        Instantiator {
            model: [
                { label: L10n.colorBlue, hex: "#58a6ff" },
                { label: L10n.colorGreen, hex: "#3fb950" },
                { label: L10n.colorYellow, hex: "#d29922" },
                { label: L10n.colorRed, hex: "#f85149" },
                { label: L10n.colorPurple, hex: "#bc8cff" },
                { label: L10n.colorOrange, hex: "#f0883e" }
            ]
            delegate: MenuItem {
                id: colorItem
                required property var modelData
                implicitHeight: 30
                contentItem: Row {
                    spacing: 9
                    Rectangle {
                        anchors.verticalCenter: parent.verticalCenter
                        width: 10
                        height: 10
                        radius: 5
                        color: String(colorItem.modelData.hex)
                    }
                    Text {
                        anchors.verticalCenter: parent.verticalCenter
                        text: String(colorItem.modelData.label)
                        textFormat: Text.PlainText
                        font.pixelSize: 12
                        color: Theme.textPrimary
                    }
                }
                background: Rectangle {
                    radius: 5
                    color: colorItem.highlighted ? Theme.bgSurfaceHover : "transparent"
                }
                onTriggered: root.lib.setColor(tagMenu.tag, String(colorItem.modelData.hex))
            }
            onObjectAdded: (index, object) => tagMenu.insertItem(index, object)
            onObjectRemoved: (index, object) => tagMenu.removeItem(object)
        }

        MenuItem {
            id: customColorItem
            implicitHeight: 30
            contentItem: Row {
                spacing: 8
                Icon {
                    anchors.verticalCenter: parent.verticalCenter
                    name: "tag"
                    size: 13
                    color: Theme.textSecondary
                }
                Text {
                    anchors.verticalCenter: parent.verticalCenter
                    text: L10n.t("Eigene Farbe …", "Custom color …")
                    textFormat: Text.PlainText
                    font.pixelSize: 12
                    color: Theme.textPrimary
                }
            }
            background: Rectangle {
                radius: 5
                color: customColorItem.highlighted ? Theme.bgSurfaceHover : "transparent"
            }
            onTriggered: {
                colorPicker.targetTag = tagMenu.tag
                colorPicker.selectedColor = root.lib.color(tagMenu.tag)
                colorPicker.open()
            }
        }
        MenuSeparator {
            padding: 4
            contentItem: Rectangle { implicitHeight: 1; color: Theme.borderSubtle }
        }
        MenuItem {
            id: removeTagItem
            implicitHeight: 30
            contentItem: Row {
                spacing: 8
                Icon {
                    anchors.verticalCenter: parent.verticalCenter
                    name: "trash"
                    size: 13
                    color: Theme.danger
                }
                Text {
                    anchors.verticalCenter: parent.verticalCenter
                    text: L10n.t("Tag entfernen", "Remove tag")
                    textFormat: Text.PlainText
                    font.pixelSize: 12
                    color: Theme.danger
                }
            }
            background: Rectangle {
                radius: 5
                color: removeTagItem.highlighted ? Theme.dangerSubtle : "transparent"
            }
            onTriggered: root.lib.removeTag(root.videoId, tagMenu.tag)
        }
    }

    ColorDialog {
        id: colorPicker
        property string targetTag: ""
        title: L10n.t("Tag-Farbe wählen", "Choose tag color")
        onAccepted: root.lib.setColor(targetTag, Format.toOpaqueHex(selectedColor))
    }
}
