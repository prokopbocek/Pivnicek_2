// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Shapes

// The wine glass of the animated glass (SPEC.MD 3.14), the vessel of the primary category wine: a tulip bowl on a stem and a
// foot. The wine fills the bowl (interiorTop ... interiorBottom) following its outline, from the rim down to the stem as the
// glass empties.
GlassVessel {
    id: root

    readonly property real bowlTop: 8
    readonly property real bowlBottom: 46
    readonly property real interiorTop: 13
    readonly property real interiorBottom: 45.5
    readonly property real stemBottom: 66
    readonly property real strokeWidth: 2.2
    // A neutral glass colour, at least 3:1 on both the light and the dark theme
    readonly property color strokeColor: "#6C8190"
    readonly property list<point> bowlOutline: {
        const outline = root.slice(root.halfWidth, root.bowlTop, root.bowlBottom, 0)
        outline.push(outline[0])
        return outline
    }
    readonly property real wineTop: root.interiorBottom - (root.interiorBottom - root.interiorTop) * root.shownLevel
    readonly property list<point> wineShape: root.slice(root.halfWidth, root.wineTop, root.interiorBottom, 0.6)

    // The half width of the bowl at the height y: a tulip that is widest at about a third of its height and narrows to the stem
    function halfWidth(y: real): real {
        const t = Math.max(0, Math.min(1, (y - root.bowlTop) / (root.bowlBottom - root.bowlTop)))
        if (t < 0.35)
            return 14 + 2 * Math.sin(Math.PI / 2 * t / 0.35)
        return 2.5 + 13.5 * Math.cos(Math.PI / 2 * (t - 0.35) / 0.65)
    }

    // The foot, behind the stem
    Shape {
        preferredRendererType: Shape.CurveRenderer

        ShapePath {
            strokeColor: root.strokeColor
            strokeWidth: root.strokeWidth
            fillColor: "#306C8190"
            joinStyle: ShapePath.RoundJoin
            startX: root.centerX - 14
            startY: 71.5

            PathQuad {
                x: root.centerX + 14
                y: 71.5
                controlX: root.centerX
                controlY: 2 * root.stemBottom - 71.5
            }
            PathLine { x: root.centerX - 14; y: 71.5 }
        }
    }

    // The stem
    Rectangle {
        x: root.centerX - root.strokeWidth / 2
        y: root.bowlBottom - 1
        width: root.strokeWidth
        height: root.stemBottom - root.bowlBottom + 1.5
        color: root.strokeColor
    }

    // The glass: the shading of the curved bowl, empty or full
    Shape {
        preferredRendererType: Shape.CurveRenderer

        ShapePath {
            strokeColor: "transparent"
            fillGradient: LinearGradient {
                x1: root.centerX - 17
                y1: 0
                x2: root.centerX + 17
                y2: 0

                GradientStop { position: 0; color: "#306C8190" }
                GradientStop { position: 0.3; color: "#40FFFFFF" }
                GradientStop { position: 0.65; color: "#0AFFFFFF" }
                GradientStop { position: 1; color: "#386C8190" }
            }

            PathPolyline { path: root.bowlOutline }
        }
    }

    // The wine in the bowl, shaded like a cylinder: darker at the edges, a highlight on the left
    Shape {
        visible: root.filled
        preferredRendererType: Shape.CurveRenderer

        ShapePath {
            strokeColor: "transparent"
            fillGradient: LinearGradient {
                x1: root.centerX - 17
                y1: 0
                x2: root.centerX + 17
                y2: 0

                GradientStop { position: 0; color: "#7E1030" }
                GradientStop { position: 0.3; color: "#C2234F" }
                GradientStop { position: 0.6; color: "#A3153F" }
                GradientStop { position: 1; color: "#74102C" }
            }

            PathPolyline { path: root.wineShape }
        }
    }

    // The reflection on the left of the bowl, also when it is empty
    Shape {
        preferredRendererType: Shape.CurveRenderer

        ShapePath {
            strokeColor: "#CCFFFFFF"
            strokeWidth: 2.2
            fillColor: "transparent"
            capStyle: ShapePath.RoundCap

            PathPolyline { path: root.rib(root.halfWidth, -0.62, 14, 34) }
        }
    }

    // The outline of the bowl, over the wine
    Shape {
        preferredRendererType: Shape.CurveRenderer

        ShapePath {
            strokeColor: root.strokeColor
            strokeWidth: root.strokeWidth
            fillColor: "transparent"
            joinStyle: ShapePath.RoundJoin

            PathPolyline { path: root.bowlOutline }
        }
    }
}
