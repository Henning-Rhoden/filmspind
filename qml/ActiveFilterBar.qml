pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import Filmspind

Rectangle {
    id: strip

    property var chips: [] // [{ key, label, value, accent }]

    signal removeChip(string key)
    signal clearAll()

    readonly property bool hasChips: Boolean(chips && chips.length > 0)

    color: Theme.bgCanvas
    clip: true
    visible: height > 0
    implicitHeight: hasChips ? (flow.implicitHeight + 14) : 0

    Behavior on implicitHeight { NumberAnimation { duration: 140; easing.type: Easing.OutCubic } }

    Rectangle {
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        height: 1
        color: Theme.borderSubtle
    }

    Flow {
        id: flow
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.top: parent.top
        anchors.leftMargin: 20
        anchors.rightMargin: 20
        anchors.topMargin: 7
        spacing: 6

        Repeater {
            model: strip.chips
            delegate: Rectangle {
                id: pill
                required property var modelData
                readonly property string key: String(modelData.key || "")
                readonly property string label: String(modelData.label || "")
                readonly property string val: String(modelData.value || "")
                readonly property string tint: String(modelData.accent || Theme.accentText.toString())

                readonly property string fullText: pill.label.length > 0
                    ? (pill.label + ": " + pill.val) : pill.val

                height: 24
                width: Math.min(Math.max(48, flow.width), pillRow.implicitWidth + 14)
                radius: Theme.radiusPill
                color: Format.withAlpha(tint, (pillMouse.containsMouse || pill.activeFocus) ? 0.22 : 0.13)
                border.width: pill.activeFocus ? 2 : 1
                border.color: pill.activeFocus ? Theme.accentText
                                                    : Format.withAlpha(tint, pillMouse.containsMouse ? 0.65 : 0.35)
                activeFocusOnTab: true
                Accessible.role: Accessible.Button
                Accessible.name: L10n.t("Filter entfernen: ", "Remove filter: ") + pill.fullText
                Accessible.onPressAction: strip.removeChip(pill.key)
                Keys.onReturnPressed: event => { strip.removeChip(pill.key); event.accepted = true }
                Keys.onEnterPressed: event => { strip.removeChip(pill.key); event.accepted = true }
                Keys.onSpacePressed: event => {
                    if (!event.isAutoRepeat) strip.removeChip(pill.key)
                    event.accepted = true
                }

                Row {
                    id: pillRow
                    anchors.centerIn: parent
                    spacing: 5

                    Label {
                        id: keyLbl
                        visible: pill.label.length > 0
                        anchors.verticalCenter: parent.verticalCenter
                        text: pill.label + ":"
                        textFormat: Text.PlainText
                        font.pixelSize: 11
                        color: Theme.textSecondary
                    }
                    Label {
                        id: valLbl
                        anchors.verticalCenter: parent.verticalCenter
                        width: Math.min(implicitWidth,
                            Math.max(32, Math.min(260, flow.width) -
                                (pill.label.length > 0 ? keyLbl.implicitWidth + 5 : 0) - 34))
                        text: pill.val
                        textFormat: Text.PlainText
                        elide: Text.ElideRight
                        font.pixelSize: 11
                        font.weight: Font.Medium
                        color: Theme.textPrimary
                    }
                    Icon {
                        anchors.verticalCenter: parent.verticalCenter
                        name: "close"
                        size: 11
                        color: pillMouse.containsMouse ? Theme.textPrimary : Theme.textSecondary
                    }
                }

                MouseArea {
                    id: pillMouse
                    anchors.fill: parent
                    hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor
                    onClicked: {
                        pill.forceActiveFocus()
                        strip.removeChip(pill.key)
                    }
                }

                ToolTip {
                    id: pillTip
                    visible: valLbl.truncated && pillMouse.containsMouse
                    delay: 300
                    text: pill.fullText
                    padding: 6
                    leftPadding: 9
                    rightPadding: 9
                    contentItem: Text {
                        text: pillTip.text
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
        }

        Rectangle {
            id: clearBtn
            visible: strip.hasChips && strip.chips.length >= 2
            height: 24
            width: clearLbl.implicitWidth + 14
            radius: Theme.radiusPill
            color: (clearMouse.containsMouse || clearBtn.activeFocus) ? Theme.bgSurfaceHover : "transparent"
            border.width: clearBtn.activeFocus ? 2 : 0
            border.color: Theme.accentText
            activeFocusOnTab: true
            Accessible.role: Accessible.Button
            Accessible.name: L10n.clearAllFilters
            Accessible.onPressAction: strip.clearAll()
            Keys.onReturnPressed: event => { strip.clearAll(); event.accepted = true }
            Keys.onEnterPressed: event => { strip.clearAll(); event.accepted = true }
            Keys.onSpacePressed: event => {
                if (!event.isAutoRepeat) strip.clearAll()
                event.accepted = true
            }

            Label {
                id: clearLbl
                anchors.centerIn: parent
                text: L10n.clearAllFilters
                font.pixelSize: 11
                font.weight: Font.Medium
                color: (clearMouse.containsMouse || clearBtn.activeFocus) ? Theme.textPrimary : Theme.textMuted
            }
            MouseArea {
                id: clearMouse
                anchors.fill: parent
                hoverEnabled: true
                cursorShape: Qt.PointingHandCursor
                onClicked: {
                    clearBtn.forceActiveFocus()
                    strip.clearAll()
                }
            }
        }
    }
}
