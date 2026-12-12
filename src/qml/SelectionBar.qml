// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// The icons at the top right of the application bar while the selection mode is on: cancel, select all, trash bin
RowLayout {
    id: root

    property bool allSelected: false
    // The trash bin is disabled while nothing is selected
    property bool deleteEnabled: false

    signal cancelRequested()
    signal selectAllRequested()
    signal deleteRequested()

    spacing: 0

    ToolButton {
        focusPolicy: Qt.NoFocus // the key events (Back) must stay in the StackView
        display: AbstractButton.IconOnly
        Layout.minimumWidth: Style.touchTarget
        Layout.minimumHeight: Style.touchTarget
        icon.source: Icons.cancel
        Accessible.name: qsTr("Cancel selection")
        onClicked: root.cancelRequested()
    }

    ToolButton {
        focusPolicy: Qt.NoFocus
        display: AbstractButton.IconOnly
        Layout.minimumWidth: Style.touchTarget
        Layout.minimumHeight: Style.touchTarget
        icon.source: Icons.selectAll
        Accessible.name: root.allSelected ? qsTr("Deselect all") : qsTr("Select all")
        onClicked: root.selectAllRequested()
    }

    ToolButton {
        focusPolicy: Qt.NoFocus
        display: AbstractButton.IconOnly
        enabled: root.deleteEnabled
        Layout.minimumWidth: Style.touchTarget
        Layout.minimumHeight: Style.touchTarget
        icon.source: Icons.remove
        Accessible.name: qsTr("Delete selected")
        onClicked: root.deleteRequested()
    }
}
