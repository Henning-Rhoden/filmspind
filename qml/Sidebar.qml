pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Filmspind

Rectangle {
    id: sidebar

    required property Library lib
    // "all" | "unwatched" | "topRated" | "playlist"
    property string activeSection: "all"
    property int activePlaylistId: 0
    property bool collapsed: false
    property int activeDownloads: 0

    signal sectionSelected(string section)
    signal playlistSelected(int playlistId, string name)
    signal importRequested()
    signal downloadsRequested()
    signal newPlaylistRequested()
    signal renamePlaylistRequested(int playlistId, string currentName)
    signal deletePlaylistRequested(int playlistId, string name)
    signal checkFilesRequested()
    signal tagsRequested()
    signal statsRequested()
    signal settingsRequested()
    signal shortcutsRequested()
    signal aboutRequested()

    objectName: "sidebar"
    color: Theme.bgSidebar
    clip: true

    // Feine rechte Trennlinie
    Rectangle {
        anchors.top: parent.top
        anchors.bottom: parent.bottom
        anchors.right: parent.right
        width: 1
        color: Theme.borderSubtle
    }

    component NavItem: Rectangle {
        id: nav
        property string iconName: ""
        property string label: ""
        property string badge: ""
        property bool active: false
        property color iconTint: active ? Theme.accentText : Theme.textSecondary
        property int itemHeight: 35
        signal clicked()

        Layout.fillWidth: true
        Layout.preferredHeight: itemHeight
        radius: Theme.radiusSm
        color: active ? Theme.bgSurfaceActive : (navMouse.containsMouse ? Theme.bgSurfaceHover : "transparent")
        border.width: nav.activeFocus ? 2 : 0
        border.color: Theme.accentText
        activeFocusOnTab: true
        Accessible.role: Accessible.Button
        Accessible.name: nav.label + (nav.badge.length > 0 ? " (" + nav.badge + ")" : "")
        Accessible.onPressAction: nav.clicked()
        Keys.onReturnPressed: event => { nav.clicked(); event.accepted = true }
        Keys.onEnterPressed: event => { nav.clicked(); event.accepted = true }
        Keys.onSpacePressed: event => {
            if (!event.isAutoRepeat) nav.clicked()
            event.accepted = true
        }
        Behavior on color { ColorAnimation { duration: 110 } }

        Rectangle {
            anchors.left: parent.left
            anchors.verticalCenter: parent.verticalCenter
            anchors.leftMargin: 1
            width: 3
            height: 18
            radius: 2
            color: Theme.accent
            visible: nav.active
        }

        // Eingeklappter Zustand: zentriertes Icon
        Icon {
            visible: sidebar.collapsed
            anchors.centerIn: parent
            name: nav.iconName
            size: 17
            color: nav.iconTint
        }

        // Voller Zustand: Icon + Label + Badge
        RowLayout {
            visible: !sidebar.collapsed
            anchors.fill: parent
            anchors.leftMargin: 12
            anchors.rightMargin: 10
            spacing: 10

            Icon {
                name: nav.iconName
                size: 16
                color: nav.iconTint
            }
            Label {
                Layout.fillWidth: true
                text: nav.label
                textFormat: Text.PlainText
                elide: Text.ElideRight
                font.pixelSize: 13
                font.weight: nav.active ? Font.DemiBold : Font.Normal
                color: nav.active ? Theme.textPrimary : Theme.textSecondary
            }
            Rectangle {
                visible: nav.badge.length > 0
                color: nav.active ? Theme.accentSubtle : Theme.bgSurfaceElevated
                radius: Theme.radiusPill
                Layout.preferredHeight: 20
                Layout.preferredWidth: Math.max(22, badgeLbl.implicitWidth + 12)

                Label {
                    id: badgeLbl
                    anchors.centerIn: parent
                    text: nav.badge
                    textFormat: Text.PlainText
                    font.pixelSize: 11
                    font.weight: Font.Medium
                    color: nav.active ? Theme.accentText : Theme.textMuted
                }
            }
        }

        MouseArea {
            id: navMouse
            anchors.fill: parent
            hoverEnabled: true
            cursorShape: Qt.PointingHandCursor
            onClicked: {
                nav.forceActiveFocus()
                nav.clicked()
            }
        }

        ToolTip.visible: sidebar.collapsed && navMouse.containsMouse
        ToolTip.delay: 200
        ToolTip.text: nav.badge.length > 0 ? (nav.label + " (" + nav.badge + ")") : nav.label
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.leftMargin: sidebar.collapsed ? 10 : 12
        anchors.rightMargin: sidebar.collapsed ? 11 : 13
        anchors.topMargin: 14
        anchors.bottomMargin: 10
        spacing: 4

        // Branding
        RowLayout {
            Layout.fillWidth: true
            Layout.leftMargin: sidebar.collapsed ? 0 : 4
            Layout.bottomMargin: 10
            spacing: 10

            Item {
                id: brandBtn
                Layout.alignment: sidebar.collapsed ? Qt.AlignHCenter : Qt.AlignVCenter
                Layout.fillWidth: false
                Layout.preferredWidth: 34
                Layout.preferredHeight: 34
                activeFocusOnTab: true
                Accessible.role: Accessible.Button
                Accessible.name: "Filmspind"
                Accessible.onPressAction: sidebar.sectionSelected("all")
                Keys.onReturnPressed: event => { sidebar.sectionSelected("all"); event.accepted = true }
                Keys.onEnterPressed: event => { sidebar.sectionSelected("all"); event.accepted = true }
                Keys.onSpacePressed: event => {
                    if (!event.isAutoRepeat) sidebar.sectionSelected("all")
                    event.accepted = true
                }

                Image {
                    anchors.fill: parent
                    source: "qrc:/filmspind/icon.png"
                    sourceSize: Qt.size(96, 96)
                    fillMode: Image.PreserveAspectFit
                    smooth: true
                    mipmap: true
                }
                Rectangle {
                    anchors.fill: parent
                    radius: Theme.radiusSm
                    color: "transparent"
                    border.width: brandBtn.activeFocus ? 2 : 0
                    border.color: Theme.accentText
                }
                ToolTip.visible: sidebar.collapsed && brandMouse.containsMouse
                ToolTip.delay: 200
                ToolTip.text: "Filmspind v" + sidebar.lib.appVersion
                MouseArea {
                    id: brandMouse
                    anchors.fill: parent
                    hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor
                    onClicked: {
                        brandBtn.forceActiveFocus()
                        sidebar.sectionSelected("all")
                    }
                }
            }

            ColumnLayout {
                visible: !sidebar.collapsed
                Layout.fillWidth: true
                spacing: 0

                RowLayout {
                    spacing: 6
                    Label {
                        text: "Filmspind"
                        font.pixelSize: 16
                        font.weight: Font.Bold
                        color: Theme.textPrimary
                    }
                    Rectangle {
                        color: Theme.accentSubtle
                        border.color: Theme.borderDefault
                        border.width: 1
                        radius: Theme.radiusPill
                        Layout.preferredHeight: 18
                        Layout.preferredWidth: verLbl.implicitWidth + 10
                        Label {
                            id: verLbl
                            anchors.centerIn: parent
                            text: "v" + sidebar.lib.appVersion
                            font.pixelSize: 10
                            font.weight: Font.DemiBold
                            color: Theme.accentText
                        }
                    }
                }
                Label {
                    text: L10n.localArchive
                    font.pixelSize: 11
                    color: Theme.textMuted
                }
            }
        }

        // Primär-CTA: Ordner importieren
        AppButton {
            Layout.fillWidth: true
            Layout.bottomMargin: 4
            variant: "primary"
            size: "lg"
            iconName: "plus"
            text: sidebar.collapsed ? "" : (sidebar.lib.busy ? L10n.importing : L10n.importFolder)
            enabled: !sidebar.lib.busy
            tooltip: sidebar.collapsed ? L10n.importFolderTip : ""
            onClicked: sidebar.importRequested()
        }

        // Sekundär-CTA: YouTube-Downloads
        AppButton {
            objectName: "downloadsButton"
            Layout.fillWidth: true
            Layout.bottomMargin: 10
            variant: sidebar.activeDownloads > 0 ? "accentSubtle" : "secondary"
            size: "md"
            iconName: "download"
            text: sidebar.collapsed ? ""
                : (sidebar.activeDownloads > 0
                    ? L10n.downloadsWithCount.replace("%1", String(sidebar.activeDownloads))
                    : L10n.videoDownload)
            tooltip: sidebar.collapsed
                ? (sidebar.activeDownloads > 0
                    ? L10n.downloadsActiveTip.replace("%1", String(sidebar.activeDownloads))
                    : L10n.videoDownloadTipShort)
                : L10n.videoDownloadTip
            onClicked: sidebar.downloadsRequested()
        }

        // Sektion: Mediathek
        Label {
            visible: !sidebar.collapsed
            Layout.leftMargin: 10
            Layout.topMargin: 2
            Layout.bottomMargin: 2
            text: L10n.librarySection
            font.pixelSize: 10
            font.weight: Font.Bold
            font.letterSpacing: 0.9
            color: Theme.textMuted
        }

        NavItem {
            iconName: "library"
            label: L10n.allVideos
            badge: String(sidebar.lib.totalCount)
            active: sidebar.activeSection === "all"
            onClicked: sidebar.sectionSelected("all")
        }
        NavItem {
            iconName: "eyeOff"
            label: L10n.unwatched
            badge: sidebar.lib.unwatchedCount > 0 ? String(sidebar.lib.unwatchedCount) : ""
            active: sidebar.activeSection === "unwatched"
            onClicked: sidebar.sectionSelected("unwatched")
        }
        NavItem {
            iconName: "topRated"
            label: L10n.topRated
            badge: sidebar.lib.topRatedCount > 0 ? String(sidebar.lib.topRatedCount) : ""
            active: sidebar.activeSection === "topRated"
            iconTint: active ? Theme.warning : Theme.textSecondary
            onClicked: sidebar.sectionSelected("topRated")
        }
        NavItem {
            objectName: "checkFilesButton"
            iconName: "rotateCcw"
            label: L10n.checkFiles
            itemHeight: 33
            onClicked: sidebar.checkFilesRequested()
        }

        // Sektion: Playlists
        RowLayout {
            visible: !sidebar.collapsed
            Layout.fillWidth: true
            Layout.leftMargin: 10
            Layout.rightMargin: 2
            Layout.topMargin: 12
            Layout.bottomMargin: 2

            Label {
                Layout.fillWidth: true
                text: L10n.playlistsSection
                font.pixelSize: 10
                font.weight: Font.Bold
                font.letterSpacing: 0.9
                color: Theme.textMuted
            }

            Rectangle {
                id: newPlBtn
                Layout.preferredWidth: 22
                Layout.preferredHeight: 22
                radius: Theme.radiusSm
                color: (newPlMouse.containsMouse || newPlBtn.activeFocus) ? Theme.bgSurfaceHover : "transparent"
                border.width: newPlBtn.activeFocus ? 1 : 0
                border.color: Theme.accentText
                activeFocusOnTab: true
                Accessible.role: Accessible.Button
                Accessible.name: L10n.newPlaylist
                Accessible.onPressAction: sidebar.newPlaylistRequested()
                Keys.onReturnPressed: event => { sidebar.newPlaylistRequested(); event.accepted = true }
                Keys.onEnterPressed: event => { sidebar.newPlaylistRequested(); event.accepted = true }
                Keys.onSpacePressed: event => {
                    if (!event.isAutoRepeat) sidebar.newPlaylistRequested()
                    event.accepted = true
                }

                Icon {
                    anchors.centerIn: parent
                    name: "plus"
                    size: 13
                    color: (newPlMouse.containsMouse || newPlBtn.activeFocus) ? Theme.textPrimary : Theme.textMuted
                }
                MouseArea {
                    id: newPlMouse
                    anchors.fill: parent
                    hoverEnabled: true
                    cursorShape: Qt.PointingHandCursor
                    onClicked: {
                        newPlBtn.forceActiveFocus()
                        sidebar.newPlaylistRequested()
                    }
                }
                ToolTip.visible: newPlMouse.containsMouse
                ToolTip.delay: 250
                ToolTip.text: L10n.newPlaylist
            }
        }

        Rectangle {
            visible: sidebar.collapsed
            Layout.fillWidth: true
            Layout.preferredHeight: 1
            Layout.topMargin: 6
            Layout.bottomMargin: 4
            color: Theme.borderSubtle
        }

        Item {
            Layout.fillWidth: true
            Layout.fillHeight: true

            ListView {
                id: plList
                anchors.fill: parent
                clip: true
                spacing: 2
                model: sidebar.lib.playlists
                ScrollBar.vertical: AppScrollBar { id: plScroll }

                delegate: Rectangle {
                    id: plRow
                    required property var modelData
                    readonly property int plId: Number(modelData.id)
                    readonly property string plName: String(modelData.name || "")
                    readonly property int plCount: Number(modelData.n || 0)
                    readonly property bool isActive: sidebar.activeSection === "playlist" &&
                                                     sidebar.activePlaylistId === plId
                    readonly property bool isHovered: plMouse.containsMouse || editMouse.containsMouse ||
                                                      delMouse.containsMouse || plRow.activeFocus ||
                                                      editBtn.activeFocus || delBtn.activeFocus

                    width: Math.max(0, plList.width - (plScroll.visible ? 10 : 0))
                    height: 34
                    radius: Theme.radiusSm
                    color: isActive ? Theme.bgSurfaceActive : (isHovered ? Theme.bgSurfaceHover : "transparent")
                    border.width: plRow.activeFocus ? 2 : 0
                    border.color: Theme.accentText
                    activeFocusOnTab: true
                    Accessible.role: Accessible.Button
                    Accessible.name: plRow.plName + " (" + plRow.plCount + ")"
                    Accessible.onPressAction: sidebar.playlistSelected(plRow.plId, plRow.plName)
                    Keys.onReturnPressed: event => {
                        sidebar.playlistSelected(plRow.plId, plRow.plName)
                        event.accepted = true
                    }
                    Keys.onEnterPressed: event => {
                        sidebar.playlistSelected(plRow.plId, plRow.plName)
                        event.accepted = true
                    }
                    Keys.onSpacePressed: event => {
                        if (!event.isAutoRepeat) sidebar.playlistSelected(plRow.plId, plRow.plName)
                        event.accepted = true
                    }
                    Behavior on color { ColorAnimation { duration: 100 } }

                    Rectangle {
                        anchors.left: parent.left
                        anchors.verticalCenter: parent.verticalCenter
                        anchors.leftMargin: 1
                        width: 3
                        height: 16
                        radius: 2
                        color: Theme.accent
                        visible: plRow.isActive
                    }

                    MouseArea {
                        id: plMouse
                        anchors.fill: parent
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        onClicked: {
                            plRow.forceActiveFocus()
                            sidebar.playlistSelected(plRow.plId, plRow.plName)
                        }
                    }

                    Icon {
                        visible: sidebar.collapsed
                        anchors.centerIn: parent
                        name: "playlist"
                        size: 16
                        color: plRow.isActive ? Theme.accentText : Theme.textSecondary
                    }

                    RowLayout {
                        visible: !sidebar.collapsed
                        anchors.fill: parent
                        anchors.leftMargin: 12
                        anchors.rightMargin: 8
                        spacing: 8

                        Icon {
                            name: "playlist"
                            size: 15
                            color: plRow.isActive ? Theme.accentText : Theme.textSecondary
                        }
                        Label {
                            Layout.fillWidth: true
                            text: plRow.plName
                            textFormat: Text.PlainText
                            elide: Text.ElideRight
                            font.pixelSize: 13
                            font.weight: plRow.isActive ? Font.DemiBold : Font.Normal
                            color: plRow.isActive ? Theme.textPrimary : Theme.textSecondary
                        }

                        // Zähler weicht bei Hover sanft den Aktions-Icons
                        Rectangle {
                            visible: !plRow.isHovered && plRow.plCount > 0
                            color: plRow.isActive ? Theme.accentSubtle : Theme.bgSurfaceElevated
                            radius: Theme.radiusPill
                            Layout.preferredHeight: 19
                            Layout.preferredWidth: Math.max(21, plCntLbl.implicitWidth + 10)
                            Label {
                                id: plCntLbl
                                anchors.centerIn: parent
                                text: String(plRow.plCount)
                                font.pixelSize: 10
                                font.weight: Font.Medium
                                color: plRow.isActive ? Theme.accentText : Theme.textMuted
                            }
                        }

                        Rectangle {
                            id: editBtn
                            visible: plRow.isHovered
                            Layout.preferredWidth: 22
                            Layout.preferredHeight: 22
                            radius: 4
                            color: (editMouse.containsMouse || editBtn.activeFocus)
                                   ? Theme.bgSurfaceElevated : "transparent"
                            border.width: editBtn.activeFocus ? 1 : 0
                            border.color: Theme.accentText
                            activeFocusOnTab: true
                            Accessible.role: Accessible.Button
                            Accessible.name: L10n.rename + ": " + plRow.plName
                            Accessible.onPressAction: sidebar.renamePlaylistRequested(plRow.plId, plRow.plName)
                            Keys.onReturnPressed: event => {
                                sidebar.renamePlaylistRequested(plRow.plId, plRow.plName)
                                event.accepted = true
                            }
                            Keys.onEnterPressed: event => {
                                sidebar.renamePlaylistRequested(plRow.plId, plRow.plName)
                                event.accepted = true
                            }
                            Keys.onSpacePressed: event => {
                                if (!event.isAutoRepeat)
                                    sidebar.renamePlaylistRequested(plRow.plId, plRow.plName)
                                event.accepted = true
                            }
                            Icon {
                                anchors.centerIn: parent
                                name: "edit"
                                size: 12
                                color: Theme.textSecondary
                            }
                            MouseArea {
                                id: editMouse
                                anchors.fill: parent
                                hoverEnabled: true
                                cursorShape: Qt.PointingHandCursor
                                onClicked: {
                                    editBtn.forceActiveFocus()
                                    sidebar.renamePlaylistRequested(plRow.plId, plRow.plName)
                                }
                            }
                            ToolTip.visible: editMouse.containsMouse
                            ToolTip.delay: 250
                            ToolTip.text: L10n.rename
                        }

                        Rectangle {
                            id: delBtn
                            visible: plRow.isHovered
                            Layout.preferredWidth: 22
                            Layout.preferredHeight: 22
                            radius: 4
                            color: (delMouse.containsMouse || delBtn.activeFocus)
                                   ? Theme.dangerSubtle : "transparent"
                            border.width: delBtn.activeFocus ? 1 : 0
                            border.color: Theme.accentText
                            activeFocusOnTab: true
                            Accessible.role: Accessible.Button
                            Accessible.name: L10n.deleteLabel + ": " + plRow.plName
                            Accessible.onPressAction: sidebar.deletePlaylistRequested(plRow.plId, plRow.plName)
                            Keys.onReturnPressed: event => {
                                sidebar.deletePlaylistRequested(plRow.plId, plRow.plName)
                                event.accepted = true
                            }
                            Keys.onEnterPressed: event => {
                                sidebar.deletePlaylistRequested(plRow.plId, plRow.plName)
                                event.accepted = true
                            }
                            Keys.onSpacePressed: event => {
                                if (!event.isAutoRepeat)
                                    sidebar.deletePlaylistRequested(plRow.plId, plRow.plName)
                                event.accepted = true
                            }
                            Icon {
                                anchors.centerIn: parent
                                name: "trash"
                                size: 12
                                color: (delMouse.containsMouse || delBtn.activeFocus)
                                       ? Theme.danger : Theme.textSecondary
                            }
                            MouseArea {
                                id: delMouse
                                anchors.fill: parent
                                hoverEnabled: true
                                cursorShape: Qt.PointingHandCursor
                                onClicked: {
                                    delBtn.forceActiveFocus()
                                    sidebar.deletePlaylistRequested(plRow.plId, plRow.plName)
                                }
                            }
                            ToolTip.visible: delMouse.containsMouse
                            ToolTip.delay: 250
                            ToolTip.text: L10n.deleteLabel
                        }
                    }

                    ToolTip {
                        id: plRowTip
                        visible: sidebar.collapsed && plMouse.containsMouse
                        delay: 200
                        text: plRow.plName + " (" + plRow.plCount + ")"
                        padding: 6
                        leftPadding: 9
                        rightPadding: 9
                        contentItem: Text {
                            text: plRowTip.text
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

            Label {
                anchors.left: parent.left
                anchors.top: parent.top
                anchors.leftMargin: 12
                anchors.topMargin: 6
                visible: !sidebar.collapsed && sidebar.lib.playlists.length === 0
                text: L10n.noPlaylists
                font.pixelSize: 12
                color: Theme.textMuted
            }
        }

        // Trennlinie unten
        Rectangle {
            Layout.fillWidth: true
            Layout.preferredHeight: 1
            Layout.topMargin: 4
            Layout.bottomMargin: 4
            color: Theme.borderSubtle
        }

        NavItem {
            iconName: "tag"
            label: L10n.manageTags
            badge: sidebar.lib.tags.length > 0 ? String(sidebar.lib.tags.length) : ""
            itemHeight: 33
            onClicked: sidebar.tagsRequested()
        }
        NavItem {
            iconName: "stats"
            label: L10n.stats
            itemHeight: 33
            onClicked: sidebar.statsRequested()
        }
        NavItem {
            iconName: "settings"
            label: L10n.settings
            itemHeight: 33
            onClicked: sidebar.settingsRequested()
        }
        NavItem {
            iconName: "keyboard"
            label: L10n.shortcuts
            itemHeight: 33
            onClicked: sidebar.shortcutsRequested()
        }
        NavItem {
            objectName: "aboutButton"
            iconName: "info"
            label: L10n.about
            itemHeight: 33
            onClicked: sidebar.aboutRequested()
        }
    }
}
