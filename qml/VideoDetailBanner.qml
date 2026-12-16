pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Filmspind

Item {
    id: root

    required property Library library
    property string videoPath: ""
    property string thumbSource: ""
    property var paletteColors: []
    property int rowIndex: -1
    property int totalVisible: 0
    property bool canPrev: false
    property bool canNext: false
    property int videoHeight: 0
    property real videoDuration: 0

    signal stepRequested(int delta)
    signal closeRequested()

    Layout.fillWidth: true
    Layout.leftMargin: 16
    Layout.rightMargin: 16
    Layout.topMargin: 16
    Layout.preferredHeight: 186
    clip: true

                    Rectangle {
                        anchors.fill: parent
                        gradient: Gradient {
                            GradientStop { position: 0.0; color: String(root.paletteColors[0]) }
                            GradientStop { position: 1.0; color: String(root.paletteColors[1]) }
                        }
                        Icon {
                            anchors.centerIn: parent
                            visible: bannerImg.status !== Image.Ready
                            name: "film"
                            size: 42
                            color: String(root.paletteColors[2])
                            opacity: 0.55
                        }
                    }

                    Image {
                        id: bannerImg
                        anchors.fill: parent
                        source: root.thumbSource
                        fillMode: Image.PreserveAspectCrop
                        asynchronous: true
                        smooth: true
                    }

                    Rectangle {
                        anchors.fill: parent
                        gradient: Gradient {
                            GradientStop { position: 0.0; color: "#2806090d" }
                            GradientStop { position: 0.65; color: "#1806090d" }
                            GradientStop { position: 1.0; color: "#bb080c12" }
                        }
                    }

                    // Zentraler Play-Button
                    Rectangle {
                        id: bannerPlayBtn
                        anchors.centerIn: parent
                        width: 56
                        height: 56
                        radius: 28
                        color: (bannerPlayMouse.containsMouse || bannerPlayBtn.activeFocus)
                               ? Theme.accentHover : Theme.accent
                        scale: bannerPlayMouse.containsMouse ? 1.07 : 1.0
                        border.width: bannerPlayBtn.activeFocus ? 2 : 0
                        border.color: Theme.accentText
                        activeFocusOnTab: true
                        Accessible.role: Accessible.Button
                        Accessible.name: L10n.play
                        Accessible.onPressAction: root.library.play(root.videoPath)
                        Keys.onReturnPressed: event => {
                            root.library.play(root.videoPath)
                            event.accepted = true
                        }
                        Keys.onEnterPressed: event => {
                            root.library.play(root.videoPath)
                            event.accepted = true
                        }
                        Keys.onSpacePressed: event => {
                            if (!event.isAutoRepeat) root.library.play(root.videoPath)
                            event.accepted = true
                        }
                        Behavior on scale { NumberAnimation { duration: 100 } }
                        Icon {
                            anchors.centerIn: parent
                            anchors.horizontalCenterOffset: 2
                            name: "play"
                            size: 22
                            color: "#ffffff"
                        }
                        MouseArea {
                            id: bannerPlayMouse
                            anchors.fill: parent
                            hoverEnabled: true
                            cursorShape: Qt.PointingHandCursor
                            onClicked: {
                                bannerPlayBtn.forceActiveFocus()
                                root.library.play(root.videoPath)
                            }
                        }
                    }

                    // Vor / Zurück Navigation + Positionsanzeige (oben links)
                    Rectangle {
                        visible: root.totalVisible > 1 && root.rowIndex >= 0
                        anchors.top: parent.top
                        anchors.left: parent.left
                        anchors.margins: 12
                        height: 30
                        width: navRow.implicitWidth + 8
                        radius: Theme.radiusPill
                        color: Theme.bgBadgeDark
                        border.width: 1
                        border.color: Theme.borderDefault

                        Row {
                            id: navRow
                            anchors.centerIn: parent
                            spacing: 2

                            Rectangle {
                                id: prevBtn
                                width: 24; height: 24; radius: 12
                                opacity: root.canPrev ? 1.0 : 0.35
                                color: (root.canPrev && (prevMouse.containsMouse || prevBtn.activeFocus))
                                       ? Theme.bgSurfaceElevated : "transparent"
                                border.width: prevBtn.activeFocus ? 1 : 0
                                border.color: Theme.accentText
                                enabled: root.canPrev
                                activeFocusOnTab: root.canPrev
                                Accessible.role: Accessible.Button
                                Accessible.name: L10n.prevVideo
                                Accessible.onPressAction: root.stepRequested(-1)
                                Keys.onReturnPressed: event => { root.stepRequested(-1); event.accepted = true }
                                Keys.onEnterPressed: event => { root.stepRequested(-1); event.accepted = true }
                                Keys.onSpacePressed: event => {
                                    if (!event.isAutoRepeat) root.stepRequested(-1)
                                    event.accepted = true
                                }
                                Icon { anchors.centerIn: parent; name: "chevronLeft"; size: 14; color: Theme.textPrimary }
                                MouseArea {
                                    id: prevMouse; anchors.fill: parent; hoverEnabled: true; enabled: root.canPrev
                                    cursorShape: enabled ? Qt.PointingHandCursor : Qt.ArrowCursor
                                    onClicked: {
                                        prevBtn.forceActiveFocus()
                                        root.stepRequested(-1)
                                    }
                                }
                                ToolTip.visible: prevMouse.containsMouse && root.canPrev
                                ToolTip.delay: 250
                                ToolTip.text: L10n.prevVideo
                            }
                            Label {
                                anchors.verticalCenter: parent.verticalCenter
                                leftPadding: 4; rightPadding: 4
                                text: (root.rowIndex + 1) + " / " + root.totalVisible
                                font.pixelSize: 11
                                font.weight: Font.DemiBold
                                color: Theme.textSecondary
                            }
                            Rectangle {
                                id: nextBtn
                                width: 24; height: 24; radius: 12
                                opacity: root.canNext ? 1.0 : 0.35
                                color: (root.canNext && (nextMouse.containsMouse || nextBtn.activeFocus))
                                       ? Theme.bgSurfaceElevated : "transparent"
                                border.width: nextBtn.activeFocus ? 1 : 0
                                border.color: Theme.accentText
                                enabled: root.canNext
                                activeFocusOnTab: root.canNext
                                Accessible.role: Accessible.Button
                                Accessible.name: L10n.nextVideo
                                Accessible.onPressAction: root.stepRequested(1)
                                Keys.onReturnPressed: event => { root.stepRequested(1); event.accepted = true }
                                Keys.onEnterPressed: event => { root.stepRequested(1); event.accepted = true }
                                Keys.onSpacePressed: event => {
                                    if (!event.isAutoRepeat) root.stepRequested(1)
                                    event.accepted = true
                                }
                                Icon { anchors.centerIn: parent; name: "chevronRight"; size: 14; color: Theme.textPrimary }
                                MouseArea {
                                    id: nextMouse; anchors.fill: parent; hoverEnabled: true; enabled: root.canNext
                                    cursorShape: enabled ? Qt.PointingHandCursor : Qt.ArrowCursor
                                    onClicked: {
                                        nextBtn.forceActiveFocus()
                                        root.stepRequested(1)
                                    }
                                }
                                ToolTip.visible: nextMouse.containsMouse && root.canNext
                                ToolTip.delay: 250
                                ToolTip.text: L10n.nextVideo
                            }
                        }
                    }

                    // Schließen oben rechts
                    AppButton {
                        anchors.top: parent.top
                        anchors.right: parent.right
                        anchors.margins: 12
                        size: "sm"
                        radius: Theme.radiusPill
                        iconName: "close"
                        iconSize: 15
                        variant: "secondary"
                        tooltip: L10n.close
                        onClicked: root.closeRequested()
                    }

                    // Badges unten rechts
                    Row {
                        anchors.right: parent.right
                        anchors.bottom: parent.bottom
                        anchors.margins: 12
                        spacing: 6

                        Rectangle {
                            visible: root.videoHeight > 0
                            height: 22
                            width: resLbl.implicitWidth + 12
                            radius: 5
                            color: Theme.bgBadgeDark
                            Label {
                                id: resLbl
                                anchors.centerIn: parent
                                text: Format.resolutionLabel(root.videoHeight)
                                font.pixelSize: 11
                                font.weight: Font.Bold
                                color: Theme.resolutionColor(root.videoHeight)
                            }
                        }
                        Rectangle {
                            height: 22
                            width: durLbl.implicitWidth + 12
                            radius: 5
                            color: Theme.bgBadgeDark
                            Label {
                                id: durLbl
                                anchors.centerIn: parent
                                text: Format.formatDuration(root.videoDuration)
                                font.pixelSize: 11
                                font.weight: Font.DemiBold
                                color: Theme.textPrimary
                            }
                        }
                    }

                    // 4 abgerundete Ecken-Masken exakt auf Theme.bgSidebar + Rahmen
                    Image {
                        anchors.top: parent.top; anchors.left: parent.left
                        anchors.topMargin: -1; anchors.leftMargin: -1
                        width: Theme.radiusMd; height: Theme.radiusMd
                        source: Icons.cornerMask(Theme.bgSidebar.toString()); sourceSize: Qt.size(22, 22)
                    }
                    Image {
                        anchors.top: parent.top; anchors.right: parent.right
                        anchors.topMargin: -1; anchors.rightMargin: -1
                        width: Theme.radiusMd; height: Theme.radiusMd; rotation: 90
                        source: Icons.cornerMask(Theme.bgSidebar.toString()); sourceSize: Qt.size(22, 22)
                    }
                    Image {
                        anchors.bottom: parent.bottom; anchors.right: parent.right
                        anchors.bottomMargin: -1; anchors.rightMargin: -1
                        width: Theme.radiusMd; height: Theme.radiusMd; rotation: 180
                        source: Icons.cornerMask(Theme.bgSidebar.toString()); sourceSize: Qt.size(22, 22)
                    }
                    Image {
                        anchors.bottom: parent.bottom; anchors.left: parent.left
                        anchors.bottomMargin: -1; anchors.leftMargin: -1
                        width: Theme.radiusMd; height: Theme.radiusMd; rotation: 270
                        source: Icons.cornerMask(Theme.bgSidebar.toString()); sourceSize: Qt.size(22, 22)
                    }
                    Rectangle {
                        anchors.fill: parent
                        radius: Theme.radiusMd
                        color: "transparent"
                        border.width: 1
                        border.color: Theme.borderSubtle
                    }
}
