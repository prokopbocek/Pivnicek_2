// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Shapes

// The loading animation that covers the window when the application starts: the beer level rises from 20 % of the
// screen (1.5 s, the beer sloshes and bubbles), jumps to 70 % (2 s) and then rises to the top (1 s), so that it looks like
// a slow loading. Then it fades out and is removed. It takes the touches while it is shown.
Item {
    id: root

    // The name of the application, written over the beer
    property string title: ""

    // The part of the screen that the beer fills, 0 ... 1
    property real level: 0.2
    // The phase of the waves in radians
    property real phase: 0

    readonly property real surfaceY: root.height * (1 - root.level)
    readonly property real waveAmplitude: 7
    readonly property int wavePoints: 25

    // Whether the animation has finished
    readonly property bool finished: fade.finished

    // The points of the surface of the beer for the given phase shift
    function wave(shift: real): var {
        const points = []
        for (let i = 0; i < root.wavePoints; ++i) {
            const x = root.width * i / (root.wavePoints - 1)
            const y = root.surfaceY + root.waveAmplitude * Math.sin(x / root.width * 4 * Math.PI + root.phase + shift)
            points.push(Qt.point(x, y))
        }
        return points
    }

    Accessible.role: Accessible.Pane
    Accessible.name: qsTr("Loading")

    Rectangle {
        anchors.fill: parent
        color: Style.dark ? "#1C1B1F" : "#FFF8E1"
    }

    // The beer
    Shape {
        anchors.fill: parent
        preferredRendererType: Shape.CurveRenderer

        ShapePath {
            strokeColor: "transparent"
            fillGradient: LinearGradient {
                x1: 0
                y1: root.surfaceY
                x2: 0
                y2: root.height
                GradientStop { position: 0; color: "#F5B301" }
                GradientStop { position: 1; color: "#E08A00" }
            }

            PathPolyline {
                path: root.wave(0).concat([Qt.point(root.width, root.height), Qt.point(0, root.height)])
            }
        }

        // The foam on the surface, with a shadow so that it can be seen on the cream background
        ShapePath {
            strokeColor: "#D9A400"
            strokeWidth: 13
            capStyle: ShapePath.RoundCap
            joinStyle: ShapePath.RoundJoin
            fillColor: "transparent"

            PathPolyline {
                path: root.wave(0.8)
            }
        }
        ShapePath {
            strokeColor: "#FFFFFF"
            strokeWidth: 9
            capStyle: ShapePath.RoundCap
            joinStyle: ShapePath.RoundJoin
            fillColor: "transparent"

            PathPolyline {
                path: root.wave(0.8)
            }
        }
    }

    // The bubbles rise in the beer
    Repeater {
        model: 20

        Rectangle {
            id: bubble

            required property int index

            // How far the bubble has risen: 0 = the bottom of the screen, 1 = the surface
            property real progress: 0
            readonly property real size: 4 + (index * 7) % 7

            x: (index * 47 % 100) / 100 * (root.width - bubble.size)
            y: root.height - (root.height - root.surfaceY) * bubble.progress
            width: bubble.size
            height: bubble.size
            radius: bubble.size / 2
            color: "#FFF8E1"
            opacity: 0.55 * (1 - bubble.progress * bubble.progress)
            visible: bubble.progress > 0

            NumberAnimation on progress {
                from: 0
                to: 1
                duration: 1400 + (bubble.index % 5) * 350
                loops: Animation.Infinite
                running: !fade.finished
            }
        }
    }

    Label {
        id: titleLabel

        // Over the beer (amber) the text is dark in both themes, above it the colour of the theme (contrast, milestone 8)
        readonly property bool overBeer: root.surfaceY < titleLabel.y + titleLabel.height / 2

        anchors.horizontalCenter: parent.horizontalCenter
        y: root.height * 0.12
        text: root.title
        font.pixelSize: 32
        font.bold: true
        color: titleLabel.overBeer ? "#3E2A00" : (Style.dark ? "#FFD866" : "#5D4300")
    }

    // Takes the touches until the animation is over
    MouseArea {
        anchors.fill: parent
        enabled: root.visible
    }

    // 1.5 s at 20 %, 2 s at 70 % (reached with a jump), 1 s to the top
    SequentialAnimation {
        running: true

        PauseAnimation { duration: 1500 }
        NumberAnimation {
            target: root
            property: "level"
            to: 0.7
            duration: 400
            easing.type: Easing.OutBack
        }
        PauseAnimation { duration: 1600 }
        NumberAnimation {
            target: root
            property: "level"
            to: 1
            duration: 700
            easing.type: Easing.OutCubic
        }
        PauseAnimation { duration: 300 }
        NumberAnimation {
            id: fade

            property bool finished: false

            target: root
            property: "opacity"
            to: 0
            duration: 300
        }
        ScriptAction {
            script: {
                fade.finished = true
                root.visible = false
            }
        }
    }

    // The waves move all the time
    NumberAnimation on phase {
        from: 0
        to: 2 * Math.PI
        duration: 1100
        loops: Animation.Infinite
        running: !fade.finished
    }
}
