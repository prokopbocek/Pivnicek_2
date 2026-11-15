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

    // Counts one more beer (from the swipe and from the "+" button)
    function countBeer() {
        if (root.sessionController.addBeer())
            Haptics.tick()
    }

    // Whether the point (in the coordinates of this item) is on the "+" button
    function isOnButton(point: point): bool {
        return plusButton.contains(plusButton.mapFromItem(root, point))
    }

    ColumnLayout {
        anchors.fill: parent
        anchors.leftMargin: 16 + SafeArea.margins.left
        anchors.rightMargin: 16 + SafeArea.margins.right
        anchors.topMargin: 8
        anchors.bottomMargin: 8
        spacing: 8

        ItemSummary {
            category: ItemCategory.Beer
            name: root.sessionController.beerName
            volumeMl: root.sessionController.beerVolumeMl
            alcohol: root.sessionController.beerAlcohol
            Layout.alignment: Qt.AlignHCenter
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
                Accessible.name: qsTr("%n beer(s)", "", root.sessionController.beerCount)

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
                onClicked: root.countBeer()
            }
        }

        TallyMarks {
            count: root.sessionController.beerCount
            checkId: root.sessionController.checkId
            Layout.fillWidth: true
            Layout.fillHeight: true
        }
    }

    SwipeRecogniser {
        id: recogniser

        pixelsPerCm: root.pixelsPerCm
    }

    // The stroke of the finger while it moves, and for a moment after a counted swipe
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
            duration: 400
            onFinished: stroke.visible = false
        }
    }

    // Takes back the stroke of the finger: the touch is not a swipe (another finger, or the "+" button)
    function abandonStroke() {
        recogniser.cancel()
        fadeOut.stop()
        stroke.visible = false
    }

    Connections {
        target: plusButton

        // A finger on the "+" button while another one draws: the button counts, the swipe does not
        function onDownChanged() {
            if (plusButton.down)
                root.abandonStroke()
        }
    }

    // Passive: the buttons keep their own touches; a swipe that starts on the "+" button is not counted.
    // The first finger draws. The PointHandlers of one parent share the touch points, so this one never gets
    // a second finger; the handler below gets it.
    PointHandler {
        onActiveChanged: {
            if (active) {
                fadeOut.stop()
                recogniser.press(point.pressPosition.x, point.pressPosition.y, Date.now(),
                                 root.isOnButton(point.pressPosition))
                stroke.from = point.pressPosition
                stroke.to = point.pressPosition
                stroke.opacity = 0.75
                stroke.visible = recogniser.isTracking && !root.isOnButton(point.pressPosition)
            } else {
                stroke.to = point.position
                if (recogniser.release(point.position.x, point.position.y, Date.now())) {
                    root.countBeer()
                    fadeOut.start()
                } else {
                    stroke.visible = false
                }
            }
        }

        onPointChanged: {
            if (active && recogniser.isTracking) {
                recogniser.move(point.position.x, point.position.y, Date.now())
                stroke.to = point.position
            }
        }
    }

    // Any other finger makes the touch a gesture with more fingers (a pinch, a palm...): no line, no beer, until
    // all the fingers are lifted
    PointHandler {
        onActiveChanged: {
            if (active) {
                recogniser.extraFingerPressed()
                root.abandonStroke()
            } else {
                recogniser.extraFingerReleased()
            }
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
