pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Dialogs
import Filmspind

Item {
    id: root

    required property Library lib
    signal feedback(string message, string kind)

    readonly property bool anyOpen: folderDialog.visible || exportDialog.visible

    function openImport(): void { folderDialog.open() }
    function openExport(): void { exportDialog.open() }

    FolderDialog {
        id: folderDialog
        title: L10n.importFolderTitle
        onAccepted: root.lib.importFolder(selectedFolder)
    }

    FileDialog {
        id: exportDialog
        title: L10n.exportDialogTitle
        fileMode: FileDialog.SaveFile
        nameFilters: ["M3U (*.m3u)", "M3U8 (*.m3u8)", "JSON (*.json)", "CSV (*.csv)"]
        defaultSuffix: selectedNameFilter.extensions.length > 0 ? selectedNameFilter.extensions[0] : "m3u"
        onAccepted: {
            if (root.lib.exportTo(selectedFile)) {
                root.feedback(L10n.t("Export erfolgreich gespeichert", "Export saved successfully"), "success")
            }
        }
    }
}
