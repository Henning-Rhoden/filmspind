pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Filmspind

Rectangle {
    id: row

    required property int itemId
    required property string title
    required property string qualityLabel
    required property int status
    required property string statusLabel
    required property real progress
    required property string detail
    required property int importedVideoId
    required property Downloader downloader
    property real availableWidth: 0

    signal openVideoRequested(int videoId)

    readonly property bool isActive: status === Downloader.Queued ||
        status === Downloader.Downloading || status === Downloader.Merging ||
        status === Downloader.Importing
    readonly property bool showBar: status === Downloader.Downloading ||
        status === Downloader.Merging || status === Downloader.Importing

    function statusColor(value: int): color {
        if (value === Downloader.Downloading || value === Downloader.Merging || value === Downloader.Importing)
            return Theme.accentText
        if (value === Downloader.Done) return Theme.success
        if (value === Downloader.Duplicate || value === Downloader.Cancelled) return Theme.warning
        if (value === Downloader.Failed) return Theme.danger
        return Theme.textSecondary
    }

    function statusBg(value: int): color {
        if (value === Downloader.Downloading || value === Downloader.Merging || value === Downloader.Importing)
            return Theme.accentSubtle
        if (value === Downloader.Done) return Theme.successSubtle
        if (value === Downloader.Duplicate || value === Downloader.Cancelled) return Theme.warningSubtle
        if (value === Downloader.Failed) return Theme.dangerSubtle
        return Theme.bgSurfaceElevated
    }

    width: Math.max(0, availableWidth)
    height: rowCol.implicitHeight + 18
    radius: Theme.radiusMd
    color: Theme.bgSurface
    border.width: 1
    border.color: showBar ? Theme.borderAccent : Theme.borderSubtle

    ColumnLayout {
        id: rowCol
        anchors.fill: parent
        anchors.leftMargin: 12
        anchors.rightMargin: 10
        anchors.topMargin: 9
        anchors.bottomMargin: 9
        spacing: 6

        RowLayout {
            Layout.fillWidth: true
            spacing: 8

            ColumnLayout {
                Layout.fillWidth: true
                spacing: 2

                Label {
                    Layout.fillWidth: true
                    text: row.title
                    textFormat: Text.PlainText
                    elide: Text.ElideRight
                    font.pixelSize: 13
                    font.weight: Font.Medium
                    color: Theme.textPrimary
                }
                Label {
                    id: detailLbl
                    Layout.fillWidth: true
                    text: row.qualityLabel + (row.detail.length > 0 ? ("  ·  " + row.detail) : "")
                    textFormat: Text.PlainText
                    elide: Text.ElideRight
                    font.pixelSize: 11
                    color: row.status === Downloader.Failed ? Theme.danger : Theme.textMuted
                    HoverHandler { id: detailHover }
                    ToolTip {
                        id: detailTip
                        visible: detailLbl.truncated && detailHover.hovered
                        delay: 300
                        text: detailLbl.text
                        padding: 6
                        leftPadding: 9
                        rightPadding: 9
                        contentItem: Text {
                            text: detailTip.text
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

            Rectangle {
                implicitHeight: 22
                implicitWidth: statusLabelItem.implicitWidth + 14
                radius: Theme.radiusPill
                color: row.statusBg(row.status)
                border.width: 0
                Label {
                    id: statusLabelItem
                    anchors.centerIn: parent
                    text: row.statusLabel
                    textFormat: Text.PlainText
                    font.pixelSize: 10
                    font.weight: Font.DemiBold
                    color: row.statusColor(row.status)
                }
            }

            AppButton {
                visible: row.status === Downloader.Done && row.importedVideoId > 0
                iconName: "external"
                variant: "ghost"
                size: "sm"
                tooltip: L10n.openVideoDetails
                onClicked: row.openVideoRequested(row.importedVideoId)
            }
            AppButton {
                visible: row.isActive
                iconName: "close"
                variant: "ghost"
                size: "sm"
                tooltip: L10n.cancelDownload
                onClicked: if (row.downloader) row.downloader.cancelItem(row.itemId)
            }
            AppButton {
                visible: row.status === Downloader.Failed || row.status === Downloader.Cancelled
                enabled: row.downloader && !row.downloader.updating
                iconName: "rotateCcw"
                variant: "ghost"
                size: "sm"
                tooltip: L10n.retry
                onClicked: if (row.downloader) row.downloader.retryItem(row.itemId)
            }
            AppButton {
                visible: !row.isActive
                iconName: "trash"
                variant: "ghost"
                size: "sm"
                tooltip: L10n.removeFromList
                onClicked: if (row.downloader) row.downloader.removeItem(row.itemId)
            }
        }

        ProgressBar {
            visible: row.showBar
            Layout.fillWidth: true
            indeterminate: row.progress < 0
            value: Math.max(0, row.progress)
        }
    }
}
