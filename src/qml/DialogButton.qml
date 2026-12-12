// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material

// A text button of a dialog (Cancel, Remove...)
Button {
    flat: true
    implicitHeight: Style.touchTarget
    implicitWidth: Math.max(implicitContentWidth + leftPadding + rightPadding, Style.touchTarget + 16)
    Material.foreground: Style.textButton
}
