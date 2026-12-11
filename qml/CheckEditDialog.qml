// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

// The check editing dialog of the beer check (SPEC.MD 3.14), opened by a touch on the glass. It works on a draft
// (CheckEditor): the average consumption time and the list of the entries, in which a touch chooses the primary entry,
// the "+" below opens the item picker and a long press removes an entry. Nothing changes before OK; OK applies the draft at
// once. Back (the arrow, the Android button) applies the draft after a confirmation that lists the changes; Cancel throws
// the draft away after a similar confirmation (both only when there are changes).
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

    // OK: applies the draft and leaves
    function confirm() {
        if (!root.checkEditor.averageValid) {
            root.showErrors = true
            averageField.forceActiveFocus()
            return
        }
        // Nothing to apply: just leave
        if (!root.checkEditor.hasChanges || root.checkEditor.apply())
            root.finished()
    }

    function changeList(): string {
        return root.checkEditor.changeSummary().map(line => "• " + line).join("\n")
    }

    // Back: with changes in the draft the user is asked whether to apply them. Returns true when the question was
    // opened (the owner then does not leave the page itself).
    function handleBack(): bool {
        if (!root.checkEditor.hasChanges)
            return false
        applyDialog.message = qsTr("Apply these changes?") + "\n\n" + root.changeList()
        applyDialog.open()
        return true
    }

    // Cancel: with changes in the draft the user is asked whether to discard them; without changes it just leaves.
    function cancel() {
        if (!root.checkEditor.hasChanges) {
            root.finished()
            return
        }
        discardDialog.message = qsTr("Discard these changes?") + "\n\n" + root.changeList()
        discardDialog.open()
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        TextField {
            id: averageField

            placeholderText: qsTr("Average consumption time")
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
            text: qsTr("Enter the average consumption time in minutes (1 to 1000).")
            wrapMode: Text.Wrap
            font.pixelSize: 12
            color: Style.error
            Layout.fillWidth: true
            Layout.leftMargin: 20
            Layout.rightMargin: 16
        }

        // The display has no scrollbar; this Flickable scrolls it (SPEC.MD 3.3)
        Flickable {
            id: entries

            clip: true
            boundsBehavior: Flickable.StopAtBounds
            interactive: contentHeight > height
            contentHeight: display.height
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.topMargin: 8

            ScrollBar.vertical: ScrollBar {}

            function scrollToEnd(): void {
                entries.contentY = Math.max(0, entries.contentHeight - entries.height)
            }

            EntryDisplay {
                id: display

                width: entries.width
                model: root.checkEditor
                readOnly: true
                removable: true
                noFood: true
                uniqueItems: true
                highlightPrimary: true
                selectablePrimary: true
                showAddButton: true
                presentItemIds: root.checkEditor.itemIds

                onEntryClicked: (entryId, row) => root.checkEditor.setPrimary(row)
                onEntryLongPressed: (entryId, row) => {
                    if (root.checkEditor.count > 1) {
                        removeDialog.row = row
                        removeDialog.itemName = root.checkEditor.data(root.checkEditor.index(row, 0), CheckEditor.NameRole)
                        removeDialog.open()
                    }
                }
                onAddRequested: itemPicker.open()
                // Show the row that was just added (with the "+" under it)
                onEntryAdded: Qt.callLater(entries.scrollToEnd)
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
                onClicked: root.cancel()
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

    // Beer, drinks and wine only; the items that are on the check already are not offered (the options of the display)
    ItemPickerDialog {
        id: itemPicker

        menuItemModel: root.menuItemModel
        categories: display.pickerCategories
        excludedItemIds: display.excludedItemIds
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

    // Back with changes in the draft applies them (when the average is valid, otherwise the dialog stays)
    ConfirmDialog {
        id: applyDialog

        title: qsTr("Apply changes")
        onConfirmed: root.confirm()
    }

    // Cancel with changes in the draft throws them away
    ConfirmDialog {
        id: discardDialog

        title: qsTr("Discard changes")
        onConfirmed: root.finished()
    }
}
