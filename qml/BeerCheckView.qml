// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

// The check screen of a beer check (SPEC.MD 3.8): the beer, a big counter with a "+" button, and the tally marks.
// A swipe down counts a beer, like a bar drawn with a pen on a paper check; a long press on the counter takes the
// last beer back.
Item {
    id: root

    required property SessionController sessionController

    // The length of a centimetre of the screen in the pixels of the coordinate system
    readonly property real pixelsPerCm: Screen.pixelDensity * 10
    // The colour of the stroke of the finger: ink on the paper
    readonly property color ink: "#1F2A44"

    // Counts one more beer (after the swipe has been shown, and from the "+" button). The haptic click is not given
    // here: it comes at the moment the beer is accepted (the finger is lifted / the button is pressed).
    function countBeer() {
        root.sessionController.addBeer()
    }

    // Whether the point (in the coordinates of this item) is on the "+" button or in the beer history; a touch there is
    // never the counting gesture (3.8 rule 4, 3.14)
    function isOnButton(point: point): bool {
        return plusButton.contains(plusButton.mapFromItem(root, point))
            || beerHistory.contains(beerHistory.mapFromItem(root, point))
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

            ItemSummary {
                category: ItemCategory.Beer
                name: root.sessionController.beerName
                volumeMl: root.sessionController.beerVolumeMl
                alcohol: root.sessionController.beerAlcohol
                Layout.alignment: root.landscape ? Qt.AlignLeft : Qt.AlignHCenter
                Layout.maximumWidth: parent.width
            }

            RowLayout {
                spacing: 24
                Layout.alignment: Qt.AlignHCenter

                Label {
                    id: counter

                    text: root.sessionController.beerCount
                    font.pixelSize: 88
                    font.bold: true
                    horizontalAlignment: Text.AlignHCenter
                    verticalAlignment: Text.AlignVCenter
                    Layout.minimumWidth: 128
                    Layout.preferredHeight: 112
                    Accessible.ignored: true // the tally sheet below says it (once)

                    // Takes the last beer back (after a confirmation)
                    TapHandler {
                        onLongPressed: {
                            if (root.sessionController.beerCount > 0) {
                                Haptics.longPress()
                                undoDialog.open()
                            }
                        }
                    }
                }

                AddButton {
                    id: plusButton

                    Layout.preferredWidth: 72
                    Layout.preferredHeight: 72
                    icon.width: 40
                    icon.height: 40
                    Accessible.name: qsTr("Add a beer")
                    onClicked: {
                        Haptics.confirm()
                        root.countBeer()
                    }
                }
            }
        }

        TallyMarks {
            count: root.sessionController.beerCount
            checkId: root.sessionController.checkId
            Accessible.name: qsTr("%n beer(s)", "", root.sessionController.beerCount)
            Layout.fillWidth: true
            Layout.fillHeight: true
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

    function fingerDown(point: var) {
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
        confirmText: qsTr("Remove")
        onConfirmed: root.sessionController.removeLastBeer()
    }
}
