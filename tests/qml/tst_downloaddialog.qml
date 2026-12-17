import QtQuick
import QtQuick.Controls
import QtTest
import Filmspind

TestCase {
    id: testCase
    name: "DownloadDialogContextMenu"
    when: windowShown
    width: 800
    height: 600

    TextField {
        id: clipboardHelper
        visible: false
        text: "https://youtu.be/dQw4w9WgXcQ"
    }

    DownloadDialog {
        id: dlg
        parent: testCase
        lib: testLib
        downloader: testDownloader
    }

    function test_right_click_paste_menu() {
        dlg.open()
        tryVerify(() => dlg.visible)
        const field = findChild(dlg.contentItem, "downloadUrlField")
        verify(field !== null)
        const menu = findChild(dlg, "downloadUrlContextMenu")
        verify(menu !== null)
        const pasteItem = findChild(menu, "downloadUrlPasteItem")
        verify(pasteItem !== null)
        compare(pasteItem.text, "Einfügen")

        const progressCard = findChild(dlg.contentItem, "downloadProgressCard")
        verify(progressCard !== null)
        compare(progressCard.visible, false)
        const progressTrack = findChild(progressCard, "downloadProgressTrack")
        verify(progressTrack !== null)

        mouseClick(field, field.width / 2, field.height / 2, Qt.RightButton)
        tryCompare(menu, "visible", true)

        clipboardHelper.selectAll()
        clipboardHelper.copy()
        tryVerify(() => field.canPaste)

        mouseClick(pasteItem, pasteItem.width / 2, pasteItem.height / 2, Qt.LeftButton)
        tryCompare(field, "text", "https://youtu.be/dQw4w9WgXcQ")

        menu.close()
        dlg.close()
    }
}
