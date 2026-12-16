pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import Filmspind

ComboBox {
    id: control

    property string leadingIcon: ""
    property bool accentWhenSelected: true
    property color surfaceColor: Theme.bgInput
    property int cornerRadius: Theme.radiusSm

    readonly property bool isHighlighted: accentWhenSelected && currentIndex > 0

    implicitHeight: 34
    font.pixelSize: 12
    leftPadding: leadingIcon.length > 0 ? 30 : 10
    rightPadding: 26

    // Optionales linkes Icon
    Icon {
        visible: control.leadingIcon.length > 0
        anchors.left: parent.left
        anchors.leftMargin: 9
        anchors.verticalCenter: parent.verticalCenter
        name: control.leadingIcon
        size: 13
        color: control.isHighlighted ? Theme.accentText : Theme.textMuted
    }

    indicator: Icon {
        x: control.width - width - 8
        y: (control.height - height) / 2
        name: "chevronDown"
        size: 13
        color: control.popup.visible ? Theme.accentText
             : (control.hovered ? Theme.textPrimary : Theme.textMuted)
    }

    contentItem: Text {
        leftPadding: 0
        rightPadding: 0
        text: control.displayText
        textFormat: Text.PlainText
        font: control.font
        color: control.isHighlighted ? Theme.textPrimary : Theme.textSecondary
        verticalAlignment: Text.AlignVCenter
        elide: Text.ElideRight
    }

    background: Rectangle {
        radius: control.cornerRadius
        color: (control.hovered && control.enabled) ? Theme.bgSurfaceHover : control.surfaceColor
        border.width: 1
        border.color: (control.popup.visible || control.activeFocus || control.isHighlighted)
                      ? Theme.borderAccent
                      : ((control.hovered && control.enabled) ? Theme.borderStrong : Theme.borderDefault)
        Behavior on border.color { ColorAnimation { duration: 100 } }
    }

    delegate: ItemDelegate {
        id: itemDel
        required property string modelData
        required property int index

        width: Math.max(0, control.popup.availableWidth - 6)
        x: 3
        height: 30
        highlighted: control.highlightedIndex === index
        hoverEnabled: true

        contentItem: Row {
            spacing: 8
            Icon {
                anchors.verticalCenter: parent.verticalCenter
                visible: control.currentIndex === itemDel.index
                name: "check"
                size: 12
                color: Theme.accentText
            }
            Item {
                visible: control.currentIndex !== itemDel.index
                width: 12
                height: 12
            }
            Text {
                anchors.verticalCenter: parent.verticalCenter
                width: Math.max(40, itemDel.availableWidth - 20)
                text: itemDel.modelData
                textFormat: Text.PlainText
                font.pixelSize: 12
                font.weight: control.currentIndex === itemDel.index ? Font.DemiBold : Font.Normal
                color: control.currentIndex === itemDel.index ? Theme.accentText : Theme.textPrimary
                elide: Text.ElideRight
                verticalAlignment: Text.AlignVCenter
            }
        }

        background: Rectangle {
            radius: 5
            color: (itemDel.highlighted || itemDel.hovered) ? Theme.bgSurfaceHover
                 : (control.currentIndex === itemDel.index ? Theme.bgSurfaceActive : "transparent")
        }
    }

    popup: Popup {
        y: control.height + 4
        margins: 6
        width: Math.max(control.width, 148)
        implicitHeight: Math.min(280, contentItem.implicitHeight + 10)
        padding: 1
        topPadding: 5
        bottomPadding: 5

        contentItem: ListView {
            clip: true
            implicitHeight: contentHeight
            model: control.popup.visible ? control.delegateModel : null
            currentIndex: control.highlightedIndex
            spacing: 1
            ScrollBar.vertical: AppScrollBar {}
        }

        background: Rectangle {
            radius: Theme.radiusMd
            color: Theme.bgPopup
            border.width: 1
            border.color: Theme.borderStrong
        }
    }
}
