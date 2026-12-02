// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Shapes

// The beer mug of the animated glass (SPEC.MD 3.14), the vessel of the primary category beer. The mug is a bellied "puclak": the
// body bulges in the middle, its outline is the centre line of the stroke (mugTop ... mugBottom) and the beer fills the
// interior (interiorTop ... interiorBottom) following the same outline. The foam melts as the beer goes: full with a full mug,
// gone at the half of it.
GlassVessel {
    id: root

    readonly property real interiorTop: 18
    readonly property real interiorBottom: 70
    readonly property real mugTop: 16
    readonly property real mugBottom: 72
    readonly property real strokeWidth: 2.5
    readonly property color strokeColor: "#A06A00"
    readonly property list<point> bodyOutline: {
        const outline = root.slice(root.halfWidth, root.mugTop, root.mugBottom, 0)
        outline.push(outline[0])
        return outline
    }
    readonly property real beerTop: root.interiorBottom - (root.interiorBottom - root.interiorTop) * root.shownLevel
    readonly property list<point> beerShape: root.slice(root.halfWidth, root.beerTop, root.mugBottom - 0.5, 0.6)
    readonly property real foam: Math.max(0, Math.min(1, (root.shownLevel - 0.5) * 2))
    readonly property list<point> foamShape: root.slice(root.halfWidth, root.beerTop, Math.min(root.beerTop + 6 * root.foam, root.mugBottom - 0.5), 0.6)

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

    // The handle, behind the body
    Shape {
        preferredRendererType: Shape.CurveRenderer

        ShapePath {
            strokeColor: root.strokeColor
            strokeWidth: root.strokeWidth
            fillColor: "transparent"
            capStyle: ShapePath.RoundCap
            startX: root.centerX + root.halfWidth(28) - 1
            startY: 28

            PathCubic {
                x: root.centerX + root.halfWidth(58) - 1
                y: 58
                control1X: root.centerX + root.halfWidth(28) + 19
                control1Y: 24
                control2X: root.centerX + root.halfWidth(58) + 19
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
                x1: root.centerX - 20
                y1: 0
                x2: root.centerX + 20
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
        visible: root.filled
        preferredRendererType: Shape.CurveRenderer

        ShapePath {
            strokeColor: "transparent"
            fillGradient: LinearGradient {
                x1: root.centerX - 20
                y1: 0
                x2: root.centerX + 20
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

                PathPolyline { path: root.rib(root.halfWidth, ribShape.modelData, 30, 62) }
            }
        }
    }

    // The foam: a cap on the beer with bubbles on its top that rise above the rim when the mug is full; it melts away
    // before the half of the mug
    Item {
        visible: root.filled && root.foam > 0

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

                x: root.centerX + bubble.modelData.x * root.halfWidth(root.beerTop) / 15 - bubble.size / 2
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
}
