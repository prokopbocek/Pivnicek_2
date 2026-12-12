// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material

// The check screen: the entries of the check followed by an empty row with the "+" button (EntryDisplay). The display has no
// scrollbar; this Flickable scrolls it (SPEC.MD 3.3).
Flickable {
    id: root

    required property CheckModel checkModel

    // The "+" button on the empty row was pressed
    signal addRequested()
    // Long press on the row at the given index (with the name of its item, for the question)
    signal removeRequested(int row, string name)

    clip: true
    // No bounce / overscroll; the screen moves only when the entries do not fit on it
    boundsBehavior: Flickable.StopAtBounds
    interactive: root.contentHeight > root.height
    contentWidth: width - leftMargin - rightMargin
    contentHeight: display.height
    // Keep the rows out of a display cutout / rounded corner at the sides (landscape)
    leftMargin: SafeArea.margins.left
    rightMargin: SafeArea.margins.right

    ScrollBar.vertical: ScrollBar {}

    function scrollToEnd(): void {
        root.contentY = Math.max(0, root.contentHeight - root.height)
    }

    EntryDisplay {
        id: display

        width: root.contentWidth
        model: root.checkModel
        removable: true
        showAddButton: true

        onIncrementRequested: (entryId, row) => root.checkModel.increment(row)
        onDecrementRequested: (entryId, row) => root.checkModel.decrement(row)
        onEntryLongPressed: (entryId, row) => root.removeRequested(row,
            root.checkModel.data(root.checkModel.index(row, 0), CheckModel.NameRole))
        onAddRequested: root.addRequested()
        // Show the row that was just added (with the "+" under it)
        onEntryAdded: Qt.callLater(root.scrollToEnd)
    }
}
