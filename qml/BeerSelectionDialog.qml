// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material

// The choice of the beer of a new beer check (SPEC.MD 3.8 rule 1): the beers of the menu, with the default one
// selected. Start confirms the choice.
Dialog {
    id: root

    Overlay.modal: Rectangle {
        color: Style.modalDim
    }

    required property BeerModel beerModel

    // The item id of the selected beer; -1 = none
    property int selectedId: -1

    // The user confirmed the beer with this item id
    signal beerChosen(int itemId)

    // Opens the dialog with the default beer selected
    function show() {
        selectedId = beerModel.defaultItemId()
        open()
        list.positionViewAtIndex(Math.max(0, beerModel.indexOfId(selectedId)), ListView.Contain)
    }

    title: qsTr("Choose a beer")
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
        model: root.beerModel
        implicitHeight: contentHeight

        ScrollBar.vertical: ScrollBar {}

        delegate: RadioDelegate {
            id: row

            required property int itemId
            required property int category
            required property string name
            required property var volumeMl
            required property var alcohol

            width: ListView.view.width
            leftPadding: 24
            rightPadding: 64 // room for the indicator
            checked: row.itemId === root.selectedId
            Accessible.role: Accessible.RadioButton
            Accessible.name: NumberFormat.revision >= 0 ? row.name + ", " + NumberFormat.details(row.volumeMl, row.alcohol) : ""
            Accessible.checked: row.checked
            Accessible.onPressAction: row.clicked()
            onClicked: root.selectedId = row.itemId

            // The style puts the indicator of a delegate without text in the middle; keep it at the right edge
            indicator: Rectangle {
                x: row.width - width - 24
                y: (row.height - height) / 2
                implicitWidth: 20
                implicitHeight: 20
                radius: width / 2
                color: "transparent"
                border.width: 2
                border.color: row.checked ? Material.accentColor : Material.foreground
                opacity: row.checked ? 1 : 0.6

                Rectangle {
                    anchors.centerIn: parent
                    width: 10
                    height: 10
                    radius: width / 2
                    color: Material.accentColor
                    visible: row.checked
                }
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
        DialogButton {
            text: qsTr("Start")
            enabled: root.selectedId >= 0
            DialogButtonBox.buttonRole: DialogButtonBox.AcceptRole
        }
    }

    onAccepted: beerChosen(selectedId)
}
