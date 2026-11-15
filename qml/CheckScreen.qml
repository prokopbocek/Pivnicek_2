// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material

// The check screen: a list of entries followed by an empty row with the "+" button
ListView {
    id: root

    required property CheckModel checkModel

    // The "+" button on the empty row was pressed
    signal addRequested()
    // Long press on the row at the given index (with the name of its item, for the question)
    signal removeRequested(int row, string name)

    clip: true
    // No bounce / overscroll; the screen moves only when the entries do not fit on it
    boundsBehavior: Flickable.StopAtBounds
    interactive: contentHeight > height
    model: checkModel
    // Keep the rows out of a display cutout / rounded corner at the sides (landscape)
    leftMargin: SafeArea.margins.left
    rightMargin: SafeArea.margins.right

    ScrollBar.vertical: ScrollBar {}

    // Show the row that was just added
    Connections {
        target: root.checkModel

        function onRowsInserted() {
            Qt.callLater(root.positionViewAtEnd)
        }
    }

    delegate: EntryRow {
        width: ListView.view.width - ListView.view.leftMargin - ListView.view.rightMargin
        onIncrementRequested: root.checkModel.increment(index)
        onDecrementRequested: root.checkModel.decrement(index)
        onRemoveRequested: root.removeRequested(index, name)
    }

    footer: Item {
        width: ListView.view.width - ListView.view.leftMargin - ListView.view.rightMargin
        height: 88

        AddButton {
            anchors.centerIn: parent
            onClicked: root.addRequested()
        }
    }
}
