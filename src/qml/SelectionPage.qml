// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls

// The base of a screen with a selection mode (SPEC.MD 3.11.3): the Sessions screen and the Locations screen. The
// selection itself (the ids, the "all selected" rule) is in the model of the screen; the screen binds selectedCount and
// allSelected to it. While the mode is on the application bar (Main.qml) shows the SelectionBar and the title
// "Selected: N".
Page {
    id: root

    // The title while the mode is off
    property string normalTitle
    property bool selecting: false
    property int selectedCount: 0
    property bool allSelected: false

    // The icons of the SelectionBar: select all (or deselect all when all are selected), and the trash bin
    signal selectAllRequested()
    signal deleteRequested()

    // Leaves the mode without deleting anything (cancel, Back)
    function cancelSelection() {
        root.selecting = false
    }

    title: root.selecting ? qsTr("Selected: %1").arg(root.selectedCount) : root.normalTitle
}
