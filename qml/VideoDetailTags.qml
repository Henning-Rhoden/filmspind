pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Filmspind

ColumnLayout {
    id: root

    required property Library lib
    property int videoId: 0
    property var tags: []
    property string tagHint: ""
    readonly property bool editing: tagField.activeFocus

    signal tagActionsRequested(string tagName)

    readonly property var currentTagKeys: {
        const set = ({})
        for (let i = 0; i < tags.length; ++i) {
            set[Format.normalizeKey(tags[i])] = true
        }
        return set
    }
    readonly property var tagSuggestions: {
        const needle = Format.normalizeKey(tagField.text)
        if (!needle || !lib) {
            return []
        }
        const all = lib.tags
        const out = []
        for (let i = 0; i < all.length && out.length < 6; ++i) {
            const name = String(all[i].name || "")
            const key = Format.normalizeKey(name)
            if (key.startsWith(needle) && !Format.hasKey(currentTagKeys, key)) {
                out.push(name)
            }
        }
        return out
    }

    spacing: 8

    function clear(): void {
        tagField.clear()
        tagHint = ""
    }

    function submitTag(): void {
        const raw = tagField.text.trim()
        if (!raw) {
            tagHint = ""
            return
        }
        if (raw.indexOf(",") >= 0) {
            tagHint = L10n.tagCommaHint
            return
        }
        if (lib.addTag(videoId, raw)) {
            tagField.clear()
            tagHint = ""
        }
    }

                        Label {
                            text: L10n.tagsSection
                            font.pixelSize: 10
                            font.weight: Font.Bold
                            font.letterSpacing: 0.8
                            color: Theme.textMuted
                        }

                        Flow {
                            id: detailTagFlow
                            Layout.fillWidth: true
                            spacing: 6
                            visible: root.tags.length > 0

                            Repeater {
                                model: root.tags
                                delegate: Rectangle {
                                    id: tChip
                                    required property string modelData
                                    readonly property string hex: root.lib.colorRevision >= 0
                                        ? root.lib.color(modelData)
                                        : "#58a6ff"
                                    height: 26
                                    width: Math.min(Math.max(48, detailTagFlow.width), tChipLbl.implicitWidth + 20)
                                    radius: Theme.radiusPill
                                    color: Format.withAlpha(hex, tChipMouse.containsMouse ? 0.24 : 0.14)
                                    border.width: 1
                                    border.color: Format.withAlpha(hex, 0.45)

                                    Label {
                                        id: tChipLbl
                                        anchors.centerIn: parent
                                        width: Math.min(implicitWidth, Math.max(24, tChip.width - 18))
                                        text: tChip.modelData + " ▾"
                                        textFormat: Text.PlainText
                                        elide: Text.ElideRight
                                        font.pixelSize: 12
                                        font.weight: Font.Medium
                                        color: tChip.hex
                                    }
                                    MouseArea {
                                        id: tChipMouse
                                        anchors.fill: parent
                                        hoverEnabled: true
                                        cursorShape: Qt.PointingHandCursor
                                        onClicked: {
                                            root.tagActionsRequested(tChip.modelData)
                                        }
                                    }
                                }
                            }
                        }

                        RowLayout {
                            Layout.fillWidth: true
                            spacing: 6

                            TextField {
                                id: tagField
                                Layout.fillWidth: true
                                Layout.preferredHeight: 34
                                font.pixelSize: 12
                                color: Theme.textPrimary
                                leftPadding: 10
                                rightPadding: 10
                                verticalAlignment: TextInput.AlignVCenter
                                background: Rectangle {
                                    radius: Theme.radiusSm
                                    color: Theme.bgInput
                                    border.width: 1
                                    border.color: root.tagHint.length > 0 ? Theme.danger
                                                : (tagField.activeFocus ? Theme.borderAccent : Theme.borderDefault)
                                }
                                Label {
                                    anchors.verticalCenter: parent.verticalCenter
                                    anchors.left: parent.left
                                    anchors.leftMargin: 10
                                    anchors.right: parent.right
                                    anchors.rightMargin: 10
                                    visible: tagField.text.length === 0 && !tagField.preeditText
                                    text: L10n.addTagPlaceholder
                                    elide: Text.ElideRight
                                    font.pixelSize: 12
                                    color: Theme.textMuted
                                }
                                onTextChanged: if (root.tagHint && text.indexOf(",") < 0) root.tagHint = ""
                                onAccepted: root.submitTag()
                            }
                            AppButton {
                                text: L10n.add
                                variant: "secondary"
                                enabled: tagField.text.trim().length > 0
                                onClicked: root.submitTag()
                            }
                        }

                        Label {
                            visible: root.tagHint.length > 0
                            text: root.tagHint
                            color: Theme.danger
                            font.pixelSize: 11
                            Layout.fillWidth: true
                        }

                        Flow {
                            id: detailSugFlow
                            Layout.fillWidth: true
                            spacing: 6
                            visible: root.tagSuggestions.length > 0

                            Repeater {
                                model: root.tagSuggestions
                                delegate: Rectangle {
                                    id: sugChip
                                    required property string modelData
                                    height: 24
                                    width: Math.min(Math.max(48, detailSugFlow.width), sugLbl.implicitWidth + 16)
                                    radius: Theme.radiusPill
                                    color: sugMouse.containsMouse ? Theme.bgSurfaceHover : Theme.bgSurface
                                    border.width: 1
                                    border.color: Theme.borderDefault
                                    Label {
                                        id: sugLbl
                                        anchors.centerIn: parent
                                        width: Math.min(implicitWidth, Math.max(24, sugChip.width - 14))
                                        text: "+ " + sugChip.modelData
                                        textFormat: Text.PlainText
                                        elide: Text.ElideRight
                                        font.pixelSize: 11
                                        color: Theme.textSecondary
                                    }
                                    MouseArea {
                                        id: sugMouse
                                        anchors.fill: parent
                                        hoverEnabled: true
                                        cursorShape: Qt.PointingHandCursor
                                        onClicked: {
                                            if (root.lib.addTag(root.videoId, sugChip.modelData)) {
                                                tagField.clear()
                                                root.tagHint = ""
                                            }
                                        }
                                    }
                                }
                            }
                        }
}
