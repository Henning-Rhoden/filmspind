pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Filmspind

Rectangle {
    id: root

    property Downloader downloader

    Layout.fillWidth: true
    Layout.preferredHeight: toolCol.implicitHeight + 18
    radius: Theme.radiusMd
    color: Theme.bgSurface
    border.width: 1
    border.color: (root.downloader && !root.downloader.ytDlpAvailable)
        ? Theme.warning : Theme.borderSubtle

    function kindColor(kind: string): color {
        if (kind === "success") return Theme.success
        if (kind === "warning") return Theme.warning
        if (kind === "error") return Theme.danger
        return Theme.accentText
    }

    component StatusPill: Rectangle {
        id: pill
        property string label: ""
        property color fg: Theme.textSecondary
        property color bg: Theme.bgSurfaceElevated
        property color bd: "transparent"

        implicitHeight: 22
        implicitWidth: pLbl.implicitWidth + 14
        radius: Theme.radiusPill
        color: bg
        border.width: bd.a > 0 ? 1 : 0
        border.color: bd

        Label {
            id: pLbl
            anchors.centerIn: parent
            text: pill.label
            textFormat: Text.PlainText
            font.pixelSize: 10
            font.weight: Font.DemiBold
            color: pill.fg
        }
    }

                ColumnLayout {
                    id: toolCol
                    anchors.fill: parent
                    anchors.leftMargin: 12
                    anchors.rightMargin: 12
                    anchors.topMargin: 9
                    anchors.bottomMargin: 9
                    spacing: 6

                    RowLayout {
                        Layout.fillWidth: true
                        spacing: 8

                        Flow {
                            Layout.fillWidth: true
                            Layout.alignment: Qt.AlignVCenter
                            spacing: 6

                            StatusPill {
                                label: {
                                    if (!root.downloader || !root.downloader.ytDlpAvailable) {
                                        return L10n.ytdlpMissing
                                    }
                                    const ver = root.downloader.ytDlpVersion
                                    return ver.length > 0 ? ("yt-dlp " + ver) : L10n.ytdlpReady
                                }
                                fg: (root.downloader && root.downloader.ytDlpAvailable) ? Theme.success : Theme.danger
                                bg: (root.downloader && root.downloader.ytDlpAvailable) ? Theme.successSubtle : Theme.dangerSubtle
                            }
                            StatusPill {
                                label: (root.downloader && root.downloader.ffmpegAvailable) ? "ffmpeg" : L10n.ffmpegMissing
                                fg: (root.downloader && root.downloader.ffmpegAvailable) ? Theme.textSecondary : Theme.warning
                                bg: (root.downloader && root.downloader.ffmpegAvailable) ? Theme.bgSurfaceElevated : Theme.warningSubtle
                            }
                            StatusPill {
                                label: (root.downloader && root.downloader.jsRuntime.length > 0)
                                    ? ("JS: " + root.downloader.jsRuntime) : L10n.noJsRuntime
                                fg: (root.downloader && root.downloader.jsRuntime.length > 0)
                                    ? Theme.textSecondary : Theme.warning
                                bg: (root.downloader && root.downloader.jsRuntime.length > 0)
                                    ? Theme.bgSurfaceElevated : Theme.warningSubtle
                            }
                            StatusPill {
                                visible: root.downloader && root.downloader.ytDlpManaged
                                label: L10n.userBinary
                                fg: Theme.accentText
                                bg: Theme.accentSubtle
                            }
                        }
                        AppButton {
                            visible: !root.downloader || !root.downloader.updating
                            text: (root.downloader && root.downloader.ytDlpAvailable) ? L10n.update : L10n.loadYtdlp
                            iconName: (root.downloader && root.downloader.ytDlpAvailable) ? "rotateCcw" : "download"
                            variant: (root.downloader && root.downloader.ytDlpAvailable) ? "secondary" : "accentSubtle"
                            size: "sm"
                            enabled: root.downloader && !root.downloader.busy
                            tooltip: (root.downloader && root.downloader.busy)
                                ? L10n.updateAfterDownloads
                                : ((root.downloader && root.downloader.ytDlpAvailable)
                                    ? L10n.updateYtdlpTip
                                    : L10n.fetchYtdlpTip)
                            onClicked: if (root.downloader) root.downloader.updateYtDlp()
                        }
                        AppButton {
                            visible: root.downloader && root.downloader.updating
                            text: L10n.cancel
                            variant: "ghost"
                            size: "sm"
                            onClicked: if (root.downloader) root.downloader.cancelUpdate()
                        }
                    }

                    RowLayout {
                        visible: root.downloader && (root.downloader.updating || root.downloader.updateStatus.length > 0)
                        Layout.fillWidth: true
                        spacing: 10

                        Label {
                            Layout.fillWidth: true
                            text: root.downloader ? root.downloader.updateStatus : ""
                            textFormat: Text.PlainText
                            wrapMode: Text.Wrap
                            font.pixelSize: 11
                            color: root.kindColor(root.downloader ? root.downloader.updateStatusKind : "info")
                        }
                        ProgressBar {
                            visible: root.downloader && root.downloader.updating
                            indeterminate: root.downloader && root.downloader.updateProgress < 0
                            value: root.downloader ? Math.max(0, root.downloader.updateProgress) : 0
                            implicitWidth: 120
                        }
                    }
                }
}
