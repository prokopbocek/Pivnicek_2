// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

pragma ComponentBehavior: Bound

import QtQuick

// The base of the vessels of the animated glass (BeerMug, WineGlass, ShotGlass; SPEC.MD 3.14). A vessel is drawn in the units of
// the scene of EntryGlass (the left 55 x 80 of its 96 x 80 units; the weather of GlassSun has the right part) around the
// vertical axis `centerX`, and it draws the content up to `shownLevel`.
Item {
    id: root

    // The level that is drawn, 0 (empty) ... 1 (full); it follows the state of the glass with a short animation
    property real shownLevel: 0
    // False in the state 0 of the glass: nothing of the content is drawn then
    property bool filled: false
    // The vertical axis of the vessel
    property real centerX: 25

    width: 96
    height: 80

    // The outline of the vessel between two heights, a little inside of it by the inset: down the left side, up the right one.
    // `halfWidth` is the function of the vessel that gives the half width of its body at a height.
    function slice(halfWidth: var, yTop: real, yBottom: real, inset: real): list<point> {
        const points = []
        const steps = Math.max(2, Math.ceil((yBottom - yTop) / 0.6))
        for (let i = 0; i <= steps; ++i) {
            const y = yTop + (yBottom - yTop) * i / steps
            points.push(Qt.point(root.centerX - halfWidth(y) + inset, y))
        }
        for (let i = steps; i >= 0; --i) {
            const y = yTop + (yBottom - yTop) * i / steps
            points.push(Qt.point(root.centerX + halfWidth(y) - inset, y))
        }
        return points
    }

    // A line on the glass at the fraction side (-1 left edge ... 1 right edge) of the half width between two heights,
    // following the bulge
    function rib(halfWidth: var, side: real, yFrom: real, yTo: real): list<point> {
        const points = []
        for (let y = yFrom; y <= yTo; y += 2)
            points.push(Qt.point(root.centerX + side * (halfWidth(y) - 3.5), y))
        return points
    }
}
