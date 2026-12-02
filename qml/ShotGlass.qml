// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Shapes

// The drink glass of the animated glass (SPEC.MD 3.14), the vessel of the primary category drink: a shot glass, a tapered tumbler
// with a thick base. The drink fills the cavity (interiorTop ... interiorBottom) and goes down as the glass empties.
GlassVessel {
    id: root

    readonly property real glassTop: 22
    readonly property real glassBottom: 72
    readonly property real interiorTop: 26
    readonly property real interiorBottom: 64
    readonly property real strokeWidth: 2.2
    // A neutral glass colour, at least 3:1 on both the light and the dark theme
    readonly property color strokeColor: "#6C8190"
    readonly property list<point> glassOutline: {
        const outline = root.slice(root.halfWidth, root.glassTop, root.glassBottom, 0)
        outline.push(outline[0])
        return outline
    }
    readonly property real drinkTop: root.interiorBottom - (root.interiorBottom - root.interiorTop) * root.shownLevel
    readonly property list<point> drinkShape: root.slice(root.halfWidth, root.drinkTop, root.interiorBottom, 0.6)

    // The half width of the body at the height y: it tapers to the bottom and has rounded bottom corners
    function halfWidth(y: real): real {
        const t = Math.max(0, Math.min(1, (y - root.glassTop) / (root.glassBottom - root.glassTop)))
        let width = 15 - 4 * t
        const corner = 4
        const dy = Math.min(y, root.glassBottom) - (root.glassBottom - corner)
        if (dy > 0)
            width -= corner - Math.sqrt(corner * corner - dy * dy)
        return width
    }

    // The glass: the shading of the body, empty or full
    Shape {
        preferredRendererType: Shape.CurveRenderer

        ShapePath {
            strokeColor: "transparent"
            fillGradient: LinearGradient {
                x1: root.centerX - 15
                y1: 0
                x2: root.centerX + 15
                y2: 0

                GradientStop { position: 0; color: "#306C8190" }
                GradientStop { position: 0.3; color: "#40FFFFFF" }
                GradientStop { position: 0.65; color: "#0AFFFFFF" }
                GradientStop { position: 1; color: "#386C8190" }
            }

            PathPolyline { path: root.glassOutline }
        }
    }

    // The drink in the cavity, shaded like a cylinder
    Shape {
        visible: root.filled
        preferredRendererType: Shape.CurveRenderer

        ShapePath {
            strokeColor: "transparent"
            fillGradient: LinearGradient {
                x1: root.centerX - 15
                y1: 0
                x2: root.centerX + 15
                y2: 0

                GradientStop { position: 0; color: "#9A4F10" }
                GradientStop { position: 0.3; color: "#D98A1E" }
                GradientStop { position: 0.6; color: "#C0701A" }
                GradientStop { position: 1; color: "#8A4A10" }
            }

            PathPolyline { path: root.drinkShape }
        }
    }

    // The top of the thick base: the cavity ends above it
    Shape {
        preferredRendererType: Shape.CurveRenderer

        ShapePath {
            strokeColor: root.strokeColor
            strokeWidth: 1.4
            fillColor: "transparent"
            capStyle: ShapePath.RoundCap
            startX: root.centerX - root.halfWidth(root.interiorBottom + 1)
            startY: root.interiorBottom + 1

            PathLine { x: root.centerX + root.halfWidth(root.interiorBottom + 1); y: root.interiorBottom + 1 }
        }
    }

    // The reflection on the left of the glass, also when it is empty
    Shape {
        preferredRendererType: Shape.CurveRenderer

        ShapePath {
            strokeColor: "#CCFFFFFF"
            strokeWidth: 2.2
            fillColor: "transparent"
            capStyle: ShapePath.RoundCap

            PathPolyline { path: root.rib(root.halfWidth, -0.62, 28, 60) }
        }
    }

    // The outline of the glass, over the drink
    Shape {
        preferredRendererType: Shape.CurveRenderer

        ShapePath {
            strokeColor: root.strokeColor
            strokeWidth: root.strokeWidth
            fillColor: "transparent"
            joinStyle: ShapePath.RoundJoin

            PathPolyline { path: root.glassOutline }
        }
    }
}
