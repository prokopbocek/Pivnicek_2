// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

// The horizontal toolbar with the categories (all four by default; `categories` restricts them): the selected one is amber,
// the others keep the default look. Used by the item configuration dialog (SPEC.MD 3.2) and, filtering the list, by the menu
// configuration screen and the item pickers (SPEC.MD 3.19); the selection of the primary item of a beer check offers
// beer, drinks and wine only (SPEC.MD 3.8).
RowLayout {
    id: root

    // The selected category (an ItemCategory value)
    property int category: ItemCategory.Beer
    // The categories shown, in this order (ItemCategory values)
    property list<int> categories: [ItemCategory.Beer, ItemCategory.Drink, ItemCategory.Wine, ItemCategory.Food]

    function labelFor(value: int): string {
        switch (value) {
        case ItemCategory.Beer:
            return qsTr("Beer")
        case ItemCategory.Drink:
            return qsTr("Drinks")
        case ItemCategory.Wine:
            return qsTr("Wine")
        default:
            return qsTr("Food")
        }
    }

    // A category button was pressed
    signal selected(int category)

    spacing: 8

    Repeater {
        model: root.categories

        delegate: Button {
            id: categoryButton

            required property int modelData
            readonly property bool isSelected: root.category === modelData

            display: AbstractButton.TextUnderIcon
            text: root.labelFor(modelData)
            icon.source: Icons.forCategory(modelData)
            icon.color: "transparent" // keep the colours of the icon
            icon.width: 32
            icon.height: 32
            // The selected category is amber; the others keep the default look
            Material.background: isSelected ? Material.Amber : root.Material.background
            Material.foreground: isSelected ? Style.onAccent : root.Material.foreground
            Layout.fillWidth: true
            Layout.preferredWidth: 1
            onClicked: root.selected(categoryButton.modelData)
        }
    }
}
