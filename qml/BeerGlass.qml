// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

pragma ComponentBehavior: Bound

import QtQuick

// The animated beer glass of the beer check (SPEC.MD 3.14): the content has 20 states, 19 (full) right after a beer
// and 0 (empty) after the average beer consumption time. The state is a function of the time of the last beer
// (BeerFill), so it is right after a restart; it is refreshed when it changes, not every frame.
Item {
    id: root

    // The time of the last beer record in milliseconds since the epoch; negative = no record (an empty glass)
    property real lastBeerAt: -1
    // The average beer consumption time in minutes
    property real averageMinutes: 30

    // 0 (empty) ... 19 (full)
    property int fillState: 0
    readonly property int fillPercent: Math.round(root.fillState * 100 / BeerFill.maxState)

    // The drawing (resources/icons/beer_glass.svg, 64 x 80) and the interior of the glass in its coordinates
    readonly property real scaleFactor: root.height / 80
    readonly property real interiorTop: 11
    readonly property real interiorBottom: 69
    readonly property real interiorLeft: 12
    readonly property real interiorRight: 42

    implicitWidth: 64 * root.scaleFactor
    implicitHeight: 96

    Accessible.role: Accessible.Graphic
    Accessible.name: qsTr("Beer glass, %1 % full").arg(root.fillPercent)

    function update() {
        if (root.lastBeerAt < 0) {
            root.fillState = 0
            refresh.stop()
            return
        }
        const elapsed = Date.now() - root.lastBeerAt
        root.fillState = BeerFill.state(elapsed, root.averageMinutes)
        const wait = BeerFill.msToNextChange(elapsed, root.averageMinutes)
        if (wait > 0) {
            refresh.interval = wait
            refresh.restart()
        } else {
            refresh.stop()
        }
    }

    onLastBeerAtChanged: root.update()
    onAverageMinutesChanged: root.update()
    Component.onCompleted: root.update()

    // Wakes at the moment of the next change of the state
    Timer {
        id: refresh

        onTriggered: root.update()
    }

    // The beer
    Rectangle {
        id: beer

        x: root.interiorLeft * root.scaleFactor
        width: (root.interiorRight - root.interiorLeft) * root.scaleFactor
        height: (root.interiorBottom - root.interiorTop) * root.scaleFactor * root.fillState / BeerFill.maxState
        y: root.interiorBottom * root.scaleFactor - height
        visible: root.fillState > 0
        color: "#F5B301"
        bottomLeftRadius: 4 * root.scaleFactor
        bottomRightRadius: 4 * root.scaleFactor

        Behavior on height {
            NumberAnimation {
                duration: 250
                easing.type: Easing.OutCubic
            }
        }

        // The foam on top of the beer
        Rectangle {
            width: parent.width
            height: Math.min(6 * root.scaleFactor, parent.height)
            color: "#FFF8E1"
            topLeftRadius: 2 * root.scaleFactor
            topRightRadius: 2 * root.scaleFactor
        }
    }

    Image {
        width: 64 * root.scaleFactor
        height: root.height
        source: Icons.beerGlass
        sourceSize: Qt.size(width, height)
    }
}
