// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

// The item configuration dialog: adds a new item (itemId = -1) or edits / deletes an existing one
Page {
    id: root

    required property MenuItemModel menuItemModel
    // Id of the edited item, -1 for a new item
    property int itemId: -1

    // The item was saved or deleted
    signal finished()

    // Back (the arrow, the Android button) goes to the check screen, not to the menu configuration screen
    readonly property bool backGoesToCheck: true

    readonly property bool isNew: itemId < 0
    property int category: ItemCategory.Beer
    // Name of the edited item as it is stored
    property string savedName
    // The errors are shown after the first attempt to save
    property bool showErrors: false
    // MenuItemModel.InvalidField flags of the values entered so far
    readonly property int errors: menuItemModel.validate(category, nameField.text, priceField.text,
                                                         volumeField.text, alcoholField.text)
    readonly property bool hasVolumeAndAlcohol: category !== ItemCategory.Food

    title: isNew ? qsTr("New item") : qsTr("Edit item")

    leftPadding: SafeArea.margins.left
    rightPadding: SafeArea.margins.right
    bottomPadding: SafeArea.margins.bottom

    Component.onCompleted: {
        const item = isNew ? menuItemModel.itemDefaults(category) : menuItemModel.get(menuItemModel.indexOfId(itemId))
        category = item.category
        savedName = isNew ? "" : item.name
        nameField.text = item.name
        priceField.text = NumberFormat.number(item.price, 6)
        volumeField.text = NumberFormat.number(item.volumeMl, 0)
        alcoholField.text = NumberFormat.number(item.alcohol, 6)
    }

    // Chooses the category; in a new item the volume and the alcohol that still hold the defaults of the previous
    // category (the user did not change them) become the defaults of the new one
    function selectCategory(value: int) {
        if (isNew && value !== category) {
            const previous = menuItemModel.itemDefaults(category)
            const next = menuItemModel.itemDefaults(value)
            if (volumeField.text === NumberFormat.number(previous.volumeMl, 0))
                volumeField.text = NumberFormat.number(next.volumeMl, 0)
            if (alcoholField.text === NumberFormat.number(previous.alcohol, 6))
                alcoholField.text = NumberFormat.number(next.alcohol, 6)
        }
        category = value
    }

    // Whether the value of the field with the given MenuItemModel.InvalidField flag is wrong and the error is shown
    function invalid(flag) {
        return showErrors && (errors & flag) !== 0
    }

    function save() {
        showErrors = true
        if (errors !== 0)
            return
        const saved = isNew
            ? menuItemModel.addItem(category, nameField.text, priceField.text, volumeField.text, alcoholField.text) > 0
            : menuItemModel.updateItem(itemId, category, nameField.text, priceField.text, volumeField.text,
                                       alcoholField.text)
        if (saved)
            finished()
    }

    Flickable {
        anchors.fill: parent
        contentHeight: form.implicitHeight + 32
        boundsBehavior: Flickable.StopAtBounds
        clip: true

        ScrollBar.vertical: ScrollBar {}

        ColumnLayout {
            id: form

            x: 16
            y: 16
            width: parent.width - 32
            spacing: 8

            // Category
            RowLayout {
                spacing: 8
                Layout.fillWidth: true

                Repeater {
                    model: [
                        {value: ItemCategory.Beer, label: qsTr("Beer")},
                        {value: ItemCategory.Drink, label: qsTr("Drinks")},
                        {value: ItemCategory.Food, label: qsTr("Food")}
                    ]

                    delegate: Button {
                        id: categoryButton

                        required property var modelData
                        readonly property bool selected: root.category === modelData.value

                        display: AbstractButton.TextUnderIcon
                        text: modelData.label
                        icon.source: Icons.forCategory(modelData.value)
                        icon.color: "transparent" // keep the colours of the icon
                        icon.width: 32
                        icon.height: 32
                        // The selected category is amber; the others keep the default look
                        Material.background: selected ? Material.Amber : root.Material.background
                        Material.foreground: selected ? Style.onAccent : root.Material.foreground
                        Layout.fillWidth: true
                        Layout.preferredWidth: 1
                        onClicked: root.selectCategory(modelData.value)
                    }
                }
            }

            TextField {
                id: nameField

                placeholderText: qsTr("Name")
                Layout.fillWidth: true
                Layout.topMargin: 8
                Material.accent: root.invalid(MenuItemModel.NameInvalid) ? Material.Red : Material.Amber
                EnterKey.type: Qt.EnterKeyNext
                onAccepted: priceField.forceActiveFocus()
            }
            ErrorLabel {
                shown: root.invalid(MenuItemModel.NameInvalid)
                text: qsTr("Enter a name.")
            }

            TextField {
                id: priceField

                placeholderText: qsTr("Price")
                inputMethodHints: Qt.ImhFormattedNumbersOnly
                Layout.fillWidth: true
                Material.accent: root.invalid(MenuItemModel.PriceInvalid) ? Material.Red : Material.Amber
                EnterKey.type: root.hasVolumeAndAlcohol ? Qt.EnterKeyNext : Qt.EnterKeyDone
                onAccepted: root.hasVolumeAndAlcohol ? volumeField.forceActiveFocus() : root.save()
            }
            ErrorLabel {
                shown: root.invalid(MenuItemModel.PriceInvalid)
                text: qsTr("Enter a valid price (0 or more), or leave it empty.")
            }

            TextField {
                id: volumeField

                visible: root.hasVolumeAndAlcohol
                placeholderText: qsTr("Volume (ml)")
                inputMethodHints: Qt.ImhDigitsOnly
                Layout.fillWidth: true
                Material.accent: root.invalid(MenuItemModel.VolumeInvalid) ? Material.Red : Material.Amber
                EnterKey.type: Qt.EnterKeyNext
                onAccepted: alcoholField.forceActiveFocus()
            }
            ErrorLabel {
                shown: root.hasVolumeAndAlcohol && root.invalid(MenuItemModel.VolumeInvalid)
                text: qsTr("Enter the volume in ml (a whole number above 0).")
            }

            TextField {
                id: alcoholField

                visible: root.hasVolumeAndAlcohol
                placeholderText: qsTr("Alcohol (%)")
                inputMethodHints: Qt.ImhFormattedNumbersOnly
                Layout.fillWidth: true
                Material.accent: root.invalid(MenuItemModel.AlcoholInvalid) ? Material.Red : Material.Amber
                EnterKey.type: Qt.EnterKeyDone
                onAccepted: root.save()
            }
            ErrorLabel {
                shown: root.hasVolumeAndAlcohol && root.invalid(MenuItemModel.AlcoholInvalid)
                text: qsTr("Enter the alcohol percentage (0 to 100).")
            }

            Button {
                text: qsTr("Save")
                implicitHeight: Style.touchTarget
                Material.background: Material.Amber
                Material.foreground: Style.onAccent
                Layout.fillWidth: true
                Layout.topMargin: 16
                onClicked: root.save()
            }

            Button {
                visible: !root.isNew
                text: qsTr("Delete")
                implicitHeight: Style.touchTarget
                icon.source: Icons.remove
                flat: true
                Material.foreground: Style.error
                Layout.fillWidth: true
                onClicked: deleteDialog.open()
            }
        }
    }

    ConfirmDialog {
        id: deleteDialog

        title: qsTr("Delete item")
        message: qsTr("Delete \"%1\" from the menu?\nEntries already on the check stay there.").arg(root.savedName)
        confirmText: qsTr("Delete")
        onConfirmed: {
            if (root.menuItemModel.removeItem(root.itemId))
                root.finished()
        }
    }

    // Red text under a field with a wrong value
    component ErrorLabel: Label {
        property bool shown: false

        visible: shown
        wrapMode: Text.Wrap
        font.pixelSize: 12
        color: Style.error
        Layout.fillWidth: true
        Layout.leftMargin: 4
    }
}
