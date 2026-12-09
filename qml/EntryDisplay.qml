// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

// The one component that shows entries wherever entries are shown (Q60): the standard check, the list of the standard entries of
// a beer check, the check editing dialog and the summary of a session. It is a column of rows with the height of its content and
// has no scrollbar: the parent (a Flickable) scrolls and keeps the rules of SPEC.MD 3.3 (Q61); it can scroll to a new entry on
// entryAdded. The behaviour is set by independent bool options (Q59); the modes of the screens are only combinations of them.
Column {
    id: root

    // Any model with the common roles of an entry: entryId, category, name, volumeMl, alcohol, count and primary (CheckModel,
    // StandardEntryModel, CheckEditor, or the list of SessionModel.entries()). It is not a typed property: a model object and
    // a JavaScript list are both accepted.
    property var model

    // No "+" and "-" buttons (the counters are counted elsewhere)
    property bool readOnly: false
    // "-" at the counter 0 and a long press remove the entry
    property bool removable: false
    // The picker of the add button offers beer, drinks and wine only
    property bool noFood: false
    // One entry per item: the picker does not offer the items that are listed in presentItemIds
    property bool uniqueItems: false
    // The primary entry is marked
    property bool highlightPrimary: false
    // A touch on a row is reported as entryClicked (the owner makes the entry primary)
    property bool selectablePrimary: false
    property bool showCategoryIcon: true
    // The empty row with the big "+" that asks for the item picker
    property bool showAddButton: false
    // The entries with the counter 0 are not listed
    property bool hideEmptyEntries: false
    // The total of the check below the entries (not shown when it is 0 or less)
    property bool showTotal: false

    // The total price of the check, for showTotal
    property real total: 0
    // The text of an empty list (nothing is shown when empty)
    property string emptyText
    // The ids of the configured items that are on the list, for uniqueItems
    property list<int> presentItemIds

    // What the owner gives to its item picker (ItemPickerDialog) when addRequested comes
    readonly property list<int> pickerCategories: root.noFood
        ? [ItemCategory.Beer, ItemCategory.Drink, ItemCategory.Wine]
        : [ItemCategory.Beer, ItemCategory.Drink, ItemCategory.Wine, ItemCategory.Food]
    readonly property list<int> excludedItemIds: root.uniqueItems ? root.presentItemIds : []

    // The touches; entryId is the id of the entry (-1 for an entry that is not stored yet) and row its row in the model
    signal entryClicked(int entryId, int row)
    signal entryLongPressed(int entryId, int row)
    signal incrementRequested(int entryId, int row)
    signal decrementRequested(int entryId, int row)
    // The big "+" was pressed
    signal addRequested()
    // An entry was added to the model: its position and height in this column, for the parent that scrolls to it
    signal entryAdded(real y, real height)

    // The entries that are there at the start are not new
    property bool ready: false

    function announceAdded(row: int): void {
        const item = repeater.itemAt(row)
        if (item)
            root.entryAdded(item.y, item.height)
    }

    Component.onCompleted: Qt.callLater(() => root.ready = true)

    Accessible.role: Accessible.List

    // One entry: [-] icon name (volume, alcohol) counter [+]; "-" at counter 0 removes the entry (when removable). Without the
    // buttons it is the row of the check editing dialog and of the summary of a session; the primary entry can be highlighted.
    component EntryRow: ItemDelegate {
        id: entry

        // The common roles of an entry
        required property int index
        required property int category
        required property string name
        required property var volumeMl
        required property var alcohol
        required property int count

        // False hides "-" and "+" (the counters are counted on the check screen)
        property bool showButtons: true
        // The primary entry of a beer check is highlighted
        property bool primaryEntry: false
        // False when the owner does not remove entries: a long press does nothing and "-" is disabled at counter 0 (the list of
        // the standard entries under the primary entry of a beer check, SPEC.MD 3.14)
        property bool removable: true
        // False where the category is known from the context (the beer check)
        property bool showIcon: true

        signal incrementRequested()
        signal decrementRequested()
        // Long press on the row
        signal removeRequested()

        leftPadding: 8
        rightPadding: 8
        highlighted: entry.primaryEntry
        Accessible.description: entry.primaryEntry ? qsTr("Primary entry") : ""

        onPressAndHold: {
            if (!entry.removable)
                return
            Haptics.longPress()
            removeRequested()
        }

        contentItem: RowLayout {
            spacing: 8

            RoundButton {
                visible: entry.showButtons
                enabled: entry.removable || entry.count > 0
                display: AbstractButton.IconOnly
                Layout.preferredWidth: Style.touchTarget
                Layout.preferredHeight: Style.touchTarget
                icon.source: Icons.minus
                Accessible.name: qsTr("Decrease")
                onClicked: entry.decrementRequested()
            }

            ItemSummary {
                category: entry.category
                name: entry.name
                volumeMl: entry.volumeMl
                alcohol: entry.alcohol
                showIcon: entry.showIcon
                Layout.fillWidth: true
            }

            Label {
                text: entry.count
                font.pixelSize: 24
                font.bold: true
                horizontalAlignment: Text.AlignHCenter
                Layout.minimumWidth: 40
            }

            RoundButton {
                visible: entry.showButtons
                display: AbstractButton.IconOnly
                Layout.preferredWidth: Style.touchTarget
                Layout.preferredHeight: Style.touchTarget
                icon.source: Icons.plus
                Accessible.name: qsTr("Increase")
                onClicked: entry.incrementRequested()
            }
        }

        // The mark of the primary entry
        Rectangle {
            visible: entry.primaryEntry
            anchors.left: parent.left
            anchors.top: parent.top
            anchors.bottom: parent.bottom
            width: 4
            color: Material.accent
        }

        // Separator
        Rectangle {
            anchors.bottom: parent.bottom
            width: parent.width
            height: 1
            color: Qt.alpha(entry.Material.foreground, 0.12)
        }
    }

    Repeater {
        id: repeater

        model: root.model

        onItemAdded: (index, item) => {
            if (root.ready)
                Qt.callLater(root.announceAdded, index)
        }

        delegate: EntryRow {
            id: row

            required property int entryId
            required property bool primary

            width: root.width
            visible: !(root.hideEmptyEntries && row.count <= 0)
            showButtons: !root.readOnly
            removable: root.removable
            showIcon: root.showCategoryIcon
            primaryEntry: root.highlightPrimary && row.primary

            onClicked: {
                if (root.selectablePrimary)
                    root.entryClicked(row.entryId, row.index)
            }
            onIncrementRequested: root.incrementRequested(row.entryId, row.index)
            onDecrementRequested: root.decrementRequested(row.entryId, row.index)
            onRemoveRequested: root.entryLongPressed(row.entryId, row.index)
        }
    }

    Label {
        visible: root.emptyText !== "" && repeater.count === 0
        width: root.width
        text: root.emptyText
        opacity: 0.7
    }

    Item {
        visible: root.showAddButton
        width: root.width
        height: 88

        AddButton {
            anchors.centerIn: parent
            onClicked: root.addRequested()
        }
    }

    RowLayout {
        visible: root.showTotal && root.total > 0
        width: root.width
        spacing: 8
        Accessible.role: Accessible.StaticText
        Accessible.name: qsTr("Total: %1").arg(totalValue.text)

        Label {
            text: qsTr("Total")
            font.pixelSize: 16
            Layout.fillWidth: true
            Accessible.ignored: true
        }
        Label {
            id: totalValue

            text: NumberFormat.revision >= 0 ? NumberFormat.number(root.total, 2) : ""
            font.pixelSize: 20
            font.bold: true
            Accessible.ignored: true
        }
    }
}
