pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Filmspind

Rectangle {
    id: card

    required property Library lib
    required property string videoHash
    required property string videoPath
    required property string videoTitle
    required property string videoChannel
    required property real videoDuration
    required property int videoHeight
    required property bool videoWatched
    required property bool videoMissing
    required property int videoRating
    required property string videoTags
    required property bool isCurrent
    required property bool selectionMode
    required property bool selected
    property bool compact: false

    signal activated(int modifiers)
    signal playRequested()
    signal contextRequested()
    signal toggleWatchedRequested()
    signal channelClicked(string channelName)
    signal tagClicked(string tagName)

    readonly property var tagList: videoTags ? videoTags.split(", ").filter(t => t.length > 0) : []
    readonly property int maxVisibleTags: compact ? 2 : 3
    readonly property int clampedRating: Format.clampRating(videoRating)
    readonly property var paletteColors: Theme.channelPalette(videoChannel || videoTitle)
    readonly property bool hovered: cardHover.hovered || cardMouse.containsMouse ||
                                    playMouse.containsMouse || moreMouse.containsMouse ||
                                    watchMouse.containsMouse || chMouse.containsMouse ||
                                    card.activeFocus || playBtn.activeFocus || watchBtn.activeFocus ||
                                    moreBtn.activeFocus || chLbl.activeFocus
    readonly property string thumbSource: (lib && lib.thumbnailRevision >= 0)
        ? lib.thumbnailUrl(videoHash, videoPath, videoDuration)
        : ""
    readonly property string cornerUri: Icons.cornerMask(Theme.bgCanvas.toString())
    readonly property string accessibleDesc: {
        const parts = []
        if (videoChannel.length > 0) parts.push(videoChannel)
        if (videoMissing) parts.push(L10n.fileMissing)
        if (selectionMode) parts.push(selected ? L10n.selectedStatus : L10n.notSelectedStatus)
        return parts.join(" · ")
    }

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
    Accessible.onPressAction: card.activated(0)
    Keys.onReturnPressed: event => { card.activated(0); event.accepted = true }
    Keys.onEnterPressed: event => { card.activated(0); event.accepted = true }
    Keys.onSpacePressed: event => {
        if (!event.isAutoRepeat) card.activated(0)
        event.accepted = true
    }
    Behavior on color { ColorAnimation { duration: 110 } }
    Behavior on border.color { ColorAnimation { duration: 110 } }

    HoverHandler {
        id: cardHover
    }

    MouseArea {
        id: cardMouse
        anchors.fill: parent
        hoverEnabled: true
        acceptedButtons: Qt.LeftButton | Qt.RightButton
        cursorShape: Qt.PointingHandCursor
        onClicked: event => {
            card.forceActiveFocus()
            if (event.button === Qt.RightButton) {
                card.contextRequested()
            } else {
                card.activated(event.modifiers)
            }
        }
    }

    // 16:9 Thumbnail-Bereich
    Item {
        id: thumbBox
        anchors.top: parent.top
        anchors.left: parent.left
        anchors.right: parent.right
        height: Math.round(width * 0.54)
        clip: true

        // Fallback-Verlauf
        Rectangle {
            anchors.fill: parent
            gradient: Gradient {
                GradientStop { position: 0.0; color: String(card.paletteColors[0]) }
                GradientStop { position: 1.0; color: String(card.paletteColors[1]) }
            }

            Column {
                anchors.centerIn: parent
                spacing: 6
                visible: thumbImg.status !== Image.Ready

                Icon {
                    anchors.horizontalCenter: parent.horizontalCenter
                    name: "film"
                    size: card.compact ? 24 : 30
                    color: String(card.paletteColors[2])
                    opacity: 0.72
                }
                Label {
                    anchors.horizontalCenter: parent.horizontalCenter
                    visible: card.videoChannel.length > 0 && !card.compact
                    text: Format.truncate(card.videoChannel, 22)
                    textFormat: Text.PlainText
                    font.pixelSize: 11
                    font.weight: Font.Medium
                    color: String(card.paletteColors[2])
                    opacity: 0.8
                }
            }
        }

        // Echtes Thumbnail
        Image {
            id: thumbImg
            anchors.fill: parent
            source: card.thumbSource
            fillMode: Image.PreserveAspectCrop
            asynchronous: true
            cache: true
            smooth: true
            opacity: status === Image.Ready ? 1.0 : 0.0
            Behavior on opacity { NumberAnimation { duration: 180 } }
        }

        // Subtile Vignette unten für Kontrast der Badges
        Rectangle {
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.bottom: parent.bottom
            height: 44
            gradient: Gradient {
                GradientStop { position: 0.0; color: "#00000000" }
                GradientStop { position: 1.0; color: "#9906090d" }
            }
        }

        // Hover Play-Overlay
        Rectangle {
            anchors.fill: parent
            color: "#5206090d"
            opacity: card.hovered && !card.selectionMode ? 1.0 : 0.0
            visible: opacity > 0.01
            Behavior on opacity { NumberAnimation { duration: 130 } }

            Item {
                id: playBtn
                anchors.centerIn: parent
                width: card.compact ? 38 : 44
                height: width
                scale: playMouse.containsMouse ? 1.08 : 1.0
                activeFocusOnTab: true
                Accessible.role: Accessible.Button
                Accessible.name: L10n.t("Abspielen", "Play")
                Accessible.onPressAction: card.playRequested()
                Keys.onReturnPressed: event => { card.playRequested(); event.accepted = true }
                Keys.onEnterPressed: event => { card.playRequested(); event.accepted = true }
                Keys.onSpacePressed: event => {
                    if (!event.isAutoRepeat) card.playRequested()
                    event.accepted = true
                }
                Behavior on scale { NumberAnimation { duration: 100 } }

                Icon {
                    anchors.fill: parent
                    name: "play"
                    size: card.compact ? 38 : 44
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
                        card.playRequested()
                    }
                }
                ToolTip.visible: playMouse.containsMouse
                ToolTip.delay: 250
                ToolTip.text: L10n.t("Abspielen", "Play")
            }
        }

        // Auswahl-Checkbox (links oben)
        Rectangle {
            objectName: "cardSelectionCheck"
            visible: card.selectionMode || card.selected
            anchors.top: parent.top
            anchors.left: parent.left
            anchors.margins: 8
            width: 22
            height: 22
            radius: 6
            z: 3
            color: card.selected ? Theme.accent : Theme.bgBadgeDark
            border.width: 1
            border.color: card.selected ? Theme.accent : Theme.textSecondary

            Icon {
                anchors.centerIn: parent
                visible: card.selected
                name: "check"
                size: 13
                color: "#ffffff"
            }
        }

        // Auflösungs-Badge (links oben, unterhalb der Auswahl-Checkbox)
        Rectangle {
            visible: card.videoHeight > 0
            anchors.top: parent.top
            anchors.left: parent.left
            anchors.topMargin: (card.selectionMode || card.selected) ? 36 : 8
            anchors.leftMargin: 8
            height: 20
            width: resLbl.implicitWidth + 10
            radius: 5
            color: Theme.bgBadgeDark

            Label {
                id: resLbl
                anchors.centerIn: parent
                text: Format.resolutionLabel(card.videoHeight)
                font.pixelSize: 10
                font.weight: Font.Bold
                color: Theme.resolutionColor(card.videoHeight)
            }
        }

        // Fehlende Datei hervorheben
        Rectangle {
            visible: card.videoMissing
            anchors.left: parent.left
            anchors.bottom: parent.bottom
            anchors.leftMargin: 8
            anchors.bottomMargin: 8
            height: 20
            width: missingLbl.implicitWidth + 10
            radius: 5
            color: Theme.dangerSubtle
            border.width: 1
            border.color: Theme.danger

            Label {
                id: missingLbl
                anchors.centerIn: parent
                text: L10n.fileMissing
                font.pixelSize: 10
                font.weight: Font.Bold
                color: Theme.danger
            }
        }

        // 1-Klick Gesehen-Toggle + Menü-Button (rechts oben)
        Row {
            anchors.top: parent.top
            anchors.right: parent.right
            anchors.margins: 8
            spacing: 5

            Rectangle {
                id: watchBtn
                visible: card.videoWatched || card.hovered || watchBtn.activeFocus
                width: 24
                height: 24
                radius: Theme.radiusPill
                color: card.videoWatched
                     ? ((watchMouse.containsMouse || watchBtn.activeFocus) ? Theme.successSubtle : Theme.bgBadgeDark)
                     : ((watchMouse.containsMouse || watchBtn.activeFocus) ? Theme.bgSurfaceElevated : Theme.bgBadgeDark)
                border.width: watchBtn.activeFocus ? 2 : 1
                border.color: watchBtn.activeFocus ? Theme.accentText
                            : (card.videoWatched ? Theme.success
                               : (watchMouse.containsMouse ? Theme.textSecondary : Theme.borderDefault))
                activeFocusOnTab: true
                Accessible.role: Accessible.Button
                Accessible.name: card.videoWatched ? L10n.markUnwatched : L10n.markWatched
                Accessible.checkable: true
                Accessible.checked: card.videoWatched
                Accessible.onPressAction: card.toggleWatchedRequested()
                Keys.onReturnPressed: event => { card.toggleWatchedRequested(); event.accepted = true }
                Keys.onEnterPressed: event => { card.toggleWatchedRequested(); event.accepted = true }
                Keys.onSpacePressed: event => {
                    if (!event.isAutoRepeat) card.toggleWatchedRequested()
                    event.accepted = true
                }

                Icon {
                    anchors.centerIn: parent
                    name: "check"
                    size: 16
                    color: card.videoWatched ? Theme.success : Theme.textSecondary
                }
                MouseArea {
                    id: watchMouse
                    anchors.fill: parent
                    hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor
                    onClicked: {
                        watchBtn.forceActiveFocus()
                        card.toggleWatchedRequested()
                    }
                }
                ToolTip.visible: watchMouse.containsMouse
                ToolTip.delay: 250
                ToolTip.text: card.videoWatched ? L10n.markUnwatched : L10n.markWatched
            }

            Rectangle {
                id: moreBtn
                visible: card.hovered || moreBtn.activeFocus
                width: 24
                height: 24
                radius: Theme.radiusPill
                color: (moreMouse.containsMouse || moreBtn.activeFocus)
                       ? Theme.bgSurfaceElevated : Theme.bgBadgeDark
                border.width: moreBtn.activeFocus ? 2 : 1
                border.color: moreBtn.activeFocus ? Theme.accentText
                            : (moreMouse.containsMouse ? Theme.textSecondary : Theme.borderDefault)
                activeFocusOnTab: true
                Accessible.role: Accessible.Button
                Accessible.name: L10n.t("Weitere Aktionen", "More actions")
                Accessible.onPressAction: card.contextRequested()
                Keys.onReturnPressed: event => { card.contextRequested(); event.accepted = true }
                Keys.onEnterPressed: event => { card.contextRequested(); event.accepted = true }
                Keys.onSpacePressed: event => {
                    if (!event.isAutoRepeat) card.contextRequested()
                    event.accepted = true
                }

                Icon {
                    anchors.centerIn: parent
                    name: "more"
                    size: 13
                    color: Theme.textPrimary
                }
                MouseArea {
                    id: moreMouse
                    anchors.fill: parent
                    hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor
                    onClicked: {
                        moreBtn.forceActiveFocus()
                        card.contextRequested()
                    }
                }
                ToolTip.visible: moreMouse.containsMouse
                ToolTip.delay: 250
                ToolTip.text: L10n.t("Weitere Aktionen", "More actions")
            }
        }

        // Dauer-Badge (rechts unten)
        Rectangle {
            anchors.right: parent.right
            anchors.bottom: parent.bottom
            anchors.margins: 8
            height: 20
            width: durLbl.implicitWidth + 10
            radius: 5
            color: Theme.bgBadgeDark

            Label {
                id: durLbl
                anchors.centerIn: parent
                text: Format.formatDuration(card.videoDuration)
                font.pixelSize: 11
                font.weight: Font.DemiBold
                color: Theme.textPrimary
            }
        }

        // Subtile grüne Linie für gesehene Videos
        Rectangle {
            visible: card.videoWatched
            anchors.left: parent.left
            anchors.right: parent.right
            anchors.bottom: parent.bottom
            anchors.leftMargin: 1
            anchors.rightMargin: 1
            height: 2
            color: Theme.success
            opacity: 0.8
        }

        // Obere linke & rechte abgerundete Ecken-Maske
        Image {
            anchors.top: parent.top
            anchors.left: parent.left
            anchors.topMargin: -1
            anchors.leftMargin: -1
            width: Theme.radiusMd
            height: Theme.radiusMd
            source: card.cornerUri
            sourceSize: Qt.size(20, 20)
            smooth: true
        }
        Image {
            anchors.top: parent.top
            anchors.right: parent.right
            anchors.topMargin: -1
            anchors.rightMargin: -1
            width: Theme.radiusMd
            height: Theme.radiusMd
            rotation: 90
            source: card.cornerUri
            sourceSize: Qt.size(20, 20)
            smooth: true
        }
    }

    // Feine Trennlinie unter Thumbnail
    Rectangle {
        anchors.top: thumbBox.bottom
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.leftMargin: 1
        anchors.rightMargin: 1
        height: 1
        color: Theme.borderSubtle
    }

    // Info-Bereich unten
    ColumnLayout {
        anchors.top: thumbBox.bottom
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        anchors.leftMargin: card.compact ? 10 : 12
        anchors.rightMargin: card.compact ? 10 : 12
        anchors.topMargin: card.compact ? 8 : 10
        anchors.bottomMargin: card.compact ? 8 : 10
        spacing: card.compact ? 4 : 5

        Label {
            Layout.fillWidth: true
            Layout.preferredHeight: card.compact ? 38 : 42
            text: card.videoTitle
            textFormat: Text.PlainText
            wrapMode: Text.Wrap
            maximumLineCount: 2
            elide: Text.ElideRight
            font.pixelSize: card.compact ? 12 : 13
            font.weight: Font.DemiBold
            lineHeight: 1.2
            color: Theme.textPrimary
        }

        RowLayout {
            Layout.fillWidth: true
            spacing: 6

            Label {
                id: chLbl
                Layout.fillWidth: true
                text: card.videoChannel || L10n.unknownChannel
                textFormat: Text.PlainText
                elide: Text.ElideRight
                font.pixelSize: card.compact ? 11 : 12
                font.underline: card.videoChannel.length > 0 && (chMouse.containsMouse || chLbl.activeFocus)
                color: (card.videoChannel.length > 0 && (chMouse.containsMouse || chLbl.activeFocus))
                       ? Theme.accentText : Theme.textSecondary
                activeFocusOnTab: card.videoChannel.length > 0
                Accessible.role: Accessible.Link
                Accessible.name: L10n.filterByChannel
                Accessible.description: card.videoChannel
                Accessible.onPressAction: card.channelClicked(card.videoChannel)
                Keys.onReturnPressed: event => { card.channelClicked(card.videoChannel); event.accepted = true }
                Keys.onEnterPressed: event => { card.channelClicked(card.videoChannel); event.accepted = true }
                Keys.onSpacePressed: event => {
                    if (!event.isAutoRepeat) card.channelClicked(card.videoChannel)
                    event.accepted = true
                }

                MouseArea {
                    id: chMouse
                    anchors.fill: parent
                    hoverEnabled: card.videoChannel.length > 0
                    enabled: card.videoChannel.length > 0
                    cursorShape: enabled ? Qt.PointingHandCursor : Qt.ArrowCursor
                    onClicked: {
                        chLbl.forceActiveFocus()
                        card.channelClicked(card.videoChannel)
                    }
                }
            }

            Label {
                visible: card.clampedRating > 0
                text: "★".repeat(card.clampedRating) + "☆".repeat(5 - card.clampedRating)
                font.pixelSize: card.compact ? 10 : 11
                color: Theme.warning
            }
        }

        Row {
            Layout.fillWidth: true
            Layout.preferredHeight: 20
            spacing: 5
            clip: true

            Repeater {
                model: card.tagList.slice(0, card.maxVisibleTags)
                delegate: Rectangle {
                    id: chip
                    required property string modelData
                    readonly property string hex: card.lib.colorRevision >= 0
                        ? card.lib.color(modelData)
                        : "#58a6ff"

                    height: 20
                    width: Math.min(92, chipLbl.implicitWidth + 12)
                    radius: Theme.radiusPill
                    color: Format.withAlpha(hex, (chipMouse.containsMouse || chip.activeFocus) ? 0.24 : 0.14)
                    border.width: chip.activeFocus ? 2 : 1
                    border.color: chip.activeFocus ? Theme.accentText
                                : Format.withAlpha(hex, chipMouse.containsMouse ? 0.7 : 0.35)
                    activeFocusOnTab: true
                    Accessible.role: Accessible.Button
                    Accessible.name: L10n.t("Tag filtern: ", "Filter tag: ") + chip.modelData
                    Accessible.onPressAction: card.tagClicked(chip.modelData)
                    Keys.onReturnPressed: event => { card.tagClicked(chip.modelData); event.accepted = true }
                    Keys.onEnterPressed: event => { card.tagClicked(chip.modelData); event.accepted = true }
                    Keys.onSpacePressed: event => {
                        if (!event.isAutoRepeat) card.tagClicked(chip.modelData)
                        event.accepted = true
                    }

                    Label {
                        id: chipLbl
                        anchors.centerIn: parent
                        width: Math.min(implicitWidth, chip.width - 10)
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
                            card.tagClicked(chip.modelData)
                        }
                    }
                }
            }

            Rectangle {
                visible: card.tagList.length > card.maxVisibleTags
                height: 20
                width: extraLbl.implicitWidth + 10
                radius: Theme.radiusPill
                color: Theme.bgSurfaceElevated

                Label {
                    id: extraLbl
                    anchors.centerIn: parent
                    text: "+" + (card.tagList.length - card.maxVisibleTags)
                    font.pixelSize: 10
                    font.weight: Font.Medium
                    color: Theme.textSecondary
                }
            }
        }
    }

    // Durchgehender abgerundeter Rahmen über dem Thumbnail
    Rectangle {
        anchors.fill: parent
        z: 5
        radius: card.radius
        color: "transparent"
        border.width: card.border.width
        border.color: card.border.color
    }
}
