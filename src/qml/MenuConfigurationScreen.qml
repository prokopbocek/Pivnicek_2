// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

// The menu configuration screen: the category toolbar filters the list (SPEC.MD 3.19), tap an item to edit it, the
// "+" button below the list (always visible) adds a new one of the selected category
Page {
    id: root

    required property MenuItemModel menuItemModel

    // The category selected in the toolbar; the list shows only its items
    property int category: ItemCategory.Beer

    // Add a new item of the given category
    signal addRequested(int category)
    signal editRequested(int itemId)
    // The "Go to check" button was pressed
    signal goToCheckRequested()

    // The same word in Czech and in English
    title: qsTr("Menu")

    leftPadding: SafeArea.margins.left
    rightPadding: SafeArea.margins.right

    footer: Pane {
        leftPadding: 12 + SafeArea.margins.left
        rightPadding: 12 + SafeArea.margins.right
        bottomPadding: 12 + SafeArea.margins.bottom

        Button {
            width: parent.width
            text: qsTr("Go to check")
            implicitHeight: Style.touchTarget
            onClicked: root.goToCheckRequested()
        }
    }

    // The items of the selected category, in the order of the menu
    MenuCategoryModel {
        id: filteredItems

        menuItemModel: root.menuItemModel
        category: root.category
    }

    CategoryBar {
        id: categoryBar

        anchors.top: parent.top
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.topMargin: 8
        anchors.leftMargin: 16
        anchors.rightMargin: 16
        category: root.category
        onSelected: value => root.category = value
    }

    ListView {
        id: list

        anchors.top: categoryBar.bottom
        anchors.topMargin: 8
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.bottom: addBar.top
        clip: true
        model: filteredItems

        ScrollBar.vertical: ScrollBar {}

        delegate: ItemDelegate {
            id: row

            required property int itemId
            required property int category
            required property string name
            required property var volumeMl
            required property var alcohol

            width: ListView.view.width
            leftPadding: 16
            rightPadding: 16
            onClicked: root.editRequested(itemId)

            contentItem: RowLayout {
                spacing: 16

                ItemSummary {
                    category: row.category
                    name: row.name
                    volumeMl: row.volumeMl
                    alcohol: row.alcohol
                    Layout.fillWidth: true
                }

                // Shows that the row can be edited (tapping anywhere on the row does the same)
                ToolButton {
                    display: AbstractButton.IconOnly
                    Layout.minimumWidth: Style.touchTarget
                    Layout.minimumHeight: Style.touchTarget
                    icon.source: Icons.edit
                    focusPolicy: Qt.NoFocus
                    opacity: 0.6
                    Accessible.name: qsTr("Edit item")
                    onClicked: root.editRequested(row.itemId)
                }
            }

            Rectangle {
                anchors.bottom: parent.bottom
                width: parent.width
                height: 1
                color: Qt.alpha(row.Material.foreground, 0.12)
            }
        }

        footer: Label {
            visible: filteredItems.count === 0
            width: ListView.view.width
            height: visible ? implicitHeight : 0
            text: qsTr("No items in this category yet. Add one with the + button.")
            wrapMode: Text.Wrap
            horizontalAlignment: Text.AlignHCenter
            opacity: 0.7
            padding: 24
        }
    }

    // The "+" button is always visible: it is not part of the scrolling list
    Item {
        id: addBar

        anchors.bottom: parent.bottom
        anchors.left: parent.left
        anchors.right: parent.right
        height: 72

        AddButton {
            anchors.centerIn: parent
            onClicked: root.addRequested(root.category)
        }
    }
}
