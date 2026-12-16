pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import Filmspind

Rectangle {
    id: btn

    property string text: ""
    property string iconName: ""
    property string variant: "secondary" // "primary" | "secondary" | "ghost" | "danger" | "dangerSolid" | "accentSubtle"
    property string size: "md"           // "sm" | "md" | "lg"
    property string tooltip: ""
    property int iconSize: size === "sm" ? 13 : (size === "lg" ? 16 : 14)
    property bool active: false
    property bool hovered: mouse.containsMouse
    property bool pressed: mouse.pressed

    signal clicked()

    readonly property bool iconOnly: text.length === 0 && iconName.length > 0
    readonly property int targetHeight: size === "sm" ? 30 : (size === "lg" ? 38 : 34)
    readonly property int hPad: size === "sm" ? 11 : (size === "lg" ? 16 : 13)
    readonly property int fontSize: size === "sm" ? 12 : (size === "lg" ? 13 : 12)

    readonly property color bgNormal: {
        if (variant === "primary") return Theme.accent
        if (variant === "dangerSolid") return Theme.danger
        if (variant === "accentSubtle" || active) return Theme.accentSubtle
        if (variant === "ghost" || variant === "danger") return "transparent"
        return Theme.bgSurfaceElevated
    }
    readonly property color bgHover: {
        if (variant === "primary") return Theme.accentHover
        if (variant === "dangerSolid") return Theme.dangerHover
        if (variant === "danger") return Theme.dangerSubtle
        if (variant === "accentSubtle" || active) return Theme.bgSurfaceActive
        if (variant === "ghost") return Theme.bgSurfaceHover
        return Theme.bgSurfaceElevatedHover
    }
    readonly property color bgPressed: {
        if (variant === "primary") return Theme.accentPressed
        return bgHover
    }
    readonly property color fgColor: {
        if (variant === "primary" || variant === "dangerSolid") return "#ffffff"
        if (variant === "danger") return Theme.danger
        if (variant === "accentSubtle" || active) return Theme.accentText
        if (variant === "ghost") return hovered ? Theme.textPrimary : Theme.textSecondary
        return Theme.textPrimary
    }
    readonly property color bdColor: {
        if (variant === "primary" || variant === "dangerSolid") return "transparent"
        if (variant === "danger") return (hovered && enabled) ? Theme.danger : Theme.borderSubtle
        if (variant === "accentSubtle" || active) return Theme.borderAccent
        if (variant === "ghost") return "transparent"
        return (hovered && enabled) ? Theme.borderStrong : Theme.borderDefault
    }

    readonly property bool hasBorder: variant !== "primary" && variant !== "dangerSolid" && variant !== "ghost"

    Accessible.role: Accessible.Button
    Accessible.name: text.length > 0 ? text : (tooltip.length > 0 ? tooltip : iconName)
    Accessible.description: tooltip
    activeFocusOnTab: enabled

    Keys.onReturnPressed: event => {
        if (btn.enabled) btn.clicked()
        event.accepted = true
    }
    Keys.onEnterPressed: event => {
        if (btn.enabled) btn.clicked()
        event.accepted = true
    }
    Keys.onSpacePressed: event => {
        if (btn.enabled && !event.isAutoRepeat) btn.clicked()
        event.accepted = true
    }

    implicitHeight: targetHeight
    implicitWidth: iconOnly ? targetHeight : (contentRow.implicitWidth + hPad * 2)
    radius: size === "lg" ? Theme.radiusMd : Theme.radiusSm
    opacity: enabled ? 1.0 : 0.45
    color: !enabled ? bgNormal : (pressed ? bgPressed : (hovered ? bgHover : bgNormal))
    border.width: activeFocus ? 2 : (hasBorder ? 1 : 0)
    border.color: activeFocus ? Theme.accentText : bdColor

    Behavior on color { ColorAnimation { duration: 100 } }
    Behavior on border.color { ColorAnimation { duration: 100 } }

    Row {
        id: contentRow
        anchors.centerIn: parent
        spacing: (btn.iconName.length > 0 && btn.text.length > 0) ? 6 : 0

        Icon {
            visible: btn.iconName.length > 0
            anchors.verticalCenter: parent.verticalCenter
            name: btn.iconName
            size: btn.iconSize
            color: btn.fgColor
        }

        Label {
            visible: btn.text.length > 0
            anchors.verticalCenter: parent.verticalCenter
            text: btn.text
            textFormat: Text.PlainText
            font.pixelSize: btn.fontSize
            font.weight: (btn.variant === "primary" || btn.variant === "dangerSolid" || btn.active)
                         ? Font.DemiBold : Font.Medium
            color: btn.fgColor
        }
    }

    MouseArea {
        id: mouse
        anchors.fill: parent
        hoverEnabled: true
        cursorShape: btn.enabled ? Qt.PointingHandCursor : Qt.ArrowCursor
        onClicked: {
            btn.forceActiveFocus()
            btn.clicked()
        }
    }

    ToolTip {
        id: btnTip
        visible: btn.tooltip.length > 0 && mouse.containsMouse
        delay: 300
        text: btn.tooltip
        padding: 6
        leftPadding: 9
        rightPadding: 9
        contentItem: Text {
            text: btnTip.text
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
