pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import Filmspind

Menu {
    id: rootMenu

    required property Library lib
    property var video: ({})
    property int rowIndex: -1
    property int totalVisible: 0
    property int playlistId: 0
    property bool filtered: false

    signal detailsRequested()
    signal deleteRequested()
    signal feedback(string message, string kind)

    readonly property var playlists: lib ? lib.playlists : []
    readonly property bool isWatched: Boolean(Number(video.watched || 0))
    readonly property int videoId: Number(video.id || 0)

    padding: 5
    width: 244

    background: Rectangle {
        radius: Theme.radiusMd
        color: Theme.bgPopup
        border.width: 1
        border.color: Theme.borderStrong
    }

    component StyledItem: MenuItem {
        id: mi
        property string iconName: ""
        property bool destructive: false
        readonly property string effectiveIcon: iconName.length > 0
            ? iconName
            : (subMenu !== null ? "playlistAdd" : "")

        implicitHeight: visible ? 32 : 0
        leftPadding: 10
        rightPadding: 10
        opacity: enabled ? 1.0 : 0.42

        arrow: Icon {
            x: mi.width - width - 8
            y: (mi.height - height) / 2
            visible: mi.subMenu !== null
            name: "chevronRight"
            size: 13
            color: Theme.textMuted
        }

        contentItem: Row {
            spacing: 9
            Icon {
                visible: mi.effectiveIcon.length > 0
                anchors.verticalCenter: parent.verticalCenter
                name: mi.effectiveIcon
                size: 14
                color: mi.destructive ? Theme.danger
                     : (mi.highlighted ? Theme.textPrimary : Theme.textSecondary)
            }
            Text {
                anchors.verticalCenter: parent.verticalCenter
                width: Math.max(40, mi.width - (mi.subMenu !== null ? 64 : 52))
                text: mi.text
                textFormat: Text.PlainText
                elide: Text.ElideRight
                font.pixelSize: 12
                font.weight: Font.Medium
                color: mi.destructive ? Theme.danger : Theme.textPrimary
                verticalAlignment: Text.AlignVCenter
            }
        }

        background: Rectangle {
            radius: 5
            color: !mi.highlighted ? "transparent"
                 : (mi.destructive ? Theme.dangerSubtle : Theme.bgSurfaceHover)
        }
    }

    component StyledSep: MenuSeparator {
        topPadding: 4
        bottomPadding: 4
        leftPadding: 6
        rightPadding: 6
        contentItem: Rectangle {
            implicitHeight: 1
            color: Theme.borderSubtle
        }
    }

    StyledItem {
        iconName: "play"
        text: L10n.openWithSystemPlayer
        onTriggered: rootMenu.lib.play(rootMenu.videoId, String(rootMenu.video.path || ""))
    }
    StyledItem {
        iconName: "folderOpen"
        text: L10n.showInFileManager
        onTriggered: rootMenu.lib.revealInFileManager(String(rootMenu.video.path || ""))
    }
    StyledItem {
        iconName: "copy"
        text: L10n.copyPath
        onTriggered: {
            rootMenu.lib.copyToClipboard(String(rootMenu.video.path || ""))
            rootMenu.feedback(L10n.pathCopied, "info")
        }
    }

    StyledSep {}

    StyledItem {
        iconName: rootMenu.isWatched ? "eyeOff" : "check"
        text: rootMenu.isWatched ? L10n.markUnwatched : L10n.markWatched
        onTriggered: {
            const next = !rootMenu.isWatched
            if (rootMenu.lib.setWatched(rootMenu.videoId, next)) {
                rootMenu.feedback(next ? L10n.markedWatched : L10n.markedUnwatched, "success")
            }
        }
    }
    StyledItem {
        iconName: "info"
        text: L10n.openDetails
        onTriggered: rootMenu.detailsRequested()
    }

    StyledSep {}

    Menu {
        id: addMenu
        title: L10n.addToPlaylist
        padding: 5
        width: 210

        background: Rectangle {
            radius: Theme.radiusMd
            color: Theme.bgPopup
            border.width: 1
            border.color: Theme.borderStrong
        }

        delegate: StyledItem {
            iconName: "playlist"
        }

        StyledItem {
            visible: rootMenu.playlists.length === 0
            height: visible ? 30 : 0
            enabled: false
            text: L10n.noPlaylistsExist
        }

        Instantiator {
            model: rootMenu.playlists
            delegate: StyledItem {
                id: plEntry
                required property var modelData
                readonly property int pid: Number(modelData.id)
                readonly property string pname: String(modelData.name || "")
                iconName: "playlist"
                text: pname
                onTriggered: {
                    const res = rootMenu.lib.addToPlaylist(plEntry.pid, rootMenu.videoId)
                    if (res === Library.PlaylistAdded) {
                        rootMenu.feedback(L10n.addedToPlaylist.replace("%1", plEntry.pname), "success")
                    } else if (res === Library.PlaylistAlreadyExists) {
                        rootMenu.feedback(L10n.alreadyInPlaylist.replace("%1", plEntry.pname), "info")
                    }
                }
            }
            onObjectAdded: (index, object) => addMenu.insertItem(index + 1, object)
            onObjectRemoved: (index, object) => addMenu.removeItem(object)
        }
    }

    delegate: StyledItem {}

    StyledItem {
        iconName: "close"
        text: L10n.removeFromPlaylist
        enabled: rootMenu.playlistId > 0
        onTriggered: {
            if (rootMenu.lib.removeFromPlaylist(rootMenu.playlistId, rootMenu.videoId)) {
                rootMenu.feedback(L10n.removedFromPlaylist, "info")
            }
        }
    }
    StyledItem {
        iconName: "arrowUp"
        text: L10n.movePlaylistUp
        enabled: rootMenu.playlistId > 0 && !rootMenu.filtered && rootMenu.rowIndex > 0
        onTriggered: rootMenu.lib.move(rootMenu.playlistId, rootMenu.videoId, -1)
    }
    StyledItem {
        iconName: "arrowDown"
        text: L10n.movePlaylistDown
        enabled: rootMenu.playlistId > 0 && !rootMenu.filtered && rootMenu.rowIndex >= 0 && rootMenu.rowIndex < rootMenu.totalVisible - 1
        onTriggered: rootMenu.lib.move(rootMenu.playlistId, rootMenu.videoId, 1)
    }

    StyledSep {}

    StyledItem {
        iconName: "trash"
        destructive: true
        text: L10n.removeFromLibraryEllipsis
        onTriggered: rootMenu.deleteRequested()
    }
}
