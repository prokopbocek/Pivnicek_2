// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

pragma ComponentBehavior: Bound

import QtQuick

// The check screen of a session in the new session state: the two check types to choose from (SPEC.MD 3.7)
Item {
    id: root

    // The beer check needs the beer selection (milestone 18); until then its icon is shown but cannot be chosen
    property bool beerCheckAvailable: false

    signal beerCheckChosen()
    signal standardCheckChosen()

    Flow {
        anchors.centerIn: parent
        width: Math.min(parent.width - 32, 2 * 156 + spacing)
        spacing: 16

        CheckTypeButton {
            text: qsTr("Beer check")
            icon.source: Icons.beer
            enabled: root.beerCheckAvailable
            onClicked: root.beerCheckChosen()
        }

        CheckTypeButton {
            text: qsTr("Standard check")
            icon.source: Icons.receipt
            onClicked: root.standardCheckChosen()
        }
    }
}
