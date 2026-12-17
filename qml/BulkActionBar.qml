pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Filmspind

Rectangle {
    id: root

    required property Library lib
    property int activePlaylistId: 0

    readonly property var playlists: lib ? lib.playlists : []
    readonly property bool hasSelection: lib && lib.selectionCount > 0
    readonly property bool canSelectAll: lib && lib.matchedCount > 0 &&
                                         lib.selectionCount < lib.matchedCount
    readonly property bool showLabels: width >= 760

    signal tagRequested()
    signal deleteRequested()
    signal exitRequested()
    signal feedback(string message, string kind)

    function starLabel(stars: int): string {
        return stars === 0 ? L10n.unrated : (String(stars) + " ★")
    }

    function applyWatched(watched: bool): void {
        if (root.lib.bulkSetWatched(watched)) {
            root.feedback(watched ? L10n.markedWatched : L10n.markedUnwatched, "success")
        }
    }

    function applyRating(stars: int): void {
        if (root.lib.bulkRate(stars)) {
            root.feedback(L10n.t("Bewertung aktualisiert", "Rating updated"), "success")
        }
    }

    function addToPlaylist(playlistId: int, playlistName: string): void {
        const added = root.lib.bulkAddToPlaylist(playlistId)
        if (added > 0) {
            root.feedback(
                L10n.t("%1 Videos zu „%2“ hinzugefügt", "%1 videos added to “%2”")
                    .replace("%1", () => String(added))
                    .replace("%2", () => playlistName), "success")
        } else if (added === 0) {
            root.feedback(L10n.alreadyInPlaylist.replace("%1", () => playlistName), "info")
        }
    }

    function removeFromCurrentPlaylist(): void {
        if (root.activePlaylistId <= 0) {
            return
        }
        if (root.lib.bulkRemoveFromPlaylist(root.activePlaylistId)) {
            root.feedback(L10n.removedFromPlaylist, "success")
        }
    }

    objectName: "bulkActionBar"
    implicitHeight: 46
    color: Theme.bgSurface

    component BulkMenuItem: MenuItem {
        id: mi
        property string iconName: ""
        property bool destructive: false

        implicitHeight: visible ? 32 : 0
        leftPadding: 10
        rightPadding: 10
        opacity: enabled ? 1.0 : 0.42

        contentItem: Row {
            spacing: 9
            Icon {
                visible: mi.iconName.length > 0
                anchors.verticalCenter: parent.verticalCenter
                name: mi.iconName
                size: 14
                color: mi.destructive ? Theme.danger
                     : (mi.highlighted ? Theme.textPrimary : Theme.textSecondary)
            }
            Text {
                anchors.verticalCenter: parent.verticalCenter
                width: Math.max(40, mi.width - 46)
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

    component BulkSep: MenuSeparator {
        topPadding: 4
        bottomPadding: 4
        leftPadding: 6
        rightPadding: 6
        implicitHeight: visible ? 9 : 0
        contentItem: Rectangle {
            implicitHeight: 1
            color: Theme.borderSubtle
        }
    }

    Rectangle {
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        height: 1
        color: Theme.borderSubtle
    }

    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: 20
        anchors.rightMargin: 20
        spacing: 8

        Label {
            objectName: "bulkCountLabel"
            Layout.fillWidth: true
            Layout.minimumWidth: 70
            elide: Text.ElideRight
            text: L10n.selectedCount.replace("%1", () => String(root.lib.selectionCount))
            textFormat: Text.PlainText
            font.pixelSize: 12
            font.weight: Font.DemiBold
            color: Theme.accentText
        }

        AppButton {
            objectName: "bulkSelectAllButton"
            text: root.showLabels ? L10n.selectAllShort : ""
            iconName: "checkSquare"
            size: "sm"
            tooltip: L10n.selectAll
            enabled: root.canSelectAll
            onClicked: root.lib.selectAll()
        }

        AppButton {
            objectName: "bulkClearButton"
            text: root.showLabels ? L10n.clearSelectionShort : ""
            iconName: "close"
            size: "sm"
            variant: "ghost"
            tooltip: L10n.clearSelection
            enabled: root.hasSelection
            onClicked: root.lib.clearSelection()
        }

        AppButton {
            id: rateBtn
            objectName: "bulkRateButton"
            text: root.showLabels ? L10n.bulkRate : ""
            iconName: "star"
            size: "sm"
            tooltip: L10n.bulkRate
            enabled: root.hasSelection
            onClicked: rateMenu.popup(rateBtn, 0, rateBtn.height + 4)
        }

        AppButton {
            id: watchedBtn
            objectName: "bulkWatchedButton"
            text: root.showLabels ? L10n.watched : ""
            iconName: "check"
            size: "sm"
            tooltip: L10n.bulkWatched
            enabled: root.hasSelection
            onClicked: watchedMenu.popup(watchedBtn, 0, watchedBtn.height + 4)
        }

        AppButton {
            objectName: "bulkTagButton"
            text: root.showLabels ? L10n.tag : ""
            iconName: "tag"
            size: "sm"
            tooltip: L10n.bulkTag
            enabled: root.hasSelection
            onClicked: root.tagRequested()
        }

        AppButton {
            id: playlistBtn
            objectName: "bulkPlaylistButton"
            text: root.showLabels ? L10n.playlist : ""
            iconName: "playlist"
            size: "sm"
            tooltip: L10n.bulkPlaylist
            enabled: root.hasSelection
            onClicked: playlistMenu.popup(playlistBtn, 0, playlistBtn.height + 4)
        }

        AppButton {
            objectName: "bulkRemoveButton"
            text: root.showLabels ? L10n.bulkRemove : ""
            iconName: "trash"
            size: "sm"
            variant: "danger"
            tooltip: L10n.removeFromLibrary
            enabled: root.hasSelection
            onClicked: root.deleteRequested()
        }

        AppButton {
            objectName: "bulkExitButton"
            iconName: "close"
            size: "sm"
            variant: "ghost"
            tooltip: L10n.exitSelectionMode
            onClicked: root.exitRequested()
        }
    }

    Menu {
        id: rateMenu
        objectName: "bulkRateMenu"
        padding: 5
        width: 190

        background: Rectangle {
            radius: Theme.radiusMd
            color: Theme.bgPopup
            border.width: 1
            border.color: Theme.borderStrong
        }

        BulkMenuItem {
            iconName: "star"
            text: root.starLabel(0)
            onTriggered: root.applyRating(0)
        }
        BulkMenuItem {
            iconName: "star"
            text: root.starLabel(1)
            onTriggered: root.applyRating(1)
        }
        BulkMenuItem {
            iconName: "star"
            text: root.starLabel(2)
            onTriggered: root.applyRating(2)
        }
        BulkMenuItem {
            iconName: "star"
            text: root.starLabel(3)
            onTriggered: root.applyRating(3)
        }
        BulkMenuItem {
            iconName: "star"
            text: root.starLabel(4)
            onTriggered: root.applyRating(4)
        }
        BulkMenuItem {
            iconName: "star"
            text: root.starLabel(5)
            onTriggered: root.applyRating(5)
        }
    }

    Menu {
        id: watchedMenu
        objectName: "bulkWatchedMenu"
        padding: 5
        width: 230

        background: Rectangle {
            radius: Theme.radiusMd
            color: Theme.bgPopup
            border.width: 1
            border.color: Theme.borderStrong
        }

        BulkMenuItem {
            iconName: "check"
            text: L10n.markWatched
            onTriggered: root.applyWatched(true)
        }
        BulkMenuItem {
            iconName: "close"
            text: L10n.markUnwatched
            onTriggered: root.applyWatched(false)
        }
    }

    Menu {
        id: playlistMenu
        objectName: "bulkPlaylistMenu"
        padding: 5
        width: 240

        background: Rectangle {
            radius: Theme.radiusMd
            color: Theme.bgPopup
            border.width: 1
            border.color: Theme.borderStrong
        }

        BulkMenuItem {
            visible: root.playlists.length === 0
            enabled: false
            text: L10n.noPlaylistsExist
        }

        Instantiator {
            model: root.playlists
            delegate: BulkMenuItem {
                id: plEntry
                required property var modelData
                readonly property int pid: Number(modelData.id)
                readonly property string pname: String(modelData.name || "")
                iconName: "playlistAdd"
                text: L10n.t("Zu „%1“ hinzufügen", "Add to “%1”").replace("%1", () => plEntry.pname)
                onTriggered: root.addToPlaylist(plEntry.pid, plEntry.pname)
            }
            onObjectAdded: (index, object) => playlistMenu.insertItem(index + 1, object)
            onObjectRemoved: (index, object) => playlistMenu.removeItem(object)
        }

        BulkSep {
            visible: root.activePlaylistId > 0
        }
        BulkMenuItem {
            visible: root.activePlaylistId > 0
            iconName: "trash"
            destructive: true
            text: L10n.removeFromCurrentPlaylist
            onTriggered: root.removeFromCurrentPlaylist()
        }
    }
}
