// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material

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

        Label {
            anchors.verticalCenter: parent.verticalCenter
            leftPadding: 16
            text: "Pivníček 2.0"
            font.pixelSize: 20
            font.weight: Font.Medium
        }
    }

    // Placeholder until the check list is implemented (Milestone 3)
    Label {
        anchors.centerIn: parent
        visible: root.checkModel.count === 0
        text: qsTr("The check is empty")
    }
}
