// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material

// The locations screen (SPEC.MD 3.12): the locations sorted by name. Tapping a row renames the location, the "+" button
// below the list (always visible) adds one; a long press starts the selection mode (delete selected locations), the button at the
// bottom deletes all of them. The sessions that used a location are not changed.
SelectionPage {
    id: root

    required property LocationModel locationModel

    normalTitle: qsTr("Locations")
    selectedCount: root.locationModel ? root.locationModel.selectedCount : 0
    allSelected: root.locationModel ? root.locationModel.allSelected : false

    leftPadding: SafeArea.margins.left
    rightPadding: SafeArea.margins.right

    onSelectAllRequested: root.locationModel.selectAll()
    onDeleteRequested: {
        if (root.locationModel.selectedCount > 0) {
            deleteSelectedDialog.count = root.locationModel.selectedCount
            deleteSelectedDialog.open()
        }
    }
    // Leaving the mode (cancel, Back, after a deletion) leaves no selection behind; the model outlives the screen
    onSelectingChanged: {
        if (!root.selecting)
            root.locationModel.clearSelection()
    }
    Component.onDestruction: {
        if (root.locationModel)
            root.locationModel.clearSelection()
    }

    ListView {
        id: list

        anchors.top: parent.top
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: addBar.top
        clip: true
        model: root.locationModel
        // The footer with the safe area is shown with the Clear all button or the "+" button
        bottomMargin: clearAllBar.visible || addBar.visible ? 0 : SafeArea.margins.bottom

        ScrollBar.vertical: ScrollBar {}

        delegate: SelectableRow {
            id: row

            required property int index
            required property int locationId
            required property string name
            required property bool selected

            width: ListView.view.width
            text: row.name
            font.pixelSize: 18
            icon.source: Icons.pin
            icon.width: 24
            icon.height: 24
            selecting: root.selecting
            checked: row.selected
            accessibleText: row.name
            onActivated: locationDialog.openRename(row.locationId, row.name)
            onLongPressed: {
                root.selecting = true
                root.locationModel.toggle(row.index)
            }
            onToggleRequested: root.locationModel.toggle(row.index)

            Rectangle {
                anchors.bottom: parent.bottom
                width: parent.width
                height: 1
                color: Qt.alpha(row.Material.foreground, 0.12)
            }
        }

        footer: Label {
            visible: root.locationModel.count === 0
            width: ListView.view.width
            height: visible ? implicitHeight : 0
            text: qsTr("No locations yet. Add the first one with the + button.")
            wrapMode: Text.Wrap
            horizontalAlignment: Text.AlignHCenter
            opacity: 0.7
            padding: 24
        }
    }

    // The "+" button is always visible (not in the selection mode): it is not part of the scrolling list. Without the
    // Clear all bar under it, the bar keeps the safe area.
    Item {
        id: addBar

        visible: !root.selecting
        anchors.bottom: parent.bottom
        anchors.left: parent.left
        anchors.right: parent.right
        height: visible ? 72 + (clearAllBar.visible ? 0 : SafeArea.margins.bottom) : 0

        AddButton {
            y: 8
            anchors.horizontalCenter: parent.horizontalCenter
            Accessible.name: qsTr("Add location")
            onClicked: locationDialog.openNew()
        }
    }

    // Hidden while the list is empty and while the selection mode is on
    footer: Pane {
        id: clearAllBar

        visible: root.locationModel.count > 0 && !root.selecting
        leftPadding: 12 + SafeArea.margins.left
        rightPadding: 12 + SafeArea.margins.right
        bottomPadding: 12 + SafeArea.margins.bottom

        Button {
            width: parent.width
            text: qsTr("Clear all")
            implicitHeight: Style.touchTarget
            onClicked: {
                clearAllDialog.count = root.locationModel.count
                clearAllDialog.open()
            }
        }
    }

    LocationDialog {
        id: locationDialog

        locationModel: root.locationModel
    }

    // The number is kept while the dialog is open (the deletion changes the model before the dialog has closed)
    ConfirmDialog {
        id: deleteSelectedDialog

        property int count: 0

        title: qsTr("Delete locations")
        message: qsTr("Delete %n location(s)?\nThe sessions that used them are not changed.", "", count)
        confirmText: qsTr("Delete")
        onConfirmed: {
            if (root.locationModel.removeSelected())
                root.cancelSelection()
        }
    }

    ConfirmDialog {
        id: clearAllDialog

        property int count: 0

        title: qsTr("Clear all")
        message: qsTr("Delete all %n location(s)?\nThe sessions that used them are not changed.", "", count)
        confirmText: qsTr("Delete all")
        onConfirmed: root.locationModel.removeAll()
    }
}
