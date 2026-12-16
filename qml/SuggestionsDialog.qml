pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Filmspind

Dialog {
    id: dlg

    required property Library lib
    property var channels: []
    property var adopted: ({})
    property real maxWidth: 540
    property real maxHeight: 420

    signal feedback(string message, string kind)

    modal: true
    anchors.centerIn: parent
    width: Math.min(540, Math.max(380, maxWidth))
    height: Math.min(420, Math.max(260, maxHeight))
    padding: 0
    topPadding: 0
    bottomPadding: 0
    leftPadding: 0
    rightPadding: 0

    background: Rectangle {
        radius: Theme.radiusLg
        color: Theme.bgSidebar
        border.width: 1
        border.color: Theme.borderStrong
    }
    Overlay.modal: Rectangle { color: Theme.bgModalDim }

    function present(newChannels: var): void {
        const incoming = newChannels || []
        if (visible) {
            const seen = ({})
            const merged = []
            for (let i = 0; i < channels.length; ++i) {
                const c = String(channels[i])
                if (!Format.hasKey(seen, c)) {
                    seen[c] = true
                    merged.push(c)
                }
            }
            for (let j = 0; j < incoming.length; ++j) {
                const n = String(incoming[j])
                if (!Format.hasKey(seen, n)) {
                    seen[n] = true
                    merged.push(n)
                }
            }
            channels = merged
            return
        }
        channels = incoming
        adopted = ({})
        open()
    }

    function adoptOne(channel: string): void {
        if (Format.hasKey(adopted, channel)) {
            return
        }
        if (lib.tagChannel(channel)) {
            const copy = Object.assign({}, adopted)
            copy[channel] = true
            adopted = copy
        }
    }

    function adoptAll(): void {
        const remaining = channels.filter(c => !Format.hasKey(adopted, c))
        if (remaining.length === 0) {
            return
        }
        const succeeded = lib.tagChannels(remaining) || []
        if (succeeded.length === 0) {
            return
        }
        const copy = Object.assign({}, adopted)
        for (let i = 0; i < succeeded.length; ++i) {
            copy[succeeded[i]] = true
        }
        adopted = copy
        feedback(succeeded.length === 1
            ? L10n.channelTagAdoptedOne
            : L10n.channelTagsAdopted.replace("%1", () => String(succeeded.length)), "success")
    }

    contentItem: ColumnLayout {
        spacing: 0

        RowLayout {
            Layout.fillWidth: true
            Layout.leftMargin: 20
            Layout.rightMargin: 12
            Layout.topMargin: 14
            Layout.bottomMargin: 12
            spacing: 9

            Icon { name: "tag"; size: 17; color: Theme.accentText }
            Label {
                Layout.fillWidth: true
                text: L10n.t("Kanäle als Tags übernehmen?", "Apply channels as tags?")
                font.pixelSize: 16
                font.weight: Font.Bold
                color: Theme.textPrimary
            }
            AppButton {
                iconName: "close"
                variant: "ghost"
                size: "sm"
                tooltip: L10n.close
                onClicked: dlg.close()
            }
        }

        Rectangle {
            Layout.fillWidth: true
            Layout.leftMargin: 1
            Layout.rightMargin: 1
            Layout.preferredHeight: 1
            color: Theme.borderSubtle
        }

        ColumnLayout {
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.margins: 18
            spacing: 12

            Label {
                Layout.fillWidth: true
                color: Theme.textSecondary
                font.pixelSize: 12
                lineHeight: 1.35
                text: L10n.t("Klicke auf einen neu importierten Kanal, um alle zugehörigen Videos automatisch damit zu taggen.", "Click a newly imported channel to tag all related videos automatically.")
                wrapMode: Text.Wrap
            }

            ScrollView {
                id: sugScroll
                Layout.fillWidth: true
                Layout.fillHeight: true
                contentWidth: availableWidth
                clip: true
                ScrollBar.vertical: AppScrollBar {}

                Flow {
                    id: sugFlow
                    width: sugScroll.availableWidth
                    spacing: 7

                    Repeater {
                        model: dlg.channels
                        delegate: Rectangle {
                            id: chChip
                            required property string modelData
                            readonly property bool done: Format.hasKey(dlg.adopted, modelData)
                            readonly property string displayName: modelData.trim() || modelData

                            height: 30
                            width: Math.min(Math.max(48, sugFlow.width), chRow.implicitWidth + 20)
                            radius: Theme.radiusPill
                            color: done ? Theme.successSubtle
                                 : ((chMouse.containsMouse || chChip.activeFocus) ? Theme.accentSubtle : Theme.bgSurface)
                            border.width: chChip.activeFocus ? 2 : 1
                            border.color: chChip.activeFocus ? Theme.accentText
                                        : (done ? Theme.success
                                           : (chMouse.containsMouse ? Theme.borderAccent : Theme.borderDefault))
                            activeFocusOnTab: !done
                            Accessible.role: Accessible.Button
                            Accessible.name: chChip.displayName
                            Accessible.checkable: true
                            Accessible.checked: done
                            Accessible.onPressAction: dlg.adoptOne(chChip.modelData)
                            Keys.onReturnPressed: event => { dlg.adoptOne(chChip.modelData); event.accepted = true }
                            Keys.onEnterPressed: event => { dlg.adoptOne(chChip.modelData); event.accepted = true }
                            Keys.onSpacePressed: event => {
                                if (!event.isAutoRepeat) dlg.adoptOne(chChip.modelData)
                                event.accepted = true
                            }

                            Row {
                                id: chRow
                                anchors.centerIn: parent
                                spacing: 6
                                Icon {
                                    anchors.verticalCenter: parent.verticalCenter
                                    name: chChip.done ? "check" : "plus"
                                    size: 12
                                    color: chChip.done ? Theme.success : Theme.accentText
                                }
                                Label {
                                    anchors.verticalCenter: parent.verticalCenter
                                    width: Math.min(implicitWidth, Math.max(24, sugFlow.width - 42))
                                    text: chChip.displayName
                                    textFormat: Text.PlainText
                                    elide: Text.ElideRight
                                    font.pixelSize: 12
                                    font.weight: Font.Medium
                                    color: chChip.done ? Theme.success : Theme.textPrimary
                                }
                            }

                            MouseArea {
                                id: chMouse
                                anchors.fill: parent
                                hoverEnabled: true
                                enabled: !chChip.done
                                cursorShape: enabled ? Qt.PointingHandCursor : Qt.ArrowCursor
                                onClicked: {
                                    chChip.forceActiveFocus()
                                    dlg.adoptOne(chChip.modelData)
                                }
                            }
                        }
                    }
                }
            }
        }

        Item {
            Layout.fillWidth: true
            Layout.preferredHeight: 54

            Rectangle {
                anchors.top: parent.top
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.leftMargin: 1
                anchors.rightMargin: 1
                height: 1
                color: Theme.borderSubtle
            }

            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 18
                anchors.rightMargin: 18
                spacing: 8

                AppButton {
                    text: L10n.t("Alle übernehmen", "Apply all")
                    iconName: "check"
                    variant: "accentSubtle"
                    enabled: dlg.channels.some(c => !Format.hasKey(dlg.adopted, c))
                    onClicked: dlg.adoptAll()
                }
                Item { Layout.fillWidth: true }
                AppButton {
                    text: L10n.t("Fertig", "Done")
                    variant: "primary"
                    onClicked: dlg.close()
                }
            }
        }
    }
}
