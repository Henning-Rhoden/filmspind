pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Dialogs
import QtQuick.Layouts
import Filmspind

Dialog {
    id: dlg

    required property Library lib
    required property Downloader downloader
    property string viewMode: "grid"
    property string cardDensity: "normal"
    property bool sidebarCollapsed: false
    property string uiLanguage: "de"
    property real maxWidth: 600
    property real maxHeight: 724

    property int cacheCount: 0
    property real cacheBytes: 0
    property string cachePath: ""
    property string dbPath: ""

    signal viewModeSelected(string mode)
    signal cardDensitySelected(string density)
    signal sidebarCollapsedSelected(bool collapsed)
    signal uiLanguageSelected(string language)
    signal feedback(string message, string kind)

    objectName: "settings"
    modal: true
    anchors.centerIn: parent
    width: Math.min(592, Math.max(420, maxWidth))
    height: Math.min(724, Math.max(400, maxHeight))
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

    function refresh(): void {
        if (!lib) {
            return
        }
        const info = lib.thumbnailCacheInfo()
        cacheCount = Number(info.count || 0)
        cacheBytes = Number(info.bytes || 0)
        cachePath = String(info.path || "")
        dbPath = String(lib.libraryPath() || "")
    }

    function syncQualityIndex(): void {
        if (downloadSection) {
            downloadSection.syncQualityIndex()
        }
    }

    function show(): void {
        refresh()
        syncQualityIndex()
        if (downloader) {
            downloader.refreshTools()
        }
        open()
    }

    Connections {
        target: dlg.lib
        enabled: dlg.visible
        function onThumbnailsChanged(): void { dlg.refresh() }
    }

    Connections {
        target: dlg.downloader
        function onQualityChanged(): void { dlg.syncQualityIndex() }
    }

    FolderDialog {
        id: dlFolderDialog
        title: L10n.pickDefaultDownloadDir
        currentFolder: dlg.downloader ? dlg.downloader.downloadDirUrl() : ""
        onAccepted: {
            if (dlg.downloader) {
                dlg.downloader.setDownloadDirUrl(selectedFolder)
                dlg.feedback(L10n.t("Download-Ordner aktualisiert", "Download folder updated"), "info")
            }
        }
    }

    contentItem: ColumnLayout {
        spacing: 0

        // Header
        RowLayout {
            Layout.fillWidth: true
            Layout.leftMargin: 20
            Layout.rightMargin: 12
            Layout.topMargin: 14
            Layout.bottomMargin: 12
            spacing: 9

            Icon { name: "settings"; size: 17; color: Theme.accentText }
            Label {
                Layout.fillWidth: true
                text: L10n.settingsTitle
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

        ScrollView {
            id: settingsScroll
            Layout.fillWidth: true
            Layout.fillHeight: true
            contentWidth: availableWidth
            clip: true
            ScrollBar.vertical: AppScrollBar {}

            Item {
                width: settingsScroll.availableWidth
                implicitHeight: settingsCol.implicitHeight + 32

                ColumnLayout {
                    id: settingsCol
                    anchors.left: parent.left
                    anchors.right: parent.right
                    anchors.top: parent.top
                    anchors.leftMargin: 18
                    anchors.rightMargin: 18
                    anchors.topMargin: 16
                    spacing: 14

                    SettingsDisplaySection {
                        Layout.fillWidth: true
                        viewMode: dlg.viewMode
                        cardDensity: dlg.cardDensity
                        sidebarCollapsed: dlg.sidebarCollapsed
                        uiLanguage: dlg.uiLanguage
                        onViewModeSelected: mode => dlg.viewModeSelected(mode)
                        onCardDensitySelected: density => dlg.cardDensitySelected(density)
                        onSidebarCollapsedSelected: collapsed => dlg.sidebarCollapsedSelected(collapsed)
                        onUiLanguageSelected: language => dlg.uiLanguageSelected(language)
                    }

                    SettingsDownloadSection {
                        id: downloadSection
                        Layout.fillWidth: true
                        lib: dlg.lib
                        downloader: dlg.downloader
                        onChooseFolderRequested: dlFolderDialog.open()
                    }

                    SettingsStorageSection {
                        Layout.fillWidth: true
                        lib: dlg.lib
                        cacheCount: dlg.cacheCount
                        cacheBytes: dlg.cacheBytes
                        cachePath: dlg.cachePath
                        dbPath: dlg.dbPath
                        onFeedback: (msg, kind) => dlg.feedback(msg, kind)
                    }
                }
            }
        }

        // Footer
        Item {
            Layout.fillWidth: true
            Layout.preferredHeight: 52

            Rectangle {
                anchors.top: parent.top; anchors.left: parent.left; anchors.right: parent.right
                anchors.leftMargin: 1; anchors.rightMargin: 1
                height: 1; color: Theme.borderSubtle
            }

            RowLayout {
                anchors.fill: parent
                anchors.leftMargin: 20
                anchors.rightMargin: 20

                Label {
                    Layout.fillWidth: true
                    elide: Text.ElideRight
                    text: L10n.settingsAutoSave
                    font.pixelSize: 11
                    color: Theme.textMuted
                }
                AppButton {
                    text: L10n.close
                    variant: "secondary"
                    onClicked: dlg.close()
                }
            }
        }
    }
}
