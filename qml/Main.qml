// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

ApplicationWindow {
    id: root

    width: 360
    height: 640
    visible: true
    title: "Pivníček 2.0"

    // Created in C++ (main.cpp)
    required property MenuItemModel menuItemModel
    required property CheckModel checkModel

    // Light / dark follows the system setting
    Material.theme: Material.System
    Material.primary: Material.Amber
    Material.accent: Material.Amber

    // The application name is the same in Czech and English, so it is not translated.
    header: ToolBar {
        // Dark amber in dark mode, so it matches the light system status bar icons
        Material.primary: Qt.styleHints.colorScheme === Qt.Dark ? "#5D4300" : Material.Amber

        RowLayout {
            anchors.fill: parent

            Label {
                text: "Pivníček 2.0"
                font.pixelSize: 20
                font.weight: Font.Medium
                leftPadding: 16
                Layout.fillWidth: true
            }

            ToolButton {
                id: menuButton

                display: AbstractButton.IconOnly
                icon.source: Icons.menu
                Accessible.name: qsTr("Menu")
                onClicked: mainMenu.open()

                Menu {
                    id: mainMenu

                    x: menuButton.width - width
                    y: menuButton.height
                    width: Math.max(implicitWidth, 280)

                    MenuItem {
                        text: qsTr("Menu Configuration")
                        icon.source: Icons.edit
                        // TODO Milestone 4: open the configuration screen
                    }
                }
            }
        }
    }

    CheckPage {
        anchors.fill: parent
        checkModel: root.checkModel
        // TODO Milestone 5: choose an item to add (or go to the configuration when nothing is configured)
    }

    footer: Pane {
        Button {
            width: parent.width
            text: qsTr("Clear Check")
            enabled: root.checkModel.count > 0
            onClicked: clearDialog.open()
        }
    }

    ConfirmDialog {
        id: clearDialog

        title: qsTr("Clear Check")
        message: qsTr("Remove all items from the check?")
        confirmText: qsTr("Clear")
        onConfirmed: root.checkModel.clear()
    }
}
