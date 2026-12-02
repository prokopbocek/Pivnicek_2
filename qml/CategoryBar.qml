// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

// The horizontal toolbar with the four categories: the selected one is amber, the others keep the default look.
// Used by the item configuration dialog (SPEC.MD 3.2) and, filtering the list, by the menu configuration screen and
// the item picker (SPEC.MD 3.19).
RowLayout {
    id: root

    // The selected category (an ItemCategory value)
    property int category: ItemCategory.Beer

    // A category button was pressed
    signal selected(int category)

    spacing: 8

    Repeater {
        model: [
            {value: ItemCategory.Beer, label: qsTr("Beer")},
            {value: ItemCategory.Drink, label: qsTr("Drinks")},
            {value: ItemCategory.Wine, label: qsTr("Wine")},
            {value: ItemCategory.Food, label: qsTr("Food")}
        ]

        delegate: Button {
            id: categoryButton

            required property var modelData
            readonly property bool isSelected: root.category === modelData.value

            display: AbstractButton.TextUnderIcon
            text: modelData.label
            icon.source: Icons.forCategory(modelData.value)
            icon.color: "transparent" // keep the colours of the icon
            icon.width: 32
            icon.height: 32
            // The selected category is amber; the others keep the default look
            Material.background: isSelected ? Material.Amber : root.Material.background
            Material.foreground: isSelected ? Style.onAccent : root.Material.foreground
            Layout.fillWidth: true
            Layout.preferredWidth: 1
            onClicked: root.selected(categoryButton.modelData.value)
        }
    }
}
