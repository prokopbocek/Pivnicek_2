// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

// The check editing dialog of the beer check (SPEC.MD 3.14), opened by a touch on the glass. It works on a draft
// (CheckEditor): the average beer consumption time and the list of the entries, in which a touch chooses the primary entry,
// the "+" below opens the item picker and a long press removes an entry. Nothing changes before OK and the confirmation
// that lists the changes; Cancel and Back throw the draft away.
Page {
    id: root

    required property CheckEditor checkEditor
    required property MenuItemModel menuItemModel

    // The dialog is left (the changes were applied, or discarded)
    signal finished()

    // Back (the arrow, the Android button) goes to the check screen
    readonly property bool backGoesToCheck: true
    // The error of the average is shown after the first OK
    property bool showErrors: false

    title: qsTr("Edit check")

    leftPadding: SafeArea.margins.left
    rightPadding: SafeArea.margins.right
    bottomPadding: SafeArea.margins.bottom

    Component.onCompleted: {
        root.checkEditor.begin()
        averageField.text = root.checkEditor.averageText
    }

    function confirm() {
        if (!root.checkEditor.averageValid) {
            root.showErrors = true
            averageField.forceActiveFocus()
            return
        }
        // Nothing to apply: just leave
        if (!root.checkEditor.hasChanges) {
            root.finished()
            return
        }
        applyDialog.message = qsTr("Apply these changes to the check?") + "\n\n"
            + root.checkEditor.changeSummary().map(line => "• " + line).join("\n")
        applyDialog.open()
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        TextField {
            id: averageField

            placeholderText: qsTr("Average beer consumption time (minutes)")
            inputMethodHints: Qt.ImhDigitsOnly
            Layout.fillWidth: true
            Layout.topMargin: 16
            Layout.leftMargin: 16
            Layout.rightMargin: 16
            Material.accent: root.showErrors && !root.checkEditor.averageValid ? Material.Red : Material.Amber
            EnterKey.type: Qt.EnterKeyDone
            onTextEdited: root.checkEditor.averageText = averageField.text
            onAccepted: root.confirm()
        }
        Label {
            visible: root.showErrors && !root.checkEditor.averageValid
            text: qsTr("Enter the average beer consumption time in minutes (1 to 1000).")
            wrapMode: Text.Wrap
            font.pixelSize: 12
            color: Style.error
            Layout.fillWidth: true
            Layout.leftMargin: 20
            Layout.rightMargin: 16
        }
        Label {
            text: qsTr("Only the beers added from now on count toward the new value.")
            wrapMode: Text.Wrap
            font.pixelSize: 12
            opacity: 0.7
            Layout.fillWidth: true
            Layout.leftMargin: 20
            Layout.rightMargin: 16
            Layout.topMargin: 4
        }

        Label {
            text: qsTr("Touch an entry to make it the primary one; press it long to remove it. The last entry stays.")
            wrapMode: Text.Wrap
            font.pixelSize: 12
            opacity: 0.7
            Layout.fillWidth: true
            Layout.leftMargin: 20
            Layout.rightMargin: 16
            Layout.topMargin: 12
            Layout.bottomMargin: 4
        }

        ListView {
            id: entries

            clip: true
            boundsBehavior: Flickable.StopAtBounds
            interactive: contentHeight > height
            model: root.checkEditor
            Layout.fillWidth: true
            Layout.fillHeight: true

            ScrollBar.vertical: ScrollBar {}

            delegate: EntryRow {
                id: row

                required property bool primary

                width: ListView.view.width
                showButtons: false
                primaryEntry: row.primary
                onClicked: root.checkEditor.setPrimary(row.index)
                onRemoveRequested: {
                    if (root.checkEditor.count > 1) {
                        removeDialog.row = row.index
                        removeDialog.itemName = row.name
                        removeDialog.open()
                    }
                }
            }

            footer: Item {
                width: ListView.view.width
                height: 88

                AddButton {
                    anchors.centerIn: parent
                    onClicked: itemPicker.open()
                }
            }
        }

        RowLayout {
            spacing: 12
            Layout.fillWidth: true
            Layout.margins: 12

            Button {
                text: qsTr("Cancel")
                flat: true
                implicitHeight: Style.touchTarget
                Material.foreground: Style.textButton
                Layout.fillWidth: true
                Layout.preferredWidth: 1
                onClicked: root.finished()
            }
            Button {
                text: qsTr("OK")
                implicitHeight: Style.touchTarget
                Material.background: Material.Amber
                Material.foreground: Style.onAccent
                Layout.fillWidth: true
                Layout.preferredWidth: 1
                onClicked: root.confirm()
            }
        }
    }

    // Beer, drinks and wine only; the items that are on the check already are not offered
    ItemPickerDialog {
        id: itemPicker

        menuItemModel: root.menuItemModel
        categories: [ItemCategory.Beer, ItemCategory.Drink, ItemCategory.Wine]
        excludedItemIds: root.checkEditor.itemIds
        onPicked: itemId => root.checkEditor.addItem(itemId)
    }

    ConfirmDialog {
        id: removeDialog

        // The row of the draft that is asked about
        property int row: -1
        property string itemName

        title: qsTr("Remove item")
        message: qsTr("Do you want to remove \"%1\" from the check?").arg(removeDialog.itemName)
        onConfirmed: root.checkEditor.remove(removeDialog.row)
    }

    // The changes of the draft take effect only after this
    ConfirmDialog {
        id: applyDialog

        title: qsTr("Change the check")
        onConfirmed: {
            if (root.checkEditor.apply())
                root.finished()
        }
    }
}
