// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material

// A big icon with a caption under it: one of the check types of the new session screen
Button {
    id: root

    implicitWidth: 156
    implicitHeight: 176
    flat: true
    display: AbstractButton.TextUnderIcon
    icon.width: 88
    icon.height: 88
    icon.color: "transparent" // the icons are coloured; no tinting
    font.pixelSize: 16
    opacity: enabled ? 1 : 0.4
}
