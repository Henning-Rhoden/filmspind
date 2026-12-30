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
    required property bool videoMissing
    required property int videoRating
    required property string videoTags
    required property bool isCurrent
    required property bool selectionMode
    required property bool selected

    signal activated(int modifiers)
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
                                    watchMouse.containsMouse || chMouse.containsMouse ||
                                    row.activeFocus || playBtn.activeFocus || watchBtn.activeFocus ||
                                    moreBtn.activeFocus || chLbl.activeFocus
    readonly property string thumbSource: (lib && lib.thumbnailRevision >= 0)
        ? lib.thumbnailUrl(videoHash, videoPath, videoDuration)
        : ""
    // Nicht an animierte row.color binden (vermeidet SVG-Neuerzeugung pro Hover-Frame)
    readonly property string cornerUri: Icons.cornerMask(
        (hovered ? Theme.bgSurfaceHover : Theme.bgSurface).toString())
    readonly property string accessibleDesc: {
        const parts = []
        if (videoChannel.length > 0) parts.push(videoChannel)
        if (videoMissing) parts.push(L10n.fileMissing)
        if (selectionMode) parts.push(selected ? L10n.selectedStatus : L10n.notSelectedStatus)
        return parts.join(" · ")
    }

    height: 76
    radius: Theme.radiusMd
    color: selected ? Theme.accentSubtle : (hovered ? Theme.bgSurfaceHover : Theme.bgSurface)
    border.width: (selected || isCurrent || activeFocus) ? 2 : 1
    border.color: selected ? Theme.accentText
                : (isCurrent ? Theme.borderFocus
                   : (activeFocus ? Theme.accentText : (hovered ? Theme.borderStrong : Theme.borderSubtle)))
    activeFocusOnTab: true
    Accessible.role: Accessible.Button
    Accessible.name: videoTitle
    Accessible.description: accessibleDesc
    Accessible.checkable: selectionMode
    Accessible.checked: selected
    Accessible.onPressAction: row.activated(0)
    Keys.onReturnPressed: event => { row.activated(0); event.accepted = true }
    Keys.onEnterPressed: event => { row.activated(0); event.accepted = true }
    Keys.onSpacePressed: event => {
        if (!event.isAutoRepeat) row.activated(0)
        event.accepted = true
    }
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
            row.forceActiveFocus()
            if (event.button === Qt.RightButton) {
                row.contextRequested()
            } else {
                row.activated(event.modifiers)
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
                opacity: row.hovered && !row.selectionMode ? 1.0 : 0.0
                visible: opacity > 0.01
                Behavior on opacity { NumberAnimation { duration: 100 } }
                Item {
                    id: playBtn
                    anchors.centerIn: parent
                    width: 28
                    height: 28
                    scale: playMouse.containsMouse ? 1.08 : 1.0
                    activeFocusOnTab: true
                    Accessible.role: Accessible.Button
                    Accessible.name: L10n.t("Abspielen", "Play")
                    Accessible.onPressAction: row.playRequested()
                    Keys.onReturnPressed: event => { row.playRequested(); event.accepted = true }
                    Keys.onEnterPressed: event => { row.playRequested(); event.accepted = true }
                    Keys.onSpacePressed: event => {
                        if (!event.isAutoRepeat) row.playRequested()
                        event.accepted = true
                    }
                    Behavior on scale { NumberAnimation { duration: 100 } }
                    Icon {
                        anchors.fill: parent
                        name: "play"
                        size: 28
                    }
                    Rectangle {
                        anchors.fill: parent
                        radius: width / 2
                        color: "transparent"
                        border.width: playBtn.activeFocus ? 2 : 0
                        border.color: Theme.accentText
                    }
                    MouseArea {
                        id: playMouse
                        anchors.fill: parent
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        onClicked: {
                            playBtn.forceActiveFocus()
                            row.playRequested()
                        }
                    }
                }
            }

            Image { anchors.top: parent.top; anchors.left: parent.left; anchors.topMargin: -1; anchors.leftMargin: -1; width: 7; height: 7; source: row.cornerUri; sourceSize: Qt.size(16, 16) }
            Image { anchors.top: parent.top; anchors.right: parent.right; anchors.topMargin: -1; anchors.rightMargin: -1; width: 7; height: 7; rotation: 90; source: row.cornerUri; sourceSize: Qt.size(16, 16) }
            Image { anchors.bottom: parent.bottom; anchors.right: parent.right; anchors.bottomMargin: -1; anchors.rightMargin: -1; width: 7; height: 7; rotation: 180; source: row.cornerUri; sourceSize: Qt.size(16, 16) }
            Image { anchors.bottom: parent.bottom; anchors.left: parent.left; anchors.bottomMargin: -1; anchors.leftMargin: -1; width: 7; height: 7; rotation: 270; source: row.cornerUri; sourceSize: Qt.size(16, 16) }

            Rectangle {
                objectName: "rowSelectionCheck"
                visible: row.selectionMode || row.selected
                anchors.top: parent.top
                anchors.left: parent.left
                anchors.margins: 4
                width: 20
                height: 20
                radius: 5
                z: 3
                color: row.selected ? Theme.accent : Theme.bgBadgeDark
                border.width: 1
                border.color: row.selected ? Theme.accent : Theme.textSecondary

                Icon {
                    anchors.centerIn: parent
                    visible: row.selected
                    name: "check"
                    size: 12
                    color: "#ffffff"
                }
            }
        }

        // Titel, Kanal, Tags
        ColumnLayout {
            Layout.fillWidth: true
            spacing: 4

            RowLayout {
                Layout.fillWidth: true
                spacing: 6

                Label {
                    Layout.fillWidth: true
                    text: row.videoTitle
                    textFormat: Text.PlainText
                    elide: Text.ElideRight
                    font.pixelSize: 13
                    font.weight: Font.DemiBold
                    color: Theme.textPrimary
                }
                Rectangle {
                    visible: row.videoMissing
                    Layout.preferredHeight: 18
                    Layout.preferredWidth: missingRow.implicitWidth + 10
                    radius: 4
                    color: Theme.dangerSubtle
                    border.width: 1
                    border.color: Theme.danger

                    RowLayout {
                        id: missingRow
                        anchors.centerIn: parent
                        spacing: 4
                        Icon { name: "alertCircle"; size: 11; color: Theme.danger }
                        Label {
                            text: L10n.fileMissing
                            font.pixelSize: 10
                            font.weight: Font.Bold
                            color: Theme.danger
                        }
                    }
                }
            }

            RowLayout {
                Layout.fillWidth: true
                spacing: 8

                Label {
                    id: chLbl
                    text: row.videoChannel || L10n.unknownChannel
                    textFormat: Text.PlainText
                    elide: Text.ElideRight
                    Layout.maximumWidth: 200
                    font.pixelSize: 12
                    font.underline: row.videoChannel.length > 0 && (chMouse.containsMouse || chLbl.activeFocus)
                    color: (row.videoChannel.length > 0 && (chMouse.containsMouse || chLbl.activeFocus))
                           ? Theme.accentText : Theme.textSecondary
                    activeFocusOnTab: row.videoChannel.length > 0
                    Accessible.role: Accessible.Link
                    Accessible.name: L10n.filterByChannel
                    Accessible.description: row.videoChannel
                    Accessible.onPressAction: row.channelClicked(row.videoChannel)
                    Keys.onReturnPressed: event => { row.channelClicked(row.videoChannel); event.accepted = true }
                    Keys.onEnterPressed: event => { row.channelClicked(row.videoChannel); event.accepted = true }
                    Keys.onSpacePressed: event => {
                        if (!event.isAutoRepeat) row.channelClicked(row.videoChannel)
                        event.accepted = true
                    }

                    MouseArea {
                        id: chMouse
                        anchors.fill: parent
                        hoverEnabled: row.videoChannel.length > 0
                        enabled: row.videoChannel.length > 0
                        cursorShape: enabled ? Qt.PointingHandCursor : Qt.ArrowCursor
                        onClicked: {
                            chLbl.forceActiveFocus()
                            row.channelClicked(row.videoChannel)
                        }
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
                            color: Format.withAlpha(hex, (chipMouse.containsMouse || chip.activeFocus) ? 0.24 : 0.14)
                            border.width: chip.activeFocus ? 2 : 1
                            border.color: chip.activeFocus ? Theme.accentText
                                        : Format.withAlpha(hex, chipMouse.containsMouse ? 0.7 : 0.35)
                            activeFocusOnTab: true
                            Accessible.role: Accessible.Button
                            Accessible.name: L10n.t("Tag filtern: ", "Filter tag: ") + chip.modelData
                            Accessible.onPressAction: row.tagClicked(chip.modelData)
                            Keys.onReturnPressed: event => { row.tagClicked(chip.modelData); event.accepted = true }
                            Keys.onEnterPressed: event => { row.tagClicked(chip.modelData); event.accepted = true }
                            Keys.onSpacePressed: event => {
                                if (!event.isAutoRepeat) row.tagClicked(chip.modelData)
                                event.accepted = true
                            }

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
                                onClicked: {
                                    chip.forceActiveFocus()
                                    row.tagClicked(chip.modelData)
                                }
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
            id: watchBtn
            Layout.preferredWidth: 24
            Layout.preferredHeight: 24
            radius: Theme.radiusPill
            opacity: (row.videoWatched || row.hovered || watchBtn.activeFocus) ? 1.0 : 0.25
            color: row.videoWatched ? Theme.successSubtle
                 : ((watchMouse.containsMouse || watchBtn.activeFocus) ? Theme.bgSurfaceElevated : "transparent")
            border.width: watchBtn.activeFocus ? 2 : 1
            border.color: watchBtn.activeFocus ? Theme.accentText
                        : (row.videoWatched ? Theme.success
                           : (watchMouse.containsMouse ? Theme.textSecondary : Theme.borderDefault))
            activeFocusOnTab: true
            Accessible.role: Accessible.Button
            Accessible.name: row.videoWatched ? L10n.markUnwatched : L10n.markWatched
            Accessible.checkable: true
            Accessible.checked: row.videoWatched
            Accessible.onPressAction: row.toggleWatchedRequested()
            Keys.onReturnPressed: event => { row.toggleWatchedRequested(); event.accepted = true }
            Keys.onEnterPressed: event => { row.toggleWatchedRequested(); event.accepted = true }
            Keys.onSpacePressed: event => {
                if (!event.isAutoRepeat) row.toggleWatchedRequested()
                event.accepted = true
            }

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
                onClicked: {
                    watchBtn.forceActiveFocus()
                    row.toggleWatchedRequested()
                }
            }
            ToolTip.visible: watchMouse.containsMouse
            ToolTip.delay: 250
            ToolTip.text: row.videoWatched ? L10n.markUnwatched : L10n.markWatched
        }

        // Menü-Button
        Rectangle {
            id: moreBtn
            Layout.preferredWidth: 28
            Layout.preferredHeight: 28
            radius: Theme.radiusSm
            color: (moreMouse.containsMouse || moreBtn.activeFocus)
                   ? Theme.bgSurfaceElevated : "transparent"
            border.width: moreBtn.activeFocus ? 2 : 0
            border.color: Theme.accentText
            activeFocusOnTab: true
            Accessible.role: Accessible.Button
            Accessible.name: L10n.t("Weitere Aktionen", "More actions")
            Accessible.onPressAction: row.contextRequested()
            Keys.onReturnPressed: event => { row.contextRequested(); event.accepted = true }
            Keys.onEnterPressed: event => { row.contextRequested(); event.accepted = true }
            Keys.onSpacePressed: event => {
                if (!event.isAutoRepeat) row.contextRequested()
                event.accepted = true
            }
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
                onClicked: {
                    moreBtn.forceActiveFocus()
                    row.contextRequested()
                }
            }
            ToolTip.visible: moreMouse.containsMouse
            ToolTip.delay: 300
            ToolTip.text: L10n.t("Weitere Aktionen", "More actions")
        }
    }
}
