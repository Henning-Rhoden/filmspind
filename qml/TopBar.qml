pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Filmspind

Rectangle {
    id: topBar

    property string heading: L10n.allVideos
    property int itemCount: 0
    property bool playlistActive: false
    property bool filterOpen: false
    property int activeFilterCount: 0
    property string viewMode: "grid"
    property bool sidebarCollapsed: false

    readonly property string searchText: queryInput.text
    readonly property int sortIndex: Math.max(0, sortBox.currentIndex)
    readonly property bool searchFocused: queryInput.activeFocus
    readonly property bool compactBar: width < 760

    signal searchCommitted(string text, int sort)
    signal toggleFilter()
    signal toggleSidebar()
    signal viewModeSelected(string mode)
    signal exportRequested()

    objectName: "topBar"
    color: Theme.bgTopBar
    implicitHeight: Theme.topBarHeight

    Rectangle {
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        height: 1
        color: Theme.borderSubtle
    }

    function focusSearch(): void {
        queryInput.forceActiveFocus()
        queryInput.selectAll()
    }

    function blurSearch(): void {
        queryInput.focus = false
    }

    function clearSearch(): void {
        if (queryInput.text !== "") {
            queryInput.text = ""
            debounce.stop()
            searchCommitted("", sortIndex)
        } else {
            debounce.stop()
        }
    }

    Timer {
        id: debounce
        interval: 180
        onTriggered: topBar.searchCommitted(queryInput.text, topBar.sortIndex)
    }

    RowLayout {
        anchors.fill: parent
        anchors.leftMargin: topBar.compactBar ? 10 : 14
        anchors.rightMargin: topBar.compactBar ? 12 : 20
        spacing: topBar.compactBar ? 6 : 10

        // Sidebar ein-/ausklappen
        AppButton {
            iconName: "panelLeft"
            variant: "ghost"
            size: "md"
            tooltip: topBar.sidebarCollapsed ? L10n.sidebarShow : L10n.sidebarHide
            onClicked: topBar.toggleSidebar()
        }

        // Ansichts-Titel + Zähler
        RowLayout {
            Layout.maximumWidth: topBar.compactBar ? 142 : 230
            spacing: topBar.compactBar ? 6 : 8

            Label {
                Layout.maximumWidth: topBar.compactBar ? 102 : 182
                text: topBar.heading
                textFormat: Text.PlainText
                elide: Text.ElideRight
                font.pixelSize: topBar.compactBar ? 15 : 17
                font.weight: Font.Bold
                color: Theme.textPrimary
            }

            Rectangle {
                color: Theme.bgSurfaceElevated
                border.color: Theme.borderSubtle
                border.width: 1
                radius: Theme.radiusPill
                Layout.preferredHeight: 22
                Layout.preferredWidth: Math.max(24, countLbl.implicitWidth + 12)

                Label {
                    id: countLbl
                    anchors.centerIn: parent
                    text: String(topBar.itemCount)
                    font.pixelSize: 11
                    font.weight: Font.DemiBold
                    color: Theme.textSecondary
                }
            }
        }

        Item { visible: !topBar.compactBar; Layout.fillWidth: true; Layout.maximumWidth: 24 }

        // Modernes Suchfeld
        Rectangle {
            id: searchBox
            Layout.fillWidth: true
            Layout.minimumWidth: topBar.compactBar ? 108 : 180
            Layout.maximumWidth: 460
            Layout.preferredHeight: 36
            radius: Theme.radiusMd
            color: Theme.bgInput
            border.width: 1
            border.color: queryInput.activeFocus ? Theme.borderAccent
                        : (boxHover.hovered ? Theme.borderStrong : Theme.borderDefault)
            Behavior on border.color { ColorAnimation { duration: 120 } }

            HoverHandler {
                id: boxHover
            }

            MouseArea {
                anchors.fill: parent
                cursorShape: Qt.IBeamCursor
                onClicked: queryInput.forceActiveFocus()
            }

            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 11
                anchors.rightMargin: 8
                spacing: 8

                Icon {
                    name: "search"
                    size: 15
                    color: queryInput.activeFocus ? Theme.accentText : Theme.textMuted
                }

                Item {
                    Layout.fillWidth: true
                    Layout.fillHeight: true

                    Label {
                        anchors.verticalCenter: parent.verticalCenter
                        anchors.left: parent.left
                        anchors.right: parent.right
                        visible: queryInput.text.length === 0 && !queryInput.preeditText
                        text: L10n.searchPlaceholder
                        elide: Text.ElideRight
                        font.pixelSize: 13
                        color: Theme.textMuted
                    }

                    TextInput {
                        id: queryInput
                        anchors.fill: parent
                        verticalAlignment: TextInput.AlignVCenter
                        color: Theme.textPrimary
                        selectionColor: Theme.accentSubtle
                        selectedTextColor: Theme.textPrimary
                        font.pixelSize: 13
                        clip: true
                        selectByMouse: true
                        onTextChanged: debounce.restart()
                        onAccepted: {
                            debounce.stop()
                            topBar.searchCommitted(text, topBar.sortIndex)
                        }
                        Keys.onEscapePressed: {
                            if (text.length > 0) {
                                topBar.clearSearch()
                            } else {
                                topBar.blurSearch()
                            }
                        }
                    }
                }

                Rectangle {
                    visible: queryInput.text.length === 0 && !queryInput.activeFocus && searchBox.width >= 210
                    color: Theme.bgSurfaceElevated
                    border.color: Theme.borderDefault
                    border.width: 1
                    radius: 5
                    Layout.preferredHeight: 20
                    Layout.preferredWidth: kbdLbl.implicitWidth + 10

                    Label {
                        id: kbdLbl
                        anchors.centerIn: parent
                        text: "Ctrl+F"
                        font.pixelSize: 10
                        font.weight: Font.Medium
                        color: Theme.textMuted
                    }
                }

                Rectangle {
                    visible: queryInput.text.length > 0
                    Layout.preferredWidth: 22
                    Layout.preferredHeight: 22
                    radius: Theme.radiusPill
                    color: clearMouse.containsMouse ? Theme.bgSurfaceElevated : "transparent"

                    Icon {
                        anchors.centerIn: parent
                        name: "close"
                        size: 13
                        color: Theme.textSecondary
                    }
                    MouseArea {
                        id: clearMouse
                        anchors.fill: parent
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        onClicked: topBar.clearSearch()
                    }
                }
            }
        }

        Item { visible: !topBar.compactBar; Layout.fillWidth: true; Layout.maximumWidth: 32 }

        // Filter-Toggle-Button
        Rectangle {
            id: filterBtn
            objectName: "filterToggle"
            readonly property bool highlighted: topBar.filterOpen || topBar.activeFilterCount > 0
            readonly property bool showLabel: topBar.width >= 690
            Layout.preferredHeight: 36
            Layout.preferredWidth: filterBtnRow.implicitWidth + (showLabel ? 20 : 18)
            radius: Theme.radiusSm
            color: highlighted ? Theme.accentSubtle
                 : (filterMouse.containsMouse ? Theme.bgSurfaceHover : Theme.bgSurface)
            border.width: 1
            border.color: highlighted ? Theme.borderAccent
                        : (filterMouse.containsMouse ? Theme.borderStrong : Theme.borderDefault)
            Behavior on color { ColorAnimation { duration: 110 } }

            RowLayout {
                id: filterBtnRow
                anchors.centerIn: parent
                spacing: 6

                Icon {
                    name: "filter"
                    size: 14
                    color: filterBtn.highlighted ? Theme.accentText : Theme.textSecondary
                }
                Label {
                    visible: filterBtn.showLabel
                    text: L10n.filter
                    font.pixelSize: 13
                    font.weight: Font.Medium
                    color: filterBtn.highlighted ? Theme.accentText : Theme.textPrimary
                }
                Rectangle {
                    visible: topBar.activeFilterCount > 0
                    Layout.preferredWidth: 18
                    Layout.preferredHeight: 18
                    radius: Theme.radiusPill
                    color: Theme.accent
                    Label {
                        anchors.centerIn: parent
                        text: String(topBar.activeFilterCount)
                        font.pixelSize: 10
                        font.weight: Font.Bold
                        color: "#ffffff"
                    }
                }
            }

            MouseArea {
                id: filterMouse
                anchors.fill: parent
                hoverEnabled: true
                cursorShape: Qt.PointingHandCursor
                onClicked: topBar.toggleFilter()
            }
            ToolTip.visible: !filterBtn.showLabel && filterMouse.containsMouse
            ToolTip.delay: 250
            ToolTip.text: topBar.filterOpen ? L10n.filterHide : L10n.filterShow
        }

        // Gestylte Sortier-ComboBox (Wrapper zeigt Tooltip auch im deaktivierten Zustand)
        Item {
            Layout.preferredHeight: 36
            Layout.preferredWidth: topBar.compactBar ? 124 : 146

            AppComboBox {
                id: sortBox
                anchors.fill: parent
                enabled: !topBar.playlistActive
                opacity: enabled ? 1.0 : 0.45
                leadingIcon: "sort"
                accentWhenSelected: false
                surfaceColor: Theme.bgSurface
                font.pixelSize: 12
                model: L10n.sortLabels
                onActivated: {
                    debounce.stop()
                    topBar.searchCommitted(queryInput.text, topBar.sortIndex)
                }
            }

            HoverHandler {
                id: sortWrapHover
            }
            ToolTip.visible: sortWrapHover.hovered && !sortBox.enabled
            ToolTip.delay: 250
            ToolTip.text: L10n.playlistSortHint
        }

        // Segmented Grid / Liste Umschalter
        Rectangle {
            Layout.preferredHeight: 36
            Layout.preferredWidth: 68
            radius: Theme.radiusSm
            color: Theme.bgInput
            border.width: 1
            border.color: Theme.borderDefault

            Row {
                anchors.fill: parent
                anchors.margins: 3
                spacing: 2

                Rectangle {
                    width: 30
                    height: 28
                    radius: 4
                    color: topBar.viewMode === "grid" ? Theme.bgSurfaceElevated
                         : (gridBtnMouse.containsMouse ? Theme.bgSurface : "transparent")
                    Icon {
                        anchors.centerIn: parent
                        name: "grid"
                        size: 15
                        color: topBar.viewMode === "grid" ? Theme.textPrimary : Theme.textMuted
                    }
                    MouseArea {
                        id: gridBtnMouse
                        anchors.fill: parent
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        onClicked: topBar.viewModeSelected("grid")
                    }
                    ToolTip.visible: gridBtnMouse.containsMouse
                    ToolTip.delay: 300
                    ToolTip.text: L10n.gridViewTip
                }

                Rectangle {
                    width: 30
                    height: 28
                    radius: 4
                    color: topBar.viewMode === "list" ? Theme.bgSurfaceElevated
                         : (listBtnMouse.containsMouse ? Theme.bgSurface : "transparent")
                    Icon {
                        anchors.centerIn: parent
                        name: "list"
                        size: 15
                        color: topBar.viewMode === "list" ? Theme.textPrimary : Theme.textMuted
                    }
                    MouseArea {
                        id: listBtnMouse
                        anchors.fill: parent
                        hoverEnabled: true
                        cursorShape: Qt.PointingHandCursor
                        onClicked: topBar.viewModeSelected("list")
                    }
                    ToolTip.visible: listBtnMouse.containsMouse
                    ToolTip.delay: 300
                    ToolTip.text: L10n.listViewTip
                }
            }
        }

        // Export-Button
        AppButton {
            Layout.preferredWidth: 36
            Layout.preferredHeight: 36
            iconName: "download"
            variant: "secondary"
            tooltip: L10n.exportView
            onClicked: topBar.exportRequested()
        }
    }
}
