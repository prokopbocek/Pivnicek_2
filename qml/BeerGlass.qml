// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Shapes

// The animated beer mug of the beer check (SPEC.MD 3.14): the content has 20 states, 19 (full) right after a beer and 0
// (empty) after the average beer consumption time. The state is a function of the time of the last beer (BeerFill), so
// it is right after a restart; it is refreshed when it changes, not every frame. A sun in the top right corner shows the
// state as the weather: with a full mug it smiles and has all its rays; as the beer goes the smile turns into a frown and
// the rays go; under the half clouds come, and in the end rain and lightning.
Item {
    id: root

    // The time of the last beer record in milliseconds since the epoch; negative = no record (an empty glass)
    property real lastBeerAt: -1
    // The average beer consumption time in minutes
    property real averageMinutes: 30

    // 0 (empty) ... 19 (full)
    property int fillState: 0
    readonly property int fillPercent: Math.round(root.fillState * 100 / BeerFill.maxState)
    // 0 ... 1
    readonly property real level: root.fillState / BeerFill.maxState

    // The scene is drawn in units of 96 x 80 (the mug, resources/icons/beer_glass.svg, is 64 x 80 of it) and scaled
    readonly property real scaleFactor: root.height / 80
    readonly property real interiorTop: 18
    readonly property real interiorBottom: 70
    readonly property real interiorLeft: 10
    readonly property real interiorRight: 40

    // The weather: how much of each part is shown
    readonly property real smile: (root.level - 0.5) * 2 // 1 = a smile, -1 = a frown
    readonly property int rayCount: root.fillState === 0 ? 0 : Math.max(1, Math.round(root.level * 8))
    readonly property real cloudAmount: Math.max(0, Math.min(1, (0.5 - root.level) / 0.2))
    readonly property real smallCloudAmount: Math.max(0, Math.min(1, (0.35 - root.level) / 0.15))
    readonly property real rainAmount: Math.max(0, Math.min(1, (0.3 - root.level) / 0.1))
    readonly property bool lightning: root.level < 0.15
    // Light grey clouds that turn dark as the mug empties
    readonly property color cloudColor: Qt.rgba(0.69 - 0.3 * root.cloudAmount, 0.75 - 0.27 * root.cloudAmount,
                                                0.78 - 0.2 * root.cloudAmount, 1)

    implicitWidth: 96 * root.scaleFactor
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

    Item {
        id: scene

        width: 96
        height: 80
        scale: root.scaleFactor
        transformOrigin: Item.TopLeft

        // The beer in the interior of the mug
        Rectangle {
            id: beer

            x: root.interiorLeft
            width: root.interiorRight - root.interiorLeft
            height: (root.interiorBottom - root.interiorTop) * root.level
            y: root.interiorBottom - height
            visible: root.fillState > 0
            color: "#F5B301"
            bottomLeftRadius: 4
            bottomRightRadius: 4
            clip: true

            Behavior on height {
                NumberAnimation {
                    duration: 250
                    easing.type: Easing.OutCubic
                }
            }

            // The ribs of the beer icon
            Repeater {
                model: 3

                Rectangle {
                    required property int index

                    x: 5 + index * 8
                    y: 9
                    width: 2.4
                    height: 28
                    radius: 1.2
                    color: "#FFD866"
                }
            }
        }

        // The foam: a cap on the beer with bubbles on its top that rise above the rim when the mug is full
        Item {
            x: root.interiorLeft
            y: beer.y - 3
            width: beer.width
            height: 9
            visible: root.fillState > 0

            Rectangle {
                y: 3
                width: parent.width
                height: 6
                color: "#FFF8E1"
                bottomLeftRadius: 1
                bottomRightRadius: 1
            }
            Repeater {
                model: [{"x": 0, "d": 9}, {"x": 8, "d": 12}, {"x": 19, "d": 11}, {"x": 24, "d": 6}]

                Rectangle {
                    required property var modelData

                    x: modelData.x
                    y: 3.5 - modelData.d / 2
                    width: modelData.d
                    height: modelData.d
                    radius: modelData.d / 2
                    color: "#FFF8E1"
                }
            }
        }

        Image {
            width: 64
            height: 80
            source: Icons.beerGlass
            sourceSize: Qt.size(256, 320)
        }

        // The sun in the top right corner
        Item {
            id: sun

            x: 79
            y: 15

            // The rays are taken away alternately, so that the sun stays symmetric
            Repeater {
                model: [0, 4, 2, 6, 1, 5, 3, 7]

                Item {
                    id: ray

                    required property int index
                    required property int modelData

                    visible: ray.index < root.rayCount
                    rotation: ray.modelData * 45

                    Rectangle {
                        x: -1
                        y: -15
                        width: 2
                        height: 5
                        radius: 1
                        color: "#E69500"
                    }
                }
            }

            Rectangle {
                x: -8
                y: -8
                width: 16
                height: 16
                radius: 8
                color: "#FFC928"
                border.color: "#C77F00"
                border.width: 1.2

                // The eyes
                Repeater {
                    model: [5, 9.5]

                    Rectangle {
                        required property real modelData

                        x: modelData
                        y: 5
                        width: 2
                        height: 2.4
                        radius: 1
                        color: "#5A3A00"
                    }
                }
            }

            // The mouth: a smile with a full mug, a straight line at the half, a frown below
            Shape {
                preferredRendererType: Shape.CurveRenderer

                ShapePath {
                    strokeColor: "#5A3A00"
                    strokeWidth: 1.3
                    fillColor: "transparent"
                    capStyle: ShapePath.RoundCap
                    startX: -3.8
                    startY: 3.2

                    PathQuad {
                        x: 3.8
                        y: 3.2
                        controlX: 0
                        controlY: 3.2 + 4.2 * root.smile
                    }
                }
            }
        }

        // The clouds: under the half of the mug a cloud covers the sun, under a third another one comes
        Item {
            x: 64
            y: 9
            opacity: root.smallCloudAmount
            visible: opacity > 0

            Rectangle { x: 0; y: 6; width: 20; height: 7; radius: 3.5; color: root.cloudColor }
            Rectangle { x: 3; y: 1; width: 10; height: 10; radius: 5; color: root.cloudColor }
            Rectangle { x: 9; y: 3; width: 8; height: 8; radius: 4; color: root.cloudColor }
        }
        Item {
            x: 66
            y: 20
            opacity: root.cloudAmount
            visible: opacity > 0

            Rectangle { x: 0; y: 8; width: 28; height: 8; radius: 4; color: root.cloudColor }
            Rectangle { x: 3; y: 3; width: 11; height: 11; radius: 5.5; color: root.cloudColor }
            Rectangle { x: 11; y: 0; width: 14; height: 14; radius: 7; color: root.cloudColor }
        }

        // The rain falls from the cloud while the animation is visible
        Repeater {
            model: 5

            Rectangle {
                id: drop

                required property int index

                x: 69 + index * 5.5
                y: 32
                width: 1.6
                height: 5
                radius: 0.8
                color: "#4FC3F7"
                opacity: root.rainAmount
                visible: root.rainAmount > 0

                NumberAnimation on y {
                    from: 30 + (drop.index % 2) * 3
                    to: 62
                    duration: 650 + (drop.index % 3) * 130
                    loops: Animation.Infinite
                    running: drop.visible && root.visible
                }
            }
        }

        // The lightning flashes
        Shape {
            id: bolt

            visible: root.lightning
            preferredRendererType: Shape.CurveRenderer

            ShapePath {
                strokeColor: "#F57F17"
                strokeWidth: 0.8
                fillColor: "#FFEB3B"
                joinStyle: ShapePath.RoundJoin
                startX: 80
                startY: 26

                PathLine { x: 74; y: 40 }
                PathLine { x: 79; y: 40 }
                PathLine { x: 76; y: 52 }
                PathLine { x: 87; y: 35 }
                PathLine { x: 81.5; y: 35 }
                PathLine { x: 85; y: 26 }
                PathLine { x: 80; y: 26 }
            }

            SequentialAnimation on opacity {
                loops: Animation.Infinite
                running: bolt.visible && root.visible

                NumberAnimation { to: 1; duration: 80 }
                PauseAnimation { duration: 200 }
                NumberAnimation { to: 0.15; duration: 120 }
                PauseAnimation { duration: 900 }
            }
        }
    }
}
