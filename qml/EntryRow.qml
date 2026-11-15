// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

// One entry of the check: [-] icon name (volume, alcohol) counter [+]; "-" at counter 0 removes the entry
ItemDelegate {
    id: root

    // Roles of CheckModel
    required property int index
    required property int category
    required property string name
    required property var volumeMl
    required property var alcohol
    required property int count

    signal incrementRequested()
    signal decrementRequested()
    // Long press on the row
    signal removeRequested()

    leftPadding: 8
    rightPadding: 8

    onPressAndHold: {
        Haptics.longPress()
        removeRequested()
    }

    contentItem: RowLayout {
        spacing: 8

        RoundButton {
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
            display: AbstractButton.IconOnly
            Layout.preferredWidth: Style.touchTarget
            Layout.preferredHeight: Style.touchTarget
            icon.source: Icons.plus
            Accessible.name: qsTr("Increase")
            onClicked: root.incrementRequested()
        }
    }

    // Separator
    Rectangle {
        anchors.bottom: parent.bottom
        width: parent.width
        height: 1
        color: Qt.alpha(root.Material.foreground, 0.12)
    }
}
