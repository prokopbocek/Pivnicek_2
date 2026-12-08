// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

// One entry of the check: [-] icon name (volume, alcohol) counter [+]; "-" at counter 0 removes the entry. The check editing
// dialog (SPEC.MD 3.14) shows the same row without the buttons and marks the primary entry.
ItemDelegate {
    id: root

    // Roles of CheckModel
    required property int index
    required property int category
    required property string name
    required property var volumeMl
    required property var alcohol
    required property int count

    // False hides "-" and "+" (the counters are counted on the check screen)
    property bool showButtons: true
    // The primary entry of a beer check is highlighted
    property bool primaryEntry: false
    // False when the owner does not remove entries: a long press does nothing and "-" is disabled at counter 0 (the list of
    // the standard entries under the primary entry of a beer check, SPEC.MD 3.14)
    property bool removable: true
    // False where the category is known from the context (the beer check)
    property bool showIcon: true

    signal incrementRequested()
    signal decrementRequested()
    // Long press on the row
    signal removeRequested()

    leftPadding: 8
    rightPadding: 8
    highlighted: root.primaryEntry
    Accessible.description: root.primaryEntry ? qsTr("Primary entry") : ""

    onPressAndHold: {
        if (!root.removable)
            return
        Haptics.longPress()
        removeRequested()
    }

    contentItem: RowLayout {
        spacing: 8

        RoundButton {
            visible: root.showButtons
            enabled: root.removable || root.count > 0
            display: AbstractButton.IconOnly
            Layout.preferredWidth: Style.touchTarget
            Layout.preferredHeight: Style.touchTarget
            icon.source: Icons.minus
            Accessible.name: qsTr("Decrease")
            onClicked: root.decrementRequested()
        }

        ItemSummary {
            category: root.category
            name: root.name
            volumeMl: root.volumeMl
            alcohol: root.alcohol
            showIcon: root.showIcon
            Layout.fillWidth: true
        }

        Label {
            text: root.count
            font.pixelSize: 24
            font.bold: true
            horizontalAlignment: Text.AlignHCenter
            Layout.minimumWidth: 40
        }

        RoundButton {
            visible: root.showButtons
            display: AbstractButton.IconOnly
            Layout.preferredWidth: Style.touchTarget
            Layout.preferredHeight: Style.touchTarget
            icon.source: Icons.plus
            Accessible.name: qsTr("Increase")
            onClicked: root.incrementRequested()
        }
    }

    // The mark of the primary entry
    Rectangle {
        visible: root.primaryEntry
        anchors.left: parent.left
        anchors.top: parent.top
        anchors.bottom: parent.bottom
        width: 4
        color: Material.accent
    }

    // Separator
    Rectangle {
        anchors.bottom: parent.bottom
        width: parent.width
        height: 1
        color: Qt.alpha(root.Material.foreground, 0.12)
    }
}
