pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Filmspind

ColumnLayout {
    id: root

    property Downloader downloader

    signal openVideoRequested(int videoId)

    Layout.fillWidth: true
    Layout.fillHeight: true
    spacing: 12

            // Warteschlangen-Kopfzeile
            RowLayout {
                Layout.fillWidth: true
                spacing: 8

                Label {
                    text: L10n.queue + (root.downloader && root.downloader.count > 0
                        ? (" · " + root.downloader.count) : "")
                    font.pixelSize: 10
                    font.weight: Font.Bold
                    font.letterSpacing: 0.8
                    color: Theme.textMuted
                }
                Item { Layout.fillWidth: true }
                AppButton {
                    visible: root.downloader && root.downloader.hasCompletedItems
                    text: L10n.clearFinished
                    variant: "ghost"
                    size: "sm"
                    onClicked: if (root.downloader) root.downloader.clearFinished()
                }
                AppButton {
                    visible: root.downloader && root.downloader.busy
                    text: L10n.cancelAll
                    variant: "danger"
                    size: "sm"
                    onClicked: if (root.downloader) root.downloader.cancelAll()
                }
            }

            // Warteschlangen-Liste
            Item {
                Layout.fillWidth: true
                Layout.fillHeight: true

                ListView {
                    id: queueList
                    anchors.fill: parent
                    clip: true
                    spacing: 8
                    model: root.downloader
                    visible: count > 0
                    ScrollBar.vertical: AppScrollBar { id: queueScroll }

                    delegate: DownloadQueueRow {
                        required property int itemId
                        required property string title
                        required property string qualityLabel
                        required property int status
                        required property string statusLabel
                        required property real progress
                        required property string detail
                        required property int importedVideoId

                        downloader: root.downloader
                        availableWidth: Math.max(0, queueList.width - (queueScroll.visible ? 10 : 0))
                        onOpenVideoRequested: videoId => {
                            root.openVideoRequested(videoId)
                        }
                    }
                }

                // Leerer Zustand
                Rectangle {
                    anchors.fill: parent
                    visible: queueList.count === 0
                    radius: Theme.radiusMd
                    color: Theme.bgCanvas
                    border.width: 1
                    border.color: Theme.borderSubtle

                    ColumnLayout {
                        anchors.centerIn: parent
                        spacing: 8
                        width: Math.min(parent.width - 40, 380)

                        Rectangle {
                            Layout.alignment: Qt.AlignHCenter
                            Layout.preferredWidth: 42
                            Layout.preferredHeight: 42
                            radius: Theme.radiusPill
                            color: Theme.bgSurface
                            border.width: 1
                            border.color: Theme.borderDefault
                            Icon { anchors.centerIn: parent; name: "download"; size: 19; color: Theme.textMuted }
                        }
                        Label {
                            Layout.alignment: Qt.AlignHCenter
                            text: L10n.queueEmpty
                            font.pixelSize: 13
                            font.weight: Font.Medium
                            color: Theme.textPrimary
                        }
                        Label {
                            Layout.fillWidth: true
                            wrapMode: Text.Wrap
                            horizontalAlignment: Text.AlignHCenter
                            text: L10n.queueEmptyHint
                            font.pixelSize: 11
                            lineHeight: 1.3
                            color: Theme.textMuted
                        }
                    }
                }
            }
}
