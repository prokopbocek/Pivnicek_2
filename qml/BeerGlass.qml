// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Shapes

// The animated beer mug of the beer check (SPEC.MD 3.14): the content has 20 states, 19 (full) right after a beer and 0
// (empty) after the average beer consumption time. The state is a function of the time of the last beer (BeerFill), so
// it is right after a restart; it is refreshed when it changes, not every frame. A sun in the top right corner shows the
// state as the weather: with a full mug it smiles and has all its rays; as the beer goes the smile turns into a frown and
// the rays go; under the half clouds come from both sides of the sun, and in the end rain and lightning.
Item {
    id: root

    // The time of the last beer record in milliseconds since the epoch; negative = no record (an empty glass)
    property real lastBeerAt: -1
    // The average beer consumption time in minutes
    property real averageMinutes: 30
    // The beer counter of the check: the sun and the weather are drawn only while it is greater than 0 (SPEC.MD 3.14)
    property int beerCount: 0
    readonly property bool weatherVisible: root.beerCount > 0

    // 0 (empty) ... 19 (full)
    property int fillState: 0
    readonly property int fillPercent: Math.round(root.fillState * 100 / BeerFill.maxState)
    // 0 ... 1
    readonly property real level: root.fillState / BeerFill.maxState

    // The level that is drawn: it follows the state with a short animation
    property real shownLevel: root.level

    Behavior on shownLevel {
        NumberAnimation {
            duration: 250
            easing.type: Easing.OutCubic
        }
    }

    // The scene is drawn in units of 96 x 80 (the mug is 64 x 80 of it) and scaled. The mug is a bellied "puclak": the
    // body bulges in the middle, its outline is the centre line of the stroke (mugTop ... mugBottom) and the beer fills
    // the interior (interiorTop ... interiorBottom) following the same outline.
    readonly property real scaleFactor: root.height / 80
    readonly property real interiorTop: 18
    readonly property real interiorBottom: 70
    readonly property real mugTop: 16
    readonly property real mugBottom: 72
    readonly property real mugCenter: 25
    readonly property real strokeWidth: 2.5
    readonly property color strokeColor: "#A06A00"
    readonly property list<point> bodyOutline: {
        const outline = root.slice(root.mugTop, root.mugBottom, 0)
        outline.push(outline[0])
        return outline
    }
    readonly property real beerTop: root.interiorBottom - (root.interiorBottom - root.interiorTop) * root.shownLevel
    readonly property list<point> beerShape: root.slice(root.beerTop, root.mugBottom - 0.5, 0.6)
    // The foam melts as the beer goes: full with a full mug, gone at the half of it
    readonly property real foam: Math.max(0, Math.min(1, (root.shownLevel - 0.5) * 2))
    readonly property list<point> foamShape: root.slice(root.beerTop, Math.min(root.beerTop + 6 * root.foam, root.mugBottom - 0.5), 0.6)

    // The weather: how much of each part is shown
    readonly property real smile: (root.level - 0.5) * 2 // 1 = a smile, -1 = a frown
    // The rays never go (the sun keeps them in all directions), they only get shorter
    readonly property real rayLength: 1.5 + 4 * root.level
    // 0 = no clouds (the half of the mug and more) ... 1 = the sun is covered (the last phase, 15 % of the mug)
    readonly property real storm: Math.max(0, Math.min(1, (0.5 - root.level) / 0.35))
    // The first cloud comes at once, the second one later; both come closer to the sun as the storm grows
    readonly property real firstCloud: root.storm
    readonly property real secondCloud: Math.max(0, Math.min(1, (root.storm - 0.3) / 0.7))
    readonly property real rainAmount: Math.max(0, Math.min(1, (0.3 - root.level) / 0.1))
    readonly property bool lightning: root.level < 0.15
    // Light grey clouds that turn dark as the mug empties
    readonly property color cloudColor: Qt.rgba(0.69 - 0.3 * root.storm, 0.75 - 0.27 * root.storm,
                                                0.78 - 0.2 * root.storm, 1)

    // The half width of the body at the height y (the bulge of the belly and the rounded bottom)
    function halfWidth(y: real): real {
        const t = Math.max(0, Math.min(1, (y - root.mugTop) / (root.mugBottom - root.mugTop)))
        let width = 13 + t + 7 * Math.sin(Math.PI * t)
        const corner = 6
        const dy = Math.min(y, root.mugBottom) - (root.mugBottom - corner)
        if (dy > 0)
            width -= corner - Math.sqrt(corner * corner - dy * dy)
        return width
    }

    // The outline of the body between two heights, a little inside of it by the inset: down the left side, up the right one
    function slice(yTop: real, yBottom: real, inset: real): list<point> {
        const points = []
        const steps = Math.max(2, Math.ceil((yBottom - yTop) / 0.6))
        for (let i = 0; i <= steps; ++i) {
            const y = yTop + (yBottom - yTop) * i / steps
            points.push(Qt.point(root.mugCenter - root.halfWidth(y) + inset, y))
        }
        for (let i = steps; i >= 0; --i) {
            const y = yTop + (yBottom - yTop) * i / steps
            points.push(Qt.point(root.mugCenter + root.halfWidth(y) - inset, y))
        }
        return points
    }

    // A line on the glass at the fraction side (-1 left edge ... 1 right edge) of the half width, following the bulge
    function rib(side: real): list<point> {
        const points = []
        for (let y = 30; y <= 62; y += 2)
            points.push(Qt.point(root.mugCenter + side * (root.halfWidth(y) - 3.5), y))
        return points
    }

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

    // A cloud that comes from a far place (approach 0) to the place over the sun (approach 1)
    component Cloud: Item {
        id: cloud

        property real approach: 0
        property real farX: 0
        property real farY: 0
        property real nearX: 0
        property real nearY: 0
        property real cloudSize: 1
        property color color: "grey"

        x: cloud.farX + (cloud.nearX - cloud.farX) * cloud.approach
        y: cloud.farY + (cloud.nearY - cloud.farY) * cloud.approach
        scale: cloud.cloudSize
        transformOrigin: Item.TopLeft
        opacity: Math.min(1, cloud.approach * 4)
        visible: cloud.opacity > 0

        Rectangle { x: 0; y: 8; width: 26; height: 8; radius: 4; color: cloud.color }
        Rectangle { x: 3; y: 3; width: 11; height: 11; radius: 5.5; color: cloud.color }
        Rectangle { x: 10; y: 0; width: 14; height: 14; radius: 7; color: cloud.color }
    }

    Item {
        id: scene

        width: 96
        height: 80
        scale: root.scaleFactor
        transformOrigin: Item.TopLeft

        // The handle, behind the body
        Shape {
            preferredRendererType: Shape.CurveRenderer

            ShapePath {
                strokeColor: root.strokeColor
                strokeWidth: root.strokeWidth
                fillColor: "transparent"
                capStyle: ShapePath.RoundCap
                startX: root.mugCenter + root.halfWidth(28) - 1
                startY: 28

                PathCubic {
                    x: root.mugCenter + root.halfWidth(58) - 1
                    y: 58
                    control1X: root.mugCenter + root.halfWidth(28) + 19
                    control1Y: 24
                    control2X: root.mugCenter + root.halfWidth(58) + 19
                    control2Y: 62
                }
            }
        }

        // The glass: the shading of the curved body is across its whole height, empty or full
        Shape {
            preferredRendererType: Shape.CurveRenderer

            ShapePath {
                strokeColor: "transparent"
                fillGradient: LinearGradient {
                    x1: root.mugCenter - 20
                    y1: 0
                    x2: root.mugCenter + 20
                    y2: 0

                    GradientStop { position: 0; color: "#30A06A00" }
                    GradientStop { position: 0.3; color: "#40FFFFFF" }
                    GradientStop { position: 0.65; color: "#0AFFFFFF" }
                    GradientStop { position: 1; color: "#38A06A00" }
                }

                PathPolyline { path: root.bodyOutline }
            }
        }

        // The beer in the interior of the mug, shaded like a cylinder: darker at the edges, a highlight on the left
        Shape {
            visible: root.fillState > 0
            preferredRendererType: Shape.CurveRenderer

            ShapePath {
                strokeColor: "transparent"
                fillGradient: LinearGradient {
                    x1: root.mugCenter - 20
                    y1: 0
                    x2: root.mugCenter + 20
                    y2: 0

                    GradientStop { position: 0; color: "#D08F00" }
                    GradientStop { position: 0.3; color: "#FFC72E" }
                    GradientStop { position: 0.6; color: "#F5B301" }
                    GradientStop { position: 1; color: "#C98400" }
                }

                PathPolyline { path: root.beerShape }
            }
        }

        // The ribs of the beer icon: reflections that follow the curve of the glass, also when it is (half) empty
        Repeater {
            model: [-0.62, -0.08, 0.5]

            Shape {
                id: ribShape

                required property real modelData

                preferredRendererType: Shape.CurveRenderer

                ShapePath {
                    strokeColor: "#CCFFE9A6"
                    strokeWidth: 2.4
                    fillColor: "transparent"
                    capStyle: ShapePath.RoundCap

                    PathPolyline { path: root.rib(ribShape.modelData) }
                }
            }
        }

        // The foam: a cap on the beer with bubbles on its top that rise above the rim when the mug is full; it melts away
        // before the half of the mug
        Item {
            visible: root.fillState > 0 && root.foam > 0

            Shape {
                preferredRendererType: Shape.CurveRenderer

                ShapePath {
                    strokeColor: "transparent"
                    fillColor: "#FFF8E1"

                    PathPolyline { path: root.foamShape }
                }
            }
            Repeater {
                model: [{"x": -10.5, "d": 9}, {"x": -1, "d": 12}, {"x": 9.5, "d": 11}, {"x": 12, "d": 6}]

                Rectangle {
                    id: bubble

                    required property var modelData
                    readonly property real size: bubble.modelData.d * root.foam

                    x: root.mugCenter + bubble.modelData.x * root.halfWidth(root.beerTop) / 15 - bubble.size / 2
                    y: Math.min(root.beerTop + 0.5, 70.5 - bubble.size / 2) - bubble.size / 2
                    width: bubble.size
                    height: bubble.size
                    radius: bubble.size / 2
                    color: "#FFF8E1"
                }
            }
        }

        // The outline of the body, over the beer
        Shape {
            preferredRendererType: Shape.CurveRenderer

            ShapePath {
                strokeColor: root.strokeColor
                strokeWidth: root.strokeWidth
                fillColor: "transparent"
                joinStyle: ShapePath.RoundJoin

                PathPolyline { path: root.bodyOutline }
            }
        }

        // The sun in the top right corner
        Item {
            id: sun

            visible: root.weatherVisible
            x: 79
            y: 15
            // The clouds cover it in the last phase
            opacity: 1 - Math.max(0, Math.min(1, (root.storm - 0.8) / 0.2))

            // The rays go in all 8 directions; they get shorter as the beer goes
            Repeater {
                model: 8

                Item {
                    id: ray

                    required property int index

                    rotation: ray.index * 45

                    Rectangle {
                        x: -1
                        y: -10 - root.rayLength
                        width: 2
                        height: root.rayLength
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

        // The clouds: below the half of the mug the first one comes from the left of the sun and the second one from the
        // right, both at the height of the sun and far from it; they come closer as the beer goes, until they cover the
        // sun in the last phase (with the lightning). The clipping keeps them inside the picture, so the right one slides in
        // from its edge.
        Item {
            visible: root.weatherVisible
            width: 96
            height: 80
            clip: true

            Cloud {
                approach: root.firstCloud
                farX: 40
                farY: 9
                nearX: 59
                nearY: 6
                cloudSize: 1.05
                color: root.cloudColor
            }
            Cloud {
                approach: root.secondCloud
                farX: 94
                farY: 12
                nearX: 70
                nearY: 9
                cloudSize: 1
                color: Qt.darker(root.cloudColor, 1.12)
            }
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
                visible: root.rainAmount > 0 && root.weatherVisible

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

            visible: root.lightning && root.weatherVisible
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
