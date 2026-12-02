// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

// The choice of the primary item of a new beer check (SPEC.MD 3.8 rule 1): the beers, drinks and wines of the menu, one
// category at a time by the toolbar, with the default item selected. Start confirms the choice.
Dialog {
    id: root

    Overlay.modal: Rectangle {
        color: Style.modalDim
    }

    required property PrimaryItemModel primaryItemModel

    // The item id of the selected item; -1 = none
    property int selectedId: -1

    // The user confirmed the item with this id
    signal beerChosen(int itemId)

    // Opens the dialog with the default item selected, in its category
    function show() {
        selectedId = primaryItemModel.defaultItemId()
        primaryItemModel.category = primaryItemModel.defaultCategory()
        open()
        list.positionViewAtIndex(Math.max(0, primaryItemModel.indexOfId(selectedId)), ListView.Contain)
    }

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

    contentItem: ColumnLayout {
        spacing: 0

        CategoryBar {
            category: root.primaryItemModel.category
            categories: [ItemCategory.Beer, ItemCategory.Drink, ItemCategory.Wine]
            Layout.fillWidth: true
            Layout.topMargin: 8
            Layout.leftMargin: 16
            Layout.rightMargin: 16
            onSelected: value => {
                root.primaryItemModel.category = value
                // An item of another category is not visible, so it is not kept selected
                if (root.primaryItemModel.indexOfId(root.selectedId) < 0)
                    root.selectedId = -1
            }
        }

        ListView {
            id: list

            clip: true
            model: root.primaryItemModel
            implicitHeight: contentHeight
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.topMargin: 8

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

            footer: Label {
                visible: root.primaryItemModel.count === 0
                width: ListView.view.width
                height: visible ? implicitHeight : 0
                text: qsTr("No items in this category.")
                wrapMode: Text.Wrap
                horizontalAlignment: Text.AlignHCenter
                opacity: 0.7
                padding: 24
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
