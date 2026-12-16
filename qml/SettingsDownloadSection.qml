pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Filmspind

ColumnLayout {
    id: root

    required property Library lib
    property Downloader downloader

    signal chooseFolderRequested()

    readonly property var qualityLabels: {
        const opts = downloader ? downloader.qualityOptions : []
        const out = []
        for (let i = 0; i < opts.length; ++i) {
            out.push(String(opts[i].label || ""))
        }
        return out
    }
    readonly property var qualityIds: {
        const opts = downloader ? downloader.qualityOptions : []
        const out = []
        for (let i = 0; i < opts.length; ++i) {
            out.push(String(opts[i].id || "best"))
        }
        return out
    }

    spacing: 8

    function syncQualityIndex(): void {
        if (!downloader) {
            return
        }
        const idx = qualityIds.indexOf(downloader.quality)
        defaultQualityBox.currentIndex = idx >= 0 ? idx : 0
    }

    function updateKindColor(kind: string): color {
        if (kind === "success") return Theme.success
        if (kind === "warning") return Theme.warning
        if (kind === "error") return Theme.danger
        return Theme.accentText
    }

                        Label {
                            text: L10n.sectionDownloads
                            font.pixelSize: 10
                            font.weight: Font.Bold
                            font.letterSpacing: 0.8
                            color: Theme.textMuted
                        }

                        Rectangle {
                            Layout.fillWidth: true
                            Layout.preferredHeight: dlCol.implicitHeight + 24
                            radius: Theme.radiusMd
                            color: Theme.bgSurface
                            border.width: 1
                            border.color: Theme.borderSubtle

                            ColumnLayout {
                                id: dlCol
                                anchors.fill: parent
                                anchors.margins: 12
                                spacing: 11

                                // Zielordner
                                RowLayout {
                                    Layout.fillWidth: true
                                    spacing: 10
                                    Rectangle {
                                        Layout.preferredWidth: 34; Layout.preferredHeight: 34; radius: Theme.radiusSm
                                        color: Theme.accentSubtle
                                        Icon { anchors.centerIn: parent; name: "download"; size: 16; color: Theme.accentText }
                                    }
                                    ColumnLayout {
                                        Layout.fillWidth: true
                                        spacing: 1
                                        Label {
                                            text: L10n.downloadTargetFolder
                                            font.pixelSize: 13
                                            font.weight: Font.Medium
                                            color: Theme.textPrimary
                                        }
                                        Label {
                                            Layout.fillWidth: true
                                            text: (root.downloader && root.lib)
                                                ? root.lib.prettyPath(root.downloader.downloadDir) : "–"
                                            textFormat: Text.PlainText
                                            elide: Text.ElideMiddle
                                            font.pixelSize: 11
                                            color: Theme.textMuted
                                        }
                                    }
                                    AppButton {
                                        iconName: "folderOpen"
                                        variant: "secondary"
                                        size: "sm"
                                        enabled: root.downloader && root.downloader.downloadDir.length > 0
                                        tooltip: L10n.openFolder
                                        onClicked: root.lib.revealInFileManager(root.downloader.downloadDir)
                                    }
                                    AppButton {
                                        text: L10n.change
                                        variant: "secondary"
                                        size: "sm"
                                        onClicked: root.chooseFolderRequested()
                                    }
                                }

                                Rectangle { Layout.fillWidth: true; Layout.preferredHeight: 1; color: Theme.borderSubtle }

                                // Standard-Qualität
                                RowLayout {
                                    Layout.fillWidth: true
                                    spacing: 12
                                    ColumnLayout {
                                        Layout.fillWidth: true
                                        spacing: 1
                                        Label {
                                            text: L10n.defaultQuality
                                            font.pixelSize: 13
                                            font.weight: Font.Medium
                                            color: Theme.textPrimary
                                        }
                                        Label {
                                            Layout.fillWidth: true
                                            wrapMode: Text.Wrap
                                            text: L10n.defaultQualityHint
                                            font.pixelSize: 11
                                            color: Theme.textMuted
                                        }
                                    }
                                    AppComboBox {
                                        id: defaultQualityBox
                                        Layout.preferredWidth: 186
                                        accentWhenSelected: false
                                        model: root.qualityLabels
                                        onActivated: idx => {
                                            if (root.downloader && idx >= 0 && idx < root.qualityIds.length) {
                                                root.downloader.quality = root.qualityIds[idx]
                                            }
                                        }
                                    }
                                }

                                Rectangle { Layout.fillWidth: true; Layout.preferredHeight: 1; color: Theme.borderSubtle }

                                // yt-dlp Status & Update-Button
                                ColumnLayout {
                                    Layout.fillWidth: true
                                    spacing: 6

                                    RowLayout {
                                        Layout.fillWidth: true
                                        spacing: 10
                                        ColumnLayout {
                                            Layout.fillWidth: true
                                            Layout.minimumWidth: 0
                                            spacing: 1
                                            RowLayout {
                                                Layout.fillWidth: true
                                                spacing: 6
                                                Label {
                                                    Layout.fillWidth: true
                                                    Layout.minimumWidth: 0
                                                    Layout.maximumWidth: Math.min(220, Math.ceil(implicitWidth) + 2)
                                                    elide: Text.ElideRight
                                                    text: {
                                                        if (!root.downloader || !root.downloader.ytDlpAvailable) {
                                                            return L10n.ytdlpNotInstalledFull
                                                        }
                                                        const ver = root.downloader.ytDlpVersion
                                                        return ver.length > 0 ? ("yt-dlp · " + ver) : L10n.ytdlpReadyFull
                                                    }
                                                    textFormat: Text.PlainText
                                                    font.pixelSize: 13
                                                    font.weight: Font.Medium
                                                    color: Theme.textPrimary
                                                }
                                                Rectangle {
                                                    visible: root.downloader && root.downloader.ytDlpAvailable
                                                    Layout.preferredHeight: 18
                                                    Layout.preferredWidth: srcLbl.implicitWidth + 10
                                                    radius: Theme.radiusPill
                                                    color: root.downloader && root.downloader.ytDlpManaged
                                                        ? Theme.accentSubtle : Theme.successSubtle
                                                    Label {
                                                        id: srcLbl
                                                        anchors.centerIn: parent
                                                        text: root.downloader && root.downloader.ytDlpManaged
                                                            ? L10n.userBinary
                                                            : (root.downloader && root.downloader.ytDlpWritable ? L10n.writable : L10n.systemPackage)
                                                        font.pixelSize: 9
                                                        font.weight: Font.Bold
                                                        color: root.downloader && root.downloader.ytDlpManaged
                                                            ? Theme.accentText : Theme.success
                                                    }
                                                }
                                                Item { Layout.fillWidth: true }
                                            }
                                            Label {
                                                Layout.fillWidth: true
                                                text: {
                                                    if (!root.downloader) return "–"
                                                    if (!root.downloader.ytDlpAvailable) {
                                                        return L10n.targetPrefix + root.lib.prettyPath(root.downloader.managedBinaryPath()) + L10n.checksumVerified
                                                    }
                                                    return root.lib.prettyPath(root.downloader.ytDlpPath)
                                                }
                                                textFormat: Text.PlainText
                                                elide: Text.ElideMiddle
                                                font.pixelSize: 11
                                                color: Theme.textMuted
                                            }
                                        }
                                        AppButton {
                                            visible: root.downloader && root.downloader.ytDlpManaged && !root.downloader.updating
                                            text: L10n.reset
                                            variant: "ghost"
                                            size: "sm"
                                            enabled: root.downloader && !root.downloader.busy
                                            tooltip: L10n.resetManagedYtdlp
                                            onClicked: if (root.downloader) root.downloader.resetManagedYtDlp()
                                        }
                                        AppButton {
                                            objectName: "updateYtDlpButton"
                                            visible: !root.downloader || !root.downloader.updating
                                            text: (root.downloader && root.downloader.ytDlpAvailable)
                                                ? L10n.update : L10n.install
                                            iconName: (root.downloader && root.downloader.ytDlpAvailable)
                                                ? "rotateCcw" : "download"
                                            variant: (root.downloader && root.downloader.ytDlpAvailable)
                                                ? "secondary" : "primary"
                                            size: "sm"
                                            enabled: root.downloader && !root.downloader.busy
                                            tooltip: (root.downloader && root.downloader.busy)
                                                ? L10n.updateAfterDownloads
                                                : L10n.updateYtdlpActionTip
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
                                            color: root.updateKindColor(root.downloader ? root.downloader.updateStatusKind : "info")
                                        }
                                        ProgressBar {
                                            visible: root.downloader && root.downloader.updating
                                            indeterminate: root.downloader && root.downloader.updateProgress < 0
                                            value: root.downloader ? Math.max(0, root.downloader.updateProgress) : 0
                                            implicitWidth: 110
                                        }
                                    }

                                    Label {
                                        Layout.fillWidth: true
                                        wrapMode: Text.Wrap
                                        text: {
                                            if (!root.downloader) return ""
                                            const ff = root.downloader.ffmpegAvailable ? L10n.ffmpegReady : L10n.ffmpegMissingMerges
                                            const js = root.downloader.jsRuntime.length > 0
                                                ? (L10n.jsRuntimeLabel + root.downloader.jsRuntime)
                                                : L10n.jsRuntimeMissing
                                            return ff + "  ·  " + js
                                        }
                                        textFormat: Text.PlainText
                                        font.pixelSize: 11
                                        color: Theme.textMuted
                                    }
                                }
                            }
                        }
}
