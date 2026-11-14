// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

// One row of the check: [-] icon name (volume, alcohol) counter [+]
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

    // "500 ml · 4,7 %"; empty for food
    readonly property string details: {
        const parts = []
        if (volumeMl != null)
            parts.push(qsTr("%1 ml").arg(volumeMl))
        if (alcohol != null)
            parts.push(qsTr("%1%").arg(Number(alcohol).toLocaleString(Qt.locale(), "f", 1)))
        return parts.join(" · ")
    }

    leftPadding: 8
    rightPadding: 8

    onPressAndHold: removeRequested()

    contentItem: RowLayout {
        spacing: 8

        RoundButton {
            display: AbstractButton.IconOnly
            icon.source: Icons.minus
            enabled: root.count > 0
            Accessible.name: qsTr("Decrease")
            onClicked: root.decrementRequested()
        }

        Image {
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
            }
            Label {
                visible: root.details !== ""
                text: root.details
                font.pixelSize: 13
                opacity: 0.7
                elide: Text.ElideRight
                Layout.fillWidth: true
            }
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
