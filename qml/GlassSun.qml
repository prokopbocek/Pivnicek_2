// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Shapes

// The weather of the animated glass (SPEC.MD 3.14, 3.17 point 5), shared by all the vessels: a sun in the top right corner of the
// scene of EntryGlass (96 x 80 units) shows the level of the glass. With a full glass it smiles and has all its rays; as the
// content goes the smile turns into a frown and the rays get shorter; under the half clouds come from both sides of the sun,
// and in the end rain and lightning.
Item {
    id: root

    // The state of the glass, 0 (empty) ... 1 (full)
    property real level: 0
    // The sun and the weather are drawn only while it is true (the beer counter is greater than 0)
    property bool weatherVisible: true

    // 1 = a smile, -1 = a frown
    readonly property real smile: (root.level - 0.5) * 2
    // The rays never go (the sun keeps them in all directions), they only get shorter
    readonly property real rayLength: 1.5 + 4 * root.level
    // 0 = no clouds (the half of the glass and more) ... 1 = the sun is covered (the last phase, 15 % of the glass)
    readonly property real storm: Math.max(0, Math.min(1, (0.5 - root.level) / 0.35))
    // The first cloud comes at once, the second one later; both come closer to the sun as the storm grows
    readonly property real firstCloud: root.storm
    readonly property real secondCloud: Math.max(0, Math.min(1, (root.storm - 0.3) / 0.7))
    readonly property real rainAmount: Math.max(0, Math.min(1, (0.3 - root.level) / 0.1))
    readonly property bool lightning: root.level < 0.15
    // Light grey clouds that turn dark as the glass empties
    readonly property color cloudColor: Qt.rgba(0.69 - 0.3 * root.storm, 0.75 - 0.27 * root.storm,
                                                0.78 - 0.2 * root.storm, 1)

    width: 96
    height: 80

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

    // The sun in the top right corner
    Item {
        id: sun

        visible: root.weatherVisible
        x: 79
        y: 15
        // The clouds cover it in the last phase
        opacity: 1 - Math.max(0, Math.min(1, (root.storm - 0.8) / 0.2))

        // The rays go in all 8 directions; they get shorter as the glass empties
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

        // The mouth: a smile with a full glass, a straight line at the half, a frown below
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

    // The clouds: below the half of the glass the first one comes from the left of the sun and the second one from the
    // right, both at the height of the sun and far from it; they come closer as the content goes, until they cover the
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
