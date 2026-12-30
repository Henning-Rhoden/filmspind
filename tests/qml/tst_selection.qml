import QtQuick
import QtQuick.Controls
import QtTest
import Filmspind

TestCase {
    id: testCase
    name: "SelectionMode"
    when: windowShown
    visible: true
    width: 900
    height: 600

    function init() {
        verify(testSetup.resetTestLibrary())
        verify(testSetup.addTestVideo("Test Eins", "Kanal A"))
        verify(testSetup.addTestVideo("Test Zwei", "Kanal B"))
        verify(testSetup.addTestVideo("Test Drei", "Kanal A"))
        testLib.clearSelection()
    }

    TopBar {
        id: topBar
        x: 0
        y: 0
        width: 900
        height: 64
    }

    VideoCard {
        id: card
        x: 20
        y: 80
        width: 280
        height: 220
        lib: testLib
        videoHash: "hash-card"
        videoPath: "/tmp/card.mp4"
        videoTitle: "Karte"
        videoChannel: "Kanal A"
        videoDuration: 120
        videoHeight: 720
        videoWatched: false
        videoMissing: false
        videoRating: 0
        videoTags: ""
        isCurrent: false
        selectionMode: false
        selected: false
    }

    VideoListRow {
        id: row
        x: 20
        y: 320
        width: 800
        lib: testLib
        videoHash: "hash-row"
        videoPath: "/tmp/row.mp4"
        videoTitle: "Zeile"
        videoChannel: "Kanal A"
        videoDuration: 120
        videoHeight: 720
        videoSize: 1024
        videoWatched: false
        videoMissing: false
        videoRating: 0
        videoTags: ""
        isCurrent: false
        selectionMode: false
        selected: false
    }

    BulkActionBar {
        id: bulkBar
        x: 0
        y: 430
        width: 900
        height: 46
        lib: testLib
    }

    AppDialogs {
        id: dialogs
        lib: testLib
        dialogParent: testCase
    }

    function test_topbar_toggle_and_escape() {
        topBar.selectionMode = false
        let toggles = 0
        const onToggle = () => { toggles += 1 }
        topBar.toggleSelectionMode.connect(onToggle)

        const button = findChild(topBar, "selectModeButton")
        verify(button !== null)
        mouseClick(button, button.width / 2, button.height / 2, Qt.LeftButton)
        compare(toggles, 1)

        topBar.selectionMode = true
        tryCompare(button, "active", true)

        let exits = 0
        const onExit = () => { exits += 1 }
        topBar.exitSelectionRequested.connect(onExit)
        const input = findChild(topBar, "searchInput")
        verify(input !== null)
        input.forceActiveFocus()
        keyClick(Qt.Key_Escape)
        compare(exits, 1)
        verify(input.activeFocus)

        topBar.exitSelectionRequested.disconnect(onExit)
        topBar.toggleSelectionMode.disconnect(onToggle)
        topBar.selectionMode = false
    }

    function test_card_and_row_selection_clicks() {
        card.selectionMode = true
        card.selected = false
        const cardCheck = findChild(card, "cardSelectionCheck")
        verify(cardCheck !== null)
        compare(cardCheck.visible, true)

        let cardModifiers = []
        const onCard = modifiers => cardModifiers.push(Number(modifiers))
        card.activated.connect(onCard)
        mouseClick(card, card.width / 2, card.height / 2, Qt.LeftButton)
        compare(cardModifiers.length, 1)
        compare(cardModifiers[0] & Qt.ControlModifier, 0)
        mouseClick(card, card.width / 2, card.height / 2, Qt.LeftButton, Qt.ControlModifier)
        compare(cardModifiers.length, 2)
        verify((cardModifiers[1] & Qt.ControlModifier) !== 0)
        card.activated.disconnect(onCard)

        card.selectionMode = false
        card.selected = false
        compare(cardCheck.visible, false)

        row.selectionMode = true
        row.selected = false
        const rowCheck = findChild(row, "rowSelectionCheck")
        verify(rowCheck !== null)
        compare(rowCheck.visible, true)

        let rowModifiers = []
        const onRow = modifiers => rowModifiers.push(Number(modifiers))
        row.activated.connect(onRow)
        mouseClick(row, row.width / 2, row.height / 2, Qt.LeftButton)
        compare(rowModifiers.length, 1)
        compare(rowModifiers[0] & Qt.ControlModifier, 0)
        mouseClick(row, row.width / 2, row.height / 2, Qt.LeftButton, Qt.ControlModifier)
        compare(rowModifiers.length, 2)
        verify((rowModifiers[1] & Qt.ControlModifier) !== 0)
        row.activated.disconnect(onRow)

        row.selectionMode = false
        row.selected = false
        compare(rowCheck.visible, false)
    }

    function test_bulk_bar_selection_and_actions() {
        const countLabel = findChild(bulkBar, "bulkCountLabel")
        verify(countLabel !== null)
        compare(countLabel.text.indexOf("0") >= 0, true)

        const selectAllBtn = findChild(bulkBar, "bulkSelectAllButton")
        const clearBtn = findChild(bulkBar, "bulkClearButton")
        const rateBtn = findChild(bulkBar, "bulkRateButton")
        const watchedBtn = findChild(bulkBar, "bulkWatchedButton")
        const tagBtn = findChild(bulkBar, "bulkTagButton")
        const playlistBtn = findChild(bulkBar, "bulkPlaylistButton")
        const removeBtn = findChild(bulkBar, "bulkRemoveButton")
        const exitBtn = findChild(bulkBar, "bulkExitButton")
        verify(selectAllBtn !== null && clearBtn !== null && rateBtn !== null)
        verify(watchedBtn !== null && tagBtn !== null && playlistBtn !== null)
        verify(removeBtn !== null && exitBtn !== null)

        compare(selectAllBtn.enabled, true)
        compare(clearBtn.enabled, false)
        compare(rateBtn.enabled, false)

        testLib.selectAll()
        tryCompare(testLib, "selectionCount", 3)
        tryVerify(() => countLabel.text.indexOf("3") >= 0)
        compare(selectAllBtn.enabled, false)
        compare(clearBtn.enabled, true)
        compare(rateBtn.enabled, true)
        compare(tagBtn.enabled, true)
        compare(playlistBtn.enabled, true)
        compare(removeBtn.enabled, true)

        let feedbackCount = 0
        const onFeedback = (message, kind) => {
            feedbackCount += 1
            compare(message.length > 0, true)
            compare(kind, "success")
        }
        bulkBar.feedback.connect(onFeedback)
        bulkBar.applyRating(4)
        compare(feedbackCount, 1)
        compare(testLib.selectionCount, 0)
        compare(Number(testLib.get(0).rating), 4)
        bulkBar.feedback.disconnect(onFeedback)

        testLib.selectAll()
        tryCompare(testLib, "selectionCount", 3)
        mouseClick(rateBtn, rateBtn.width / 2, rateBtn.height / 2, Qt.LeftButton)
        const rateMenu = findChild(bulkBar, "bulkRateMenu")
        verify(rateMenu !== null)
        tryCompare(rateMenu, "visible", true)
        rateMenu.close()

        let tagRequests = 0
        let deleteRequests = 0
        let exitRequests = 0
        const onTag = () => { tagRequests += 1 }
        const onDelete = () => { deleteRequests += 1 }
        const onExit = () => { exitRequests += 1 }
        bulkBar.tagRequested.connect(onTag)
        bulkBar.deleteRequested.connect(onDelete)
        bulkBar.exitRequested.connect(onExit)

        mouseClick(tagBtn, tagBtn.width / 2, tagBtn.height / 2, Qt.LeftButton)
        compare(tagRequests, 1)
        mouseClick(removeBtn, removeBtn.width / 2, removeBtn.height / 2, Qt.LeftButton)
        compare(deleteRequests, 1)
        mouseClick(exitBtn, exitBtn.width / 2, exitBtn.height / 2, Qt.LeftButton)
        compare(exitRequests, 1)

        bulkBar.tagRequested.disconnect(onTag)
        bulkBar.deleteRequested.disconnect(onDelete)
        bulkBar.exitRequested.disconnect(onExit)
    }

    function test_bulk_dialogs() {
        testLib.selectAll()
        tryCompare(testLib, "selectionCount", 3)

        dialogs.openBulkTag()
        tryCompare(dialogs, "anyOpen", true)
        const tagDlg = findChild(dialogs, "bulkTagDialog")
        verify(tagDlg !== null)
        tryCompare(tagDlg, "visible", true)
        compare(tagDlg.videoCount, 3)
        const field = findChild(tagDlg, "bulkTagField")
        verify(field !== null)
        field.text = "QMLTest"
        tryVerify(() => tagDlg.confirmEnabled)
        tagDlg.confirmed()
        tryCompare(tagDlg, "visible", false)
        compare(testLib.selectionCount, 0)
        compare(String(testLib.get(0).tags).split(", ").indexOf("QMLTest") >= 0, true)

        testLib.selectAll()
        tryCompare(testLib, "selectionCount", 3)
        dialogs.openDeleteVideos(testLib.selectionCount)
        tryCompare(dialogs, "anyOpen", true)
        const deleteDlg = findChild(dialogs, "bulkDeleteDialog")
        verify(deleteDlg !== null)
        tryCompare(deleteDlg, "visible", true)
        compare(deleteDlg.videoCount, 3)
        deleteDlg.confirmed()
        tryCompare(deleteDlg, "visible", false)
        compare(testLib.selectionCount, 0)
        compare(testLib.matchedCount, 0)
        compare(testLib.totalCount, 0)
    }
}
