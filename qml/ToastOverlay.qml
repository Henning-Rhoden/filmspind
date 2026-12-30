import QtQuick
import QtQuick.Controls
import Filmspind

Item {
    id: toast

    property string message: ""
    property string kind: "info" // "info" | "success" | "warning" | "error"
    property string actionText: ""
    property var actionCallback: null
    property bool shown: false

    function show(text: string, toastKind: string, actionLabel, callback): void {
        if (!text || text.trim().length === 0) {
            return
        }
        const label = actionLabel !== undefined && actionLabel !== null ? String(actionLabel) : ""
        message = text
        kind = toastKind || "info"
        actionText = label
        actionCallback = (actionText.length > 0 && typeof callback === "function") ? callback : null
        shown = true
        hideTimer.interval = actionText.length > 0 ? 9000 : 2600
        hideTimer.restart()
    }

    function dismiss(): void {
        hideTimer.stop()
        shown = false
        actionText = ""
        actionCallback = null
    }

    function triggerAction(): void {
        const callback = actionCallback
        hideTimer.stop()
        shown = false
        actionText = ""
        actionCallback = null
        if (typeof callback === "function") {
            callback()
        }
    }

    readonly property color iconColor: {
        if (kind === "success") return Theme.success
        if (kind === "warning") return Theme.warning
        if (kind === "error") return Theme.danger
        return Theme.accentText
    }
    readonly property string iconName: {
        if (kind === "success") return "checkCircle"
        if (kind === "warning" || kind === "error") return "alertCircle"
        return "info"
    }

    implicitWidth: Math.min(460, box.implicitWidth)
    implicitHeight: 38
    visible: opacity > 0.01
    opacity: shown ? 1.0 : 0.0
    transform: Translate {
        y: toast.shown ? 0 : 12
        Behavior on y { NumberAnimation { duration: 180; easing.type: Easing.OutCubic } }
    }
    Behavior on opacity { NumberAnimation { duration: 160 } }

    Timer {
        id: hideTimer
        interval: 2600
        onTriggered: {
            toast.shown = false
            toast.actionText = ""
            toast.actionCallback = null
        }
    }

    Rectangle {
        id: box
        anchors.centerIn: parent
        height: 36
        implicitWidth: Math.min(460, row.implicitWidth + 28)
        width: implicitWidth
        radius: Theme.radiusPill
        color: Theme.bgPopup
        border.width: box.activeFocus ? 2 : 1
        border.color: box.activeFocus ? Theme.accentText : Theme.borderStrong
        activeFocusOnTab: toast.shown
        Accessible.role: Accessible.Button
        Accessible.name: toast.message
        Accessible.onPressAction: toast.dismiss()
        Keys.onReturnPressed: event => { toast.dismiss(); event.accepted = true }
        Keys.onEnterPressed: event => { toast.dismiss(); event.accepted = true }
        Keys.onSpacePressed: event => {
            if (!event.isAutoRepeat) toast.dismiss()
            event.accepted = true
        }
        Keys.onEscapePressed: event => { toast.dismiss(); event.accepted = true }

        Row {
            id: row
            anchors.centerIn: parent
            spacing: 8

            Icon {
                anchors.verticalCenter: parent.verticalCenter
                name: toast.iconName
                size: 15
                color: toast.iconColor
            }
            Label {
                anchors.verticalCenter: parent.verticalCenter
                width: Math.min(implicitWidth, toast.actionText.length > 0 ? 340 : 400)
                text: toast.message
                textFormat: Text.PlainText
                elide: Text.ElideRight
                font.pixelSize: 12
                font.weight: Font.Medium
                color: Theme.textPrimary
            }
            AppButton {
                id: actionBtn
                objectName: "toastAction"
                visible: toast.actionText.length > 0
                anchors.verticalCenter: parent.verticalCenter
                z: 10
                size: "sm"
                variant: "ghost"
                text: toast.actionText
                onClicked: toast.triggerAction()
            }
        }

        MouseArea {
            anchors.fill: parent
            cursorShape: Qt.PointingHandCursor
            onClicked: {
                box.forceActiveFocus()
                toast.dismiss()
            }
        }
    }
}
