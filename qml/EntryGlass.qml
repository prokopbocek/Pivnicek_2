// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

pragma ComponentBehavior: Bound

import QtQuick

// The animated glass of the beer check (SPEC.MD 3.14): the vessel is chosen by the category of the primary entry (a beer mug, a wine
// glass or a drink glass) and follows a change of it at once. The content has 20 states, 19 (full) right after an addition and
// 0 (empty) after the average beer consumption time. The state is a function of the time of the last addition (BeerFill), so it
// is right after a restart; it is refreshed when it changes, not every frame. The sun in the top right corner (GlassSun) shows
// the state as the weather.
Item {
    id: root

    // The time of the last addition record in milliseconds since the epoch; negative = no record (an empty glass)
    property real lastBeerAt: -1
    // The average beer consumption time in minutes
    property real averageMinutes: 30
    // The counter of the primary entry: the sun and the weather are drawn only while it is greater than 0 (SPEC.MD 3.14)
    property int beerCount: 0
    // The category of the primary entry (ItemCategory): it decides the vessel
    property int category: ItemCategory.Beer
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

    // The scene is drawn in units of 96 x 80 (the vessel is in the left 55 x 80 of it, the weather in the right part) and scaled
    readonly property real scaleFactor: root.height / 80

    implicitWidth: 96 * root.scaleFactor
    implicitHeight: 96

    Accessible.role: Accessible.Graphic
    Accessible.name: {
        switch (root.category) {
        case ItemCategory.Wine:
            return qsTr("Wine glass, %1 % full").arg(root.fillPercent)
        case ItemCategory.Drink:
            return qsTr("Drink glass, %1 % full").arg(root.fillPercent)
        default:
            return qsTr("Beer glass, %1 % full").arg(root.fillPercent)
        }
    }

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

        Loader {
            sourceComponent: {
                switch (root.category) {
                case ItemCategory.Wine:
                    return wineGlass
                case ItemCategory.Drink:
                    return shotGlass
                default:
                    return beerMug
                }
            }
        }

        GlassSun {
            level: root.level
            weatherVisible: root.weatherVisible
        }
    }

    Component {
        id: beerMug

        BeerMug {
            shownLevel: root.shownLevel
            filled: root.fillState > 0
        }
    }

    Component {
        id: wineGlass

        WineGlass {
            shownLevel: root.shownLevel
            filled: root.fillState > 0
        }
    }

    Component {
        id: shotGlass

        ShotGlass {
            shownLevel: root.shownLevel
            filled: root.fillState > 0
        }
    }
}
