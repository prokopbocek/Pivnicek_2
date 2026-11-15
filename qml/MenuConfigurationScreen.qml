// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

// The menu configuration screen: tap an item to edit it, the "+" button at the end adds a new one
Page {
    id: root

    required property MenuItemModel menuItemModel

    signal addRequested()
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

    ListView {
        id: list

        anchors.fill: parent
        clip: true
        model: root.menuItemModel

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

        footer: ColumnLayout {
            width: ListView.view.width
            spacing: 0

            Label {
                visible: root.menuItemModel.count === 0
                text: qsTr("No items yet. Add the first one with the + button.")
                wrapMode: Text.Wrap
                horizontalAlignment: Text.AlignHCenter
                opacity: 0.7
                Layout.fillWidth: true
                Layout.margins: 24
            }

            Item {
                Layout.fillWidth: true
                Layout.preferredHeight: 88

                AddButton {
                    anchors.centerIn: parent
                    onClicked: root.addRequested()
                }
            }
        }
    }
}
