pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Filmspind

ColumnLayout {
    id: root

    property string viewMode: "grid"
    property string cardDensity: "normal"
    property bool sidebarCollapsed: false
    property string uiLanguage: "de"

    signal viewModeSelected(string mode)
    signal cardDensitySelected(string density)
    signal sidebarCollapsedSelected(bool collapsed)
    signal uiLanguageSelected(string language)

    spacing: 8

    component SegOption: Rectangle {
        id: seg
        property string label: ""
        property string iconName: ""
        property bool selected: false
        signal clicked()

        Layout.fillWidth: true
        Layout.preferredHeight: 32
        radius: 5
        color: selected ? Theme.accentSubtle
             : (segMouse.containsMouse ? Theme.bgSurfaceHover : "transparent")
        border.width: seg.activeFocus ? 2 : (selected ? 1 : 0)
        border.color: seg.activeFocus ? Theme.accentText : Theme.borderAccent
        activeFocusOnTab: true
        Accessible.role: Accessible.RadioButton
        Accessible.name: seg.label
        Accessible.checkable: true
        Accessible.checked: seg.selected
        Accessible.onPressAction: seg.clicked()
        Keys.onReturnPressed: event => { seg.clicked(); event.accepted = true }
        Keys.onEnterPressed: event => { seg.clicked(); event.accepted = true }
        Keys.onSpacePressed: event => {
            if (!event.isAutoRepeat) seg.clicked()
            event.accepted = true
        }

        Row {
            anchors.centerIn: parent
            spacing: 6
            Icon {
                visible: seg.iconName.length > 0
                anchors.verticalCenter: parent.verticalCenter
                name: seg.iconName
                size: 13
                color: seg.selected ? Theme.accentText : Theme.textSecondary
            }
            Label {
                anchors.verticalCenter: parent.verticalCenter
                text: seg.label
                font.pixelSize: 12
                font.weight: seg.selected ? Font.DemiBold : Font.Medium
                color: seg.selected ? Theme.accentText : Theme.textSecondary
            }
        }

        MouseArea {
            id: segMouse
            anchors.fill: parent
            hoverEnabled: true
            cursorShape: Qt.PointingHandCursor
            onClicked: {
                seg.forceActiveFocus()
                seg.clicked()
            }
        }
    }

                        Label {
                            text: L10n.sectionDisplay
                            font.pixelSize: 10
                            font.weight: Font.Bold
                            font.letterSpacing: 0.8
                            color: Theme.textMuted
                        }

                        Rectangle {
                            Layout.fillWidth: true
                            Layout.preferredHeight: dispCol.implicitHeight + 24
                            radius: Theme.radiusMd
                            color: Theme.bgSurface
                            border.width: 1
                            border.color: Theme.borderSubtle

                            ColumnLayout {
                                id: dispCol
                                anchors.fill: parent
                                anchors.margins: 12
                                spacing: 12

                                // Ansicht
                                RowLayout {
                                    Layout.fillWidth: true
                                    spacing: 12
                                    ColumnLayout {
                                        Layout.fillWidth: true
                                        spacing: 1
                                        Label { text: L10n.viewModeLabel; font.pixelSize: 13; font.weight: Font.Medium; color: Theme.textPrimary }
                                        Label { Layout.fillWidth: true; wrapMode: Text.Wrap; text: L10n.viewModeHint; font.pixelSize: 11; color: Theme.textMuted }
                                    }
                                    Rectangle {
                                        Layout.preferredWidth: 186
                                        Layout.preferredHeight: 38
                                        radius: Theme.radiusSm
                                        color: Theme.bgInput
                                        border.width: 1
                                        border.color: Theme.borderDefault
                                        RowLayout {
                                            anchors.fill: parent
                                            anchors.margins: 3
                                            spacing: 2
                                            SegOption {
                                                label: L10n.cards; iconName: "grid"
                                                selected: root.viewMode === "grid"
                                                onClicked: root.viewModeSelected("grid")
                                            }
                                            SegOption {
                                                label: L10n.list; iconName: "list"
                                                selected: root.viewMode === "list"
                                                onClicked: root.viewModeSelected("list")
                                            }
                                        }
                                    }
                                }

                                Rectangle { Layout.fillWidth: true; Layout.preferredHeight: 1; color: Theme.borderSubtle }

                                // Karten-Dichte
                                RowLayout {
                                    Layout.fillWidth: true
                                    spacing: 12
                                    ColumnLayout {
                                        Layout.fillWidth: true
                                        spacing: 1
                                        Label { text: L10n.cardDensity; font.pixelSize: 13; font.weight: Font.Medium; color: Theme.textPrimary }
                                        Label { Layout.fillWidth: true; wrapMode: Text.Wrap; text: L10n.cardDensityHint; font.pixelSize: 11; color: Theme.textMuted }
                                    }
                                    Rectangle {
                                        Layout.preferredWidth: 230
                                        Layout.preferredHeight: 38
                                        radius: Theme.radiusSm
                                        color: Theme.bgInput
                                        border.width: 1
                                        border.color: Theme.borderDefault
                                        RowLayout {
                                            anchors.fill: parent
                                            anchors.margins: 3
                                            spacing: 2
                                            SegOption {
                                                label: L10n.compact
                                                selected: root.cardDensity === "compact"
                                                onClicked: root.cardDensitySelected("compact")
                                            }
                                            SegOption {
                                                label: L10n.normal
                                                selected: root.cardDensity === "normal"
                                                onClicked: root.cardDensitySelected("normal")
                                            }
                                            SegOption {
                                                label: L10n.large
                                                selected: root.cardDensity === "large"
                                                onClicked: root.cardDensitySelected("large")
                                            }
                                        }
                                    }
                                }

                                Rectangle { Layout.fillWidth: true; Layout.preferredHeight: 1; color: Theme.borderSubtle }

                                // UI language
                                RowLayout {
                                    Layout.fillWidth: true
                                    spacing: 12
                                    ColumnLayout {
                                        Layout.fillWidth: true
                                        spacing: 1
                                        Label {
                                            text: L10n.t("Oberflächensprache", "Interface language")
                                            font.pixelSize: 13; font.weight: Font.Medium; color: Theme.textPrimary
                                        }
                                        Label {
                                            Layout.fillWidth: true; wrapMode: Text.Wrap
                                            text: L10n.t("Deutsch oder English – wird sofort übernommen",
                                                         "German or English – applied immediately")
                                            font.pixelSize: 11; color: Theme.textMuted
                                        }
                                    }
                                    Rectangle {
                                        Layout.preferredWidth: 186
                                        Layout.preferredHeight: 38
                                        radius: Theme.radiusSm
                                        color: Theme.bgInput
                                        border.width: 1
                                        border.color: Theme.borderDefault
                                        RowLayout {
                                            anchors.fill: parent
                                            anchors.margins: 3
                                            spacing: 2
                                            SegOption {
                                                label: "Deutsch"
                                                selected: root.uiLanguage === "de"
                                                onClicked: root.uiLanguageSelected("de")
                                            }
                                            SegOption {
                                                label: "English"
                                                selected: root.uiLanguage === "en"
                                                onClicked: root.uiLanguageSelected("en")
                                            }
                                        }
                                    }
                                }


                                Rectangle { Layout.fillWidth: true; Layout.preferredHeight: 1; color: Theme.borderSubtle }

                                // Sidebar
                                RowLayout {
                                    Layout.fillWidth: true
                                    spacing: 12
                                    ColumnLayout {
                                        Layout.fillWidth: true
                                        spacing: 1
                                        Label { text: L10n.collapseSidebar; font.pixelSize: 13; font.weight: Font.Medium; color: Theme.textPrimary }
                                        Label { Layout.fillWidth: true; wrapMode: Text.Wrap; text: L10n.collapseSidebarHint; font.pixelSize: 11; color: Theme.textMuted }
                                    }
                                    Switch {
                                        checked: root.sidebarCollapsed
                                        Accessible.name: L10n.collapseSidebar
                                        onToggled: root.sidebarCollapsedSelected(checked)
                                    }
                                }
                            }
                        }
}
