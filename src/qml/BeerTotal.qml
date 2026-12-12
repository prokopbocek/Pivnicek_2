// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Shapes

// The total price of the beer check (SPEC.MD 3.17 point 9): the number in a handwriting font and in the colour of the
// marks, with two hand-drawn lines under it, like the total of a paper check. It sits at the bottom right of the tally
// sheet (the owner anchors it); `strip` is the height that the sheet has to keep free for it.
Item {
    id: root

    // The formatted total (the owner formats it with NumberFormat); empty hides the item
    required property string text
    // The check it belongs to: the slight differences of the lines are a pure function of it, so that the picture is
    // the same after a restart
    required property real checkId

    // The colour of the pen: the same as the marks (resources/marks/*.svg)
    readonly property color ink: "#1F2A44"
    readonly property real margin: 12
    // The height that the tally sheet reserves for the total, including its margins; 0 while it is hidden
    readonly property real strip: visible ? height + 2 * margin : 0

    // The size follows the physical size of the screen (a digit is about 7 mm high) and the font scale of the system
    readonly property real density: Screen.pixelDensity > 0 ? Screen.pixelDensity : 6.3
    readonly property real fontFactor: Application.font.pixelSize > 0 ? Math.min(2, Math.max(0.85, Application.font.pixelSize / 14)) : 1
    readonly property real fontSize: density * 10 * 0.9 * fontFactor

    // A number between 0 and 1 for the given purpose, always the same for the same check
    function variation(purpose: int): real {
        const x = Math.sin(root.checkId * 12.9898 + purpose * 78.233) * 43758.5453
        return x - Math.floor(x)
    }

    // The outline of a pen stroke from the left to the right edge: slightly bent, tilted and thicker in the middle
    function stroke(width: real, y: real, tilt: real, bend: real, thickness: real): string {
        const half = thickness / 2
        const y1 = y + tilt / 3 - bend
        const y2 = y + 2 * tilt / 3 + bend / 2
        const end = y + tilt
        return "M 0 " + y
            + " C " + width * 0.30 + " " + (y1 - half) + " " + width * 0.68 + " " + (y2 - half * 1.2) + " " + width + " " + end
            + " C " + width * 0.70 + " " + (y2 + half) + " " + width * 0.32 + " " + (y1 + half * 1.3) + " 0 " + y + " Z"
    }

    visible: text.length > 0
    implicitWidth: label.implicitWidth + fontSize * 0.3
    width: implicitWidth
    height: label.implicitHeight + fontSize * 0.45

    // The accessible name is the whole statement; the pieces are not read separately
    Accessible.role: Accessible.StaticText
    Accessible.name: qsTr("Total: %1").arg(root.text)

    FontLoader {
        id: handwriting

        source: "qrc:/qt/qml/Pivnicek/fonts/PatrickHand-Regular.ttf"
    }

    Text {
        id: label

        anchors.horizontalCenter: parent.horizontalCenter
        anchors.top: parent.top
        text: root.text
        color: root.ink
        font.family: handwriting.status === FontLoader.Ready ? handwriting.font.family : "cursive"
        font.pixelSize: root.fontSize
        Accessible.ignored: true
    }

    Shape {
        id: lines

        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: parent.bottom
        height: root.fontSize * 0.4
        preferredRendererType: Shape.CurveRenderer
        Accessible.ignored: true

        // Two lines one under the other, each a little different: tilt, bend, thickness and the length
        ShapePath {
            fillColor: root.ink
            strokeColor: "transparent"
            PathSvg {
                path: root.stroke(lines.width, lines.height * 0.2 + root.variation(1) * 2 - 1,
                                  (root.variation(2) - 0.5) * lines.height * 0.25, 2 + root.variation(3) * 2,
                                  2.6 + root.variation(4) * 1.6)
            }
        }

        ShapePath {
            fillColor: root.ink
            strokeColor: "transparent"
            PathSvg {
                path: root.stroke(lines.width * (0.93 + root.variation(5) * 0.06),
                                  lines.height * 0.72 + root.variation(6) * 2 - 1,
                                  (root.variation(7) - 0.5) * lines.height * 0.3, 2 + root.variation(8) * 2,
                                  2.6 + root.variation(9) * 1.6)
            }
        }
    }
}
