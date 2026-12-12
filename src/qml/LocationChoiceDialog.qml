// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material

// The choice of the location when a session starts (SPEC.MD 3.12): a radio list of the locations with the default one
// selected. OK chooses the selected location, Skip starts without one; Back or a tap outside cancels the start.
Dialog {
    id: root

    Overlay.modal: Rectangle {
        color: Style.modalDim
    }

    required property LocationModel locationModel

    // The id of the selected location; -1 = none
    property int selectedId: -1

    // The user confirmed the location with this id
    signal locationChosen(int locationId)
    // The user chose to start without a location
    signal skipped()

    // Opens the dialog with the last used location (or the first one) selected
    function show() {
        selectedId = locationModel.defaultLocationId()
        open()
        list.positionViewAtIndex(Math.max(0, locationModel.indexOfId(selectedId)), ListView.Contain)
    }

    title: qsTr("Choose a location")
    modal: true
    anchors.centerIn: Overlay.overlay
    width: Math.min(400, Overlay.overlay ? Overlay.overlay.width - 32 : 400)
    // Short lists are as high as their content, long ones scroll
    height: Math.min(implicitHeight, Overlay.overlay ? Overlay.overlay.height - 96 : implicitHeight)
    leftPadding: 0
    rightPadding: 0
    topPadding: 0
    bottomPadding: 0

    contentItem: ListView {
        id: list

        clip: true
        model: root.locationModel
        implicitHeight: contentHeight

        ScrollBar.vertical: ScrollBar {}

        delegate: RadioDelegate {
            id: row

            required property int locationId
            required property string name

            width: ListView.view.width
            leftPadding: 24
            rightPadding: 24
            text: row.name
            checked: row.locationId === root.selectedId
            onClicked: root.selectedId = row.locationId
        }
    }

    footer: DialogButtonBox {
        DialogButton {
            text: qsTr("Skip")
            DialogButtonBox.buttonRole: DialogButtonBox.ResetRole
            onClicked: {
                root.skipped()
                root.close()
            }
        }
        DialogButton {
            text: qsTr("OK")
            enabled: root.selectedId >= 0
            DialogButtonBox.buttonRole: DialogButtonBox.AcceptRole
        }
    }

    onAccepted: locationChosen(selectedId)
}
