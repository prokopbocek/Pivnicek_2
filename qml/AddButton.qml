// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material

// The round amber "+" button that adds an item
RoundButton {
    display: AbstractButton.IconOnly
    icon.source: Icons.plus
    icon.width: 32
    icon.height: 32
    padding: 12
    Material.background: Material.Amber
    Material.foreground: Style.onAccent
    Accessible.name: qsTr("Add item")
}
