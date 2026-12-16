import QtQuick
import QtQuick.Controls
import Filmspind

ScrollBar {
    id: sb

    policy: ScrollBar.AsNeeded
    padding: 2

    contentItem: Rectangle {
        implicitWidth: sb.orientation === Qt.Vertical ? 6 : 24
        implicitHeight: sb.orientation === Qt.Vertical ? 24 : 6
        radius: 3
        color: sb.pressed ? Theme.textSecondary
             : (sb.hovered ? Theme.borderStrong : Theme.borderDefault)
        opacity: (sb.policy === ScrollBar.AlwaysOn || sb.active || sb.hovered || sb.pressed) ? 0.85 : 0.0
        Behavior on opacity { NumberAnimation { duration: 160 } }
    }

    background: null
}
