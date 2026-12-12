// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

// Dialog to choose one of the configured items; the category toolbar filters the list (SPEC.MD 3.19) and keeps its
// selection while the application runs; choosing an item closes the dialog
Dialog {
    id: root

    Overlay.modal: Rectangle {
        color: Style.modalDim
    }

    required property MenuItemModel menuItemModel

    // The category selected in the toolbar; the list shows only its items
    property int category: ItemCategory.Beer
    // The categories of the toolbar (the beer check offers beer, drinks and wine only, SPEC.MD 3.8)
    property list<int> categories: [ItemCategory.Beer, ItemCategory.Drink, ItemCategory.Wine, ItemCategory.Food]
    // The ids of the items that are not offered (already on the check that is being edited)
    property list<int> excludedItemIds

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

    // The items of the selected category, in the order of the menu
    MenuCategoryModel {
        id: filteredItems

        menuItemModel: root.menuItemModel
        category: root.category
        excludedItemIds: root.excludedItemIds
    }

    contentItem: ColumnLayout {
        spacing: 0

        CategoryBar {
            category: root.category
            categories: root.categories
            Layout.fillWidth: true
            Layout.topMargin: 8
            Layout.leftMargin: 16
            Layout.rightMargin: 16
            onSelected: value => root.category = value
        }

        ListView {
            clip: true
            model: filteredItems
            implicitHeight: contentHeight
            Layout.fillWidth: true
            Layout.fillHeight: true
            Layout.topMargin: 8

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

            footer: Label {
                visible: filteredItems.count === 0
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
    }
}
