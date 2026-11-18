// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

// Dialog to choose one of the configured items; choosing an item closes the dialog
Dialog {
    id: root

    Overlay.modal: Rectangle {
        color: Style.modalDim
    }

    required property MenuItemModel menuItemModel

    // The user chose the item with this id
    signal picked(int itemId)

    title: qsTr("Choose an item")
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
        clip: true
        model: root.menuItemModel
        implicitHeight: contentHeight

        ScrollBar.vertical: ScrollBar {}

        delegate: ItemDelegate {
            id: row

            required property int itemId
            required property int category
            required property string name
            required property var volumeMl
            required property var alcohol

            width: ListView.view.width
            leftPadding: 24
            rightPadding: 24
            // One element for a screen reader: the name and the details, and the tap
            Accessible.role: Accessible.Button
            Accessible.name: NumberFormat.revision >= 0 ? row.name + ", " + NumberFormat.details(row.volumeMl, row.alcohol) : ""
            Accessible.onPressAction: row.clicked()
            onClicked: {
                root.picked(itemId)
                root.close()
            }

            contentItem: ItemSummary {
                category: row.category
                name: row.name
                volumeMl: row.volumeMl
                alcohol: row.alcohol
                readable: false
            }
        }
    }

    footer: DialogButtonBox {
        DialogButton {
            text: qsTr("Cancel")
            DialogButtonBox.buttonRole: DialogButtonBox.RejectRole
        }
    }
}
