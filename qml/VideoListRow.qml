pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Filmspind

Rectangle {
    id: row

    required property Library lib
    required property string videoHash
    required property string videoPath
    required property string videoTitle
    required property string videoChannel
    required property real videoDuration
    required property int videoHeight
    required property real videoSize
    required property bool videoWatched
    required property int videoRating
    required property string videoTags
    required property bool isCurrent

    signal activated()
    signal playRequested()
    signal contextRequested()
    signal toggleWatchedRequested()
    signal channelClicked(string channelName)
    signal tagClicked(string tagName)

    readonly property var tagList: videoTags ? videoTags.split(", ").filter(t => t.length > 0) : []
    readonly property int maxVisibleTags: 4
    readonly property int clampedRating: Format.clampRating(videoRating)
    readonly property var paletteColors: Theme.channelPalette(videoChannel || videoTitle)
    readonly property bool hovered: rowHover.hovered || rowMouse.containsMouse ||
                                    playMouse.containsMouse || moreMouse.containsMouse ||
                                    watchMouse.containsMouse || chMouse.containsMouse
    readonly property string thumbSource: (lib && lib.thumbnailRevision >= 0)
        ? lib.thumbnailUrl(videoHash, videoPath, videoDuration)
        : ""
    // Nicht an animierte row.color binden (vermeidet SVG-Neuerzeugung pro Hover-Frame)
    readonly property string cornerUri: Icons.cornerMask(
        (hovered ? Theme.bgSurfaceHover : Theme.bgSurface).toString())

    height: 76
    radius: Theme.radiusMd
    color: hovered ? Theme.bgSurfaceHover : Theme.bgSurface
    border.width: isCurrent ? 2 : 1
    border.color: isCurrent ? Theme.borderFocus : (hovered ? Theme.borderStrong : Theme.borderSubtle)
    Behavior on border.color { ColorAnimation { duration: 100 } }

    HoverHandler {
        id: rowHover
    }

    MouseArea {
        id: rowMouse
        anchors.fill: parent
        hoverEnabled: true
        acceptedButtons: Qt.LeftButton | Qt.RightButton
        cursorShape: Qt.PointingHandCursor
        onClicked: event => {
            if (event.button === Qt.RightButton) {
                row.contextRequested()
            } else {
                row.activated()
            }
        }
    }

    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: 8
        anchors.rightMargin: 12
        spacing: 14

        // Mini 16:9 Thumbnail
        Item {
            Layout.preferredWidth: 106
            Layout.preferredHeight: 60
            clip: true

            Rectangle {
                anchors.fill: parent
                gradient: Gradient {
                    GradientStop { position: 0.0; color: String(row.paletteColors[0]) }
                    GradientStop { position: 1.0; color: String(row.paletteColors[1]) }
                }
                Icon {
                    anchors.centerIn: parent
                    visible: thumbImg.status !== Image.Ready
                    name: "film"
                    size: 20
                    color: String(row.paletteColors[2])
                    opacity: 0.7
                }
            }

            Image {
                id: thumbImg
                anchors.fill: parent
                source: row.thumbSource
                fillMode: Image.PreserveAspectCrop
                asynchronous: true
                cache: true
                smooth: true
                opacity: status === Image.Ready ? 1.0 : 0.0
            }

            Rectangle {
                anchors.right: parent.right
                anchors.bottom: parent.bottom
                anchors.margins: 4
                height: 16
                width: durLbl.implicitWidth + 7
                radius: 4
                color: Theme.bgBadgeDark
                Label {
                    id: durLbl
                    anchors.centerIn: parent
                    text: Format.formatDuration(row.videoDuration)
                    font.pixelSize: 10
                    font.weight: Font.DemiBold
                    color: Theme.textPrimary
                }
            }

            Rectangle {
                visible: row.videoWatched
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.bottom: parent.bottom
                height: 2
                color: Theme.success
                opacity: 0.85
            }

            Rectangle {
                anchors.fill: parent
                color: "#5506090d"
                opacity: row.hovered ? 1.0 : 0.0
                visible: opacity > 0.01
                Behavior on opacity { NumberAnimation { duration: 100 } }
                Item {
                    anchors.centerIn: parent
                    width: 28
                    height: 28
                    scale: playMouse.containsMouse ? 1.08 : 1.0
                    Behavior on scale { NumberAnimation { duration: 100 } }
                    Icon {
                        anchors.fill: parent
                        name: "play"
                        size: 28
                    }
                    MouseArea {
                        id: playMouse
                        anchors.fill: parent
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        onClicked: row.playRequested()
                    }
                }
            }

            Image { anchors.top: parent.top; anchors.left: parent.left; anchors.topMargin: -1; anchors.leftMargin: -1; width: 7; height: 7; source: row.cornerUri; sourceSize: Qt.size(16, 16) }
            Image { anchors.top: parent.top; anchors.right: parent.right; anchors.topMargin: -1; anchors.rightMargin: -1; width: 7; height: 7; rotation: 90; source: row.cornerUri; sourceSize: Qt.size(16, 16) }
            Image { anchors.bottom: parent.bottom; anchors.right: parent.right; anchors.bottomMargin: -1; anchors.rightMargin: -1; width: 7; height: 7; rotation: 180; source: row.cornerUri; sourceSize: Qt.size(16, 16) }
            Image { anchors.bottom: parent.bottom; anchors.left: parent.left; anchors.bottomMargin: -1; anchors.leftMargin: -1; width: 7; height: 7; rotation: 270; source: row.cornerUri; sourceSize: Qt.size(16, 16) }
        }

        // Titel, Kanal, Tags
        ColumnLayout {
            Layout.fillWidth: true
            spacing: 4

            Label {
                Layout.fillWidth: true
                text: row.videoTitle
                textFormat: Text.PlainText
                elide: Text.ElideRight
                font.pixelSize: 13
                font.weight: Font.DemiBold
                color: Theme.textPrimary
            }

            RowLayout {
                Layout.fillWidth: true
                spacing: 8

                Label {
                    text: row.videoChannel || L10n.unknownChannel
                    textFormat: Text.PlainText
                    elide: Text.ElideRight
                    Layout.maximumWidth: 200
                    font.pixelSize: 12
                    font.underline: row.videoChannel.length > 0 && chMouse.containsMouse
                    color: (row.videoChannel.length > 0 && chMouse.containsMouse)
                           ? Theme.accentText : Theme.textSecondary

                    MouseArea {
                        id: chMouse
                        anchors.fill: parent
                        hoverEnabled: row.videoChannel.length > 0
                        enabled: row.videoChannel.length > 0
                        cursorShape: enabled ? Qt.PointingHandCursor : Qt.ArrowCursor
                        onClicked: row.channelClicked(row.videoChannel)
                    }
                }

                Row {
                    Layout.fillWidth: true
                    spacing: 5
                    clip: true

                    Repeater {
                        model: row.tagList.slice(0, row.maxVisibleTags)
                        delegate: Rectangle {
                            id: chip
                            required property string modelData
                            readonly property string hex: row.lib.colorRevision >= 0
                                ? row.lib.color(modelData)
                                : "#58a6ff"

                            height: 18
                            width: Math.min(92, chipLbl.implicitWidth + 10)
                            radius: Theme.radiusPill
                            color: Format.withAlpha(hex, chipMouse.containsMouse ? 0.24 : 0.14)
                            border.width: 1
                            border.color: Format.withAlpha(hex, chipMouse.containsMouse ? 0.7 : 0.35)

                            Label {
                                id: chipLbl
                                anchors.centerIn: parent
                                width: Math.min(implicitWidth, chip.width - 8)
                                text: chip.modelData
                                textFormat: Text.PlainText
                                elide: Text.ElideRight
                                font.pixelSize: 10
                                font.weight: Font.Medium
                                color: chip.hex
                            }

                            MouseArea {
                                id: chipMouse
                                anchors.fill: parent
                                hoverEnabled: true
                                cursorShape: Qt.PointingHandCursor
                                onClicked: row.tagClicked(chip.modelData)
                            }
                        }
                    }

                    Rectangle {
                        visible: row.tagList.length > row.maxVisibleTags
                        height: 18
                        width: moreTagLbl.implicitWidth + 8
                        radius: Theme.radiusPill
                        color: Theme.bgSurfaceElevated
                        Label {
                            id: moreTagLbl
                            anchors.centerIn: parent
                            text: "+" + (row.tagList.length - row.maxVisibleTags)
                            font.pixelSize: 10
                            color: Theme.textSecondary
                        }
                    }
                }
            }
        }

        // Auflösung (feste Breite auch bei fehlender Auflösung)
        Item {
            Layout.preferredWidth: 48
            Layout.preferredHeight: 22

            Rectangle {
                visible: row.videoHeight > 0
                anchors.fill: parent
                radius: 5
                color: Theme.bgSurfaceElevated
                border.width: 1
                border.color: Theme.borderSubtle
                Label {
                    anchors.centerIn: parent
                    text: Format.resolutionLabel(row.videoHeight)
                    font.pixelSize: 10
                    font.weight: Font.Bold
                    color: Theme.resolutionColor(row.videoHeight)
                }
            }
        }

        // Dateigröße
        Label {
            Layout.preferredWidth: 74
            horizontalAlignment: Text.AlignRight
            text: Format.formatSize(row.videoSize)
            font.pixelSize: 12
            color: Theme.textSecondary
        }

        // Sterne
        Label {
            Layout.preferredWidth: 66
            horizontalAlignment: Text.AlignRight
            text: row.clampedRating > 0 ? ("★".repeat(row.clampedRating) + "☆".repeat(5 - row.clampedRating)) : "–"
            font.pixelSize: 12
            color: row.clampedRating > 0 ? Theme.warning : Theme.textMuted
        }

        // 1-Klick Gesehen-Toggle
        Rectangle {
            Layout.preferredWidth: 24
            Layout.preferredHeight: 24
            radius: Theme.radiusPill
            opacity: (row.videoWatched || row.hovered) ? 1.0 : 0.25
            color: row.videoWatched ? Theme.successSubtle
                 : (watchMouse.containsMouse ? Theme.bgSurfaceElevated : "transparent")
            border.width: 1
            border.color: row.videoWatched ? Theme.success
                        : (watchMouse.containsMouse ? Theme.textSecondary : Theme.borderDefault)

            Icon {
                anchors.centerIn: parent
                name: "check"
                size: 12
                color: row.videoWatched ? Theme.success : Theme.textMuted
            }
            MouseArea {
                id: watchMouse
                anchors.fill: parent
                hoverEnabled: true
                cursorShape: Qt.PointingHandCursor
                onClicked: row.toggleWatchedRequested()
            }
            ToolTip.visible: watchMouse.containsMouse
            ToolTip.delay: 250
            ToolTip.text: row.videoWatched ? L10n.markUnwatched : L10n.markWatched
        }

        // Menü-Button
        Rectangle {
            Layout.preferredWidth: 28
            Layout.preferredHeight: 28
            radius: Theme.radiusSm
            color: moreMouse.containsMouse ? Theme.bgSurfaceElevated : "transparent"
            Icon {
                anchors.centerIn: parent
                name: "more"
                size: 15
                color: Theme.textSecondary
            }
            MouseArea {
                id: moreMouse
                anchors.fill: parent
                hoverEnabled: true
                cursorShape: Qt.PointingHandCursor
                onClicked: row.contextRequested()
            }
            ToolTip.visible: moreMouse.containsMouse
            ToolTip.delay: 300
            ToolTip.text: L10n.t("Weitere Aktionen", "More actions")
        }
    }
}
