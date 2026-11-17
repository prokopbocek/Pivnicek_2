// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

// The entry area at the top of the beer check screen (SPEC.MD 3.14). Row 1 looks and measures like an EntryRow of the
// standard check without the category icon: [-] name (volume, alcohol) counter [+]. Row 2 has the animated glass on the
// left, then the alcohol concentration and the sober time estimate (not shown yet, SPEC.MD milestone 28).
ColumnLayout {
    id: root

    required property SessionController sessionController

    // "+" was pressed (the beer is counted by the owner)
    signal incrementRequested()
    // "-" was pressed or the counter was pressed long (the owner asks for the confirmation and takes the last beer back)
    signal decrementRequested()

    // Whether the point (in the coordinates of this item) is on one of the buttons; a touch there is never the counting
    // gesture (3.8 rule 4)
    function isOnButton(point: point): bool {
        return minusButton.contains(minusButton.mapFromItem(root, point))
            || plusButton.contains(plusButton.mapFromItem(root, point))
    }

    spacing: 0

    // Same metrics as EntryRow
    ItemDelegate {
        id: entry

        leftPadding: 8
        rightPadding: 8
        focusPolicy: Qt.NoFocus
        Layout.fillWidth: true
        Layout.fillHeight: false

        contentItem: RowLayout {
            spacing: 8

            RoundButton {
                id: minusButton

                display: AbstractButton.IconOnly
                enabled: root.sessionController.beerCount > 0
                Layout.preferredWidth: Style.touchTarget
                Layout.preferredHeight: Style.touchTarget
                icon.source: Icons.minus
                Accessible.name: qsTr("Remove last beer")
                onClicked: root.decrementRequested()
            }

            ItemSummary {
                showIcon: false
                category: ItemCategory.Beer
                name: root.sessionController.beerName
                volumeMl: root.sessionController.beerVolumeMl
                alcohol: root.sessionController.beerAlcohol
                Layout.fillWidth: true
            }

            Label {
                id: counter

                text: root.sessionController.beerCount
                font.pixelSize: 24
                font.bold: true
                horizontalAlignment: Text.AlignHCenter
                Layout.minimumWidth: 40
                Accessible.ignored: true // the tally sheet below says it (once)

                // Takes the last beer back (after a confirmation)
                TapHandler {
                    onLongPressed: {
                        if (root.sessionController.beerCount > 0) {
                            Haptics.longPress()
                            root.decrementRequested()
                        }
                    }
                }
            }

            RoundButton {
                id: plusButton

                display: AbstractButton.IconOnly
                Layout.preferredWidth: Style.touchTarget
                Layout.preferredHeight: Style.touchTarget
                icon.source: Icons.plus
                Accessible.name: qsTr("Add a beer")
                onClicked: {
                    Haptics.confirm()
                    root.incrementRequested()
                }
            }
        }

        // Separator
        Rectangle {
            anchors.bottom: parent.bottom
            width: parent.width
            height: 1
            color: Qt.alpha(entry.Material.foreground, 0.12)
        }
    }

    RowLayout {
        spacing: 8
        Layout.fillWidth: true
        Layout.fillHeight: false
        Layout.alignment: Qt.AlignTop
        Layout.leftMargin: 8
        Layout.rightMargin: 8
        Layout.topMargin: 4
        Layout.bottomMargin: 4

        BeerGlass {
            lastBeerAt: root.sessionController.lastBeerAt
            averageMinutes: root.sessionController.averageBeerMinutes
            Layout.preferredHeight: 104
            Layout.preferredWidth: 104 * 64 / 80 // the proportions of the drawing
        }

        // The alcohol concentration (milestone 28)
        Item {
            Layout.fillWidth: true
        }

        // The sober time estimate (milestone 28)
        Item {
            Layout.fillWidth: true
        }
    }
}
