// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

pragma Singleton

import QtQuick

// Icon files (resources/icons). The category icons are coloured; the others are monochrome and are
// tinted by the control that shows them (icon.source).
QtObject {
    readonly property url beer: "qrc:/qt/qml/Pivnicek/icons/beer.svg"
    readonly property url drink: "qrc:/qt/qml/Pivnicek/icons/drink.svg"
    readonly property url food: "qrc:/qt/qml/Pivnicek/icons/food.svg"
    readonly property url menu: "qrc:/qt/qml/Pivnicek/icons/menu.svg"
    readonly property url edit: "qrc:/qt/qml/Pivnicek/icons/edit.svg"
    readonly property url settings: "qrc:/qt/qml/Pivnicek/icons/settings.svg"
    readonly property url info: "qrc:/qt/qml/Pivnicek/icons/info.svg"
    readonly property url expand: "qrc:/qt/qml/Pivnicek/icons/expand.svg"
    readonly property url collapse: "qrc:/qt/qml/Pivnicek/icons/collapse.svg"
    readonly property url receipt: "qrc:/qt/qml/Pivnicek/icons/receipt.svg"
    readonly property url guest: "qrc:/qt/qml/Pivnicek/icons/guest.svg"
    readonly property url pin: "qrc:/qt/qml/Pivnicek/icons/pin.svg"
    // The glass of the beer check, drawn without its content (qml/BeerGlass.qml)
    readonly property url beerGlass: "qrc:/qt/qml/Pivnicek/icons/beer_glass.svg"
    readonly property url plus: "qrc:/qt/qml/Pivnicek/icons/plus.svg"
    readonly property url minus: "qrc:/qt/qml/Pivnicek/icons/minus.svg"
    readonly property url back: "qrc:/qt/qml/Pivnicek/icons/back.svg"
    readonly property url remove: "qrc:/qt/qml/Pivnicek/icons/delete.svg"
    readonly property url cancel: "qrc:/qt/qml/Pivnicek/icons/cancel.svg"
    readonly property url selectAll: "qrc:/qt/qml/Pivnicek/icons/selectall.svg"

    // The icon of an ItemCategory value
    function forCategory(category: int): url {
        switch (category) {
        case ItemCategory.Beer:
            return beer
        case ItemCategory.Drink:
            return drink
        default:
            return food
        }
    }
}
