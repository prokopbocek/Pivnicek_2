// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Layouts

// The check screen of a beer check (SPEC.MD 3.8, 3.14): the entry area (the beer with its counter and the glass), and
// the tally marks and the total of the check.
// A swipe down counts a beer, like a bar drawn with a pen on a paper check; a long press on the counter takes the
// last beer back.
Item {
    id: root

    required property SessionController sessionController

    // The glass was touched: the owner opens the check editing dialog (SPEC.MD 3.14)
    signal editRequested()

    // The length of a centimetre of the screen in the pixels of the coordinate system
    readonly property real pixelsPerCm: Screen.pixelDensity * 10
    // The colour of the stroke of the finger: ink on the paper
    readonly property color ink: "#1F2A44"

    // Counts one more beer (after the swipe has been shown, and from the "+" button). The haptic click is not given
    // here: it comes at the moment the beer is accepted (the finger is lifted / the button is pressed).
    function countBeer() {
        root.sessionController.addBeer()
    }

    // Whether the list of the standard entries under the primary entry is unfolded (not stored, SPEC.MD 3.14). It and the
    // unfolded beer history are not shown together: the one opened last wins.
    property bool entriesUnfolded: false

    // Whether the point (in the coordinates of this item) is on a button of the entry area, in the unfolded list of the
    // standard entries or in the beer history; a touch there is never the counting gesture (3.8 rule 4, 3.14)
    function isOnButton(point: point): bool {
        return entryArea.isOnButton(entryArea.mapFromItem(root, point))
            || (entryList.visible && entryList.contains(entryList.mapFromItem(root, point)))
            || beerHistory.contains(beerHistory.mapFromItem(root, point))
            || (beerTotal.visible && beerTotal.contains(beerTotal.mapFromItem(root, point)))
    }

    // In landscape the beer and the counter are on the left and the tally takes the whole height on the right
    // (below each other the sheet would be only one or two rows high)
    readonly property bool landscape: width > height

    GridLayout {
        anchors.fill: parent
        anchors.leftMargin: 16 + SafeArea.margins.left
        anchors.rightMargin: 16 + SafeArea.margins.right
        anchors.topMargin: 8
        anchors.bottomMargin: 16 + beerHistory.rowHeight // the folded beer history is below the tally
        columns: root.landscape ? 2 : 1
        columnSpacing: 16
        rowSpacing: 8

        ColumnLayout {
            spacing: 8
            Layout.alignment: Qt.AlignTop
            Layout.fillWidth: !root.landscape
            Layout.preferredWidth: root.landscape ? Math.min(320, root.width * 0.35) : -1

            BeerEntryArea {
                id: entryArea

                sessionController: root.sessionController
                entriesUnfolded: root.entriesUnfolded
                Layout.fillWidth: true
                Layout.fillHeight: false
                onEntriesToggleRequested: root.entriesUnfolded = !root.entriesUnfolded
                onIncrementRequested: root.countBeer()
                onDecrementRequested: undoDialog.open()
                onEditRequested: root.editRequested()
            }
        }

        TallyMarks {
            id: tally

            marks: root.sessionController.tallyMarks
            reservedBottom: beerTotal.strip
            Accessible.name: qsTr("%n mark(s)", "", tally.count)
            Layout.fillWidth: true
            Layout.fillHeight: true

            // The total of the check at the bottom right of the sheet (3.17 point 9); the marks stay above it
            BeerTotal {
                id: beerTotal

                anchors.right: parent.right
                anchors.bottom: parent.bottom
                anchors.rightMargin: beerTotal.margin
                anchors.bottomMargin: beerTotal.margin
                checkId: root.sessionController.checkId
                text: root.sessionController.hasBeerTotal && NumberFormat.revision >= 0
                      ? NumberFormat.number(root.sessionController.beerTotal, 2) : ""
            }
        }
    }

    // The standard entries under the entry area (the primary entry, its glass and the values); unfolded it covers the tally.
    // Its place is that of the entry area in the layout above: the same left edge and width, below it.
    StandardEntryList {
        id: entryList

        x: 16 + SafeArea.margins.left
        y: 8 + entryArea.height
        width: entryArea.width
        entries: root.sessionController.standardEntries
        unfolded: root.entriesUnfolded
        maximumHeight: Math.max(0, root.height - entryList.y - 16 - beerHistory.rowHeight)
    }

    onEntriesUnfoldedChanged: {
        if (root.entriesUnfolded)
            beerHistory.fold()
    }

    Connections {
        target: beerHistory

        function onUnfoldedChanged() {
            if (beerHistory.unfolded)
                root.entriesUnfolded = false
        }
    }

    // Nothing to show: no standard entry left (the editing dialog removed them), or another check
    Connections {
        target: root.sessionController.standardEntries

        function onCountChanged() {
            if (root.sessionController.standardEntries.count === 0)
                root.entriesUnfolded = false
        }
    }

    Connections {
        target: root.sessionController

        function onChanged() {
            if (!root.sessionController.beerCheck)
                root.entriesUnfolded = false
        }
    }

    // The beer records; unfolded it covers the tally up to the middle of the screen
    BeerHistory {
        id: beerHistory

        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        anchors.leftMargin: 16 + SafeArea.margins.left
        anchors.rightMargin: 16 + SafeArea.margins.right
        anchors.bottomMargin: 8
        history: root.sessionController.beerHistory
        maximumHeight: root.height / 2
    }

    SwipeRecogniser {
        id: recogniser

        pixelsPerCm: root.pixelsPerCm
    }

    // The number of the fingers on the screen, and whether there were more than one since the last finger-free moment
    property int fingers: 0
    property bool multiTouch: false
    // A counted swipe: the beer is added to the tally when the line has been shown for a moment
    property bool beerPending: false

    // The line of an accepted swipe, shown for a moment before the beer is moved to the tally
    Rectangle {
        id: stroke

        property point from
        property point to

        x: from.x
        y: from.y - height / 2
        width: Math.hypot(to.x - from.x, to.y - from.y)
        height: 5
        radius: height / 2
        color: root.ink
        opacity: 0.75
        visible: false
        transformOrigin: Item.Left
        rotation: Math.atan2(to.y - from.y, to.x - from.x) * 180 / Math.PI

        NumberAnimation on opacity {
            id: fadeOut

            running: false
            from: 0.75
            to: 0
            duration: 250
            onFinished: {
                stroke.visible = false
                root.commitBeer()
            }
        }
    }

    // Moves the beer of the last accepted swipe to the tally (at once, if the next touch comes first)
    function commitBeer() {
        if (root.beerPending) {
            root.beerPending = false
            root.countBeer()
        }
    }

    // A touch anywhere outside the unfolded list of the standard entries folds it; the row of the primary entry is the
    // exception, it unfolds and folds the list itself (3.14)
    function foldEntriesOnTouchOutside(point: point) {
        if (!root.entriesUnfolded)
            return
        if (entryList.contains(entryList.mapFromItem(root, point)) || entryArea.isOnEntryToggle(entryArea.mapFromItem(root, point)))
            return
        root.entriesUnfolded = false
    }

    function fingerDown(point: var) {
        root.foldEntriesOnTouchOutside(point.pressPosition)
        fadeOut.stop()
        stroke.visible = false
        root.commitBeer()
        root.fingers++
        if (root.fingers > 1) {
            root.multiTouch = true
            recogniser.cancel()
        } else {
            recogniser.press(point.pressPosition.x, point.pressPosition.y, Date.now(),
                             root.isOnButton(point.pressPosition))
        }
    }

    function fingerMoved(point: var) {
        recogniser.move(point.position.x, point.position.y, Date.now())
    }

    function fingerUp(point: var) {
        if (root.fingers <= 0)
            return
        root.fingers--
        if (root.fingers > 0) {
            return
        }
        const wasMultiTouch = root.multiTouch
        root.multiTouch = false
        if (!wasMultiTouch && recogniser.release(point.position.x, point.position.y, Date.now())) {
            stroke.from = point.pressPosition
            stroke.to = point.position
            stroke.opacity = 0.75
            stroke.visible = true
            Haptics.confirm() // the swipe is accepted now, not after the fade
            root.beerPending = true
            fadeOut.start()
        } else {
            recogniser.cancel()
        }
    }

    // Two passive handlers: PointHandlers of one parent share the touch points, so a second finger goes to the other
    // one. They are equal (it does not matter which one gets which finger); the buttons keep their own touches.
    // Only the touch screen counts: the mouse wheel (the emulator, a connected mouse) is not a finger and must never
    // count a beer (SPEC.MD 3.8 rule 4).
    PointHandler {
        acceptedDevices: PointerDevice.TouchScreen
        onActiveChanged: {
            if (active)
                root.fingerDown(point)
            else
                root.fingerUp(point)
        }
        onPointChanged: {
            if (active)
                root.fingerMoved(point)
        }
    }

    PointHandler {
        acceptedDevices: PointerDevice.TouchScreen
        onActiveChanged: {
            if (active)
                root.fingerDown(point)
            else
                root.fingerUp(point)
        }
        onPointChanged: {
            if (active)
                root.fingerMoved(point)
        }
    }

    ConfirmDialog {
        id: undoDialog

        title: qsTr("Remove last beer")
        message: qsTr("Do you want to take the last beer back from the counter?")
        onConfirmed: root.sessionController.removeLastBeer()
    }
}
