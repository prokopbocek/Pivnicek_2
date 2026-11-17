// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

import QtQuick
import QtQuick.Controls
import QtQuick.Layouts

// Category icon, name and "volume · alcohol" of an item. Used in the rows of the check, of the configuration and
// of the item picker.
RowLayout {
    id: root

    property int category: ItemCategory.Beer
    property string name
    property var volumeMl
    property var alcohol
    // False when the owner (a list row) is the one element that a screen reader reads
    property bool readable: true
    // False where the category is known from the context (the beer check)
    property bool showIcon: true

    // "500 ml · 4,7 %"; empty for food. (The revision makes it evaluated again when the language changes.)
    readonly property string details: NumberFormat.revision >= 0 ? NumberFormat.details(volumeMl, alcohol) : ""

    spacing: 12

    Image {
        visible: root.showIcon
        source: Icons.forCategory(root.category)
        sourceSize: Qt.size(36, 36)
        Layout.preferredWidth: 36
        Layout.preferredHeight: 36
    }

    ColumnLayout {
        spacing: 0
        Layout.fillWidth: true

        Label {
            text: root.name
            font.pixelSize: 18
            elide: Text.ElideRight
            Layout.fillWidth: true
            Accessible.ignored: !root.readable
        }
        Label {
            visible: root.details !== ""
            text: root.details
            font.pixelSize: 13
            opacity: 0.7
            elide: Text.ElideRight
            Layout.fillWidth: true
            Accessible.ignored: !root.readable
        }
    }
}
