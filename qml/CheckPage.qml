// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material

// The check: a list of rows followed by an empty row with the "+" button
ListView {
    id: root

    required property CheckModel checkModel

    // The "+" button on the empty row was pressed
    signal addRequested()

    clip: true
    model: checkModel

    ScrollBar.vertical: ScrollBar {}

    delegate: CheckRow {
        width: ListView.view.width
        onIncrementRequested: root.checkModel.increment(index)
        onDecrementRequested: root.checkModel.decrement(index)
    }

    footer: Item {
        width: ListView.view.width
        height: 88

        RoundButton {
            anchors.centerIn: parent
            display: AbstractButton.IconOnly
            icon.source: Icons.plus
            icon.width: 32
            icon.height: 32
            highlighted: true
            padding: 12
            Accessible.name: qsTr("Add item")
            onClicked: root.addRequested()
        }
    }
}
