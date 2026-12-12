// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

pragma Singleton

import QtQuick

// Sizes and colours that the Material style does not choose well by itself
QtObject {
    // Minimum size of everything that can be tapped (dp)
    readonly property int touchTarget: 48

    readonly property bool dark: Qt.styleHints.colorScheme === Qt.Dark

    // Font size of ordinary text (px), the default of the application font
    readonly property int baseFontSize: Application.font.pixelSize > 0 ? Application.font.pixelSize : 14
    // One "step" of a larger font and the number of steps of the confirmation dialogs (ConfirmDialog)
    readonly property int fontStep: 2
    readonly property int confirmFontSteps: 2
    function confirmFontSize(size: int): int {
        return size + confirmFontSteps * fontStep
    }

    // The dim behind a modal dialog: the Material style dims the dark theme with a light colour, which turns the whole
    // screen grey; a dark dim keeps the dark theme dark
    readonly property color modalDim: dark ? "#A6000000" : "#52000000"

    // Text and icons on an amber background (white would not be readable on it)
    readonly property color onAccent: "#1C1B1F"
    // App bar in the dark theme: dark amber, so that it matches the light system status bar icons
    readonly property color darkToolBar: "#5D4300"

    // Text buttons (Cancel, Remove...): the amber of the theme is not readable on a white / dark dialog
    readonly property color textButton: dark ? "#FFD866" : "#7A5900"
    // Error messages and the Delete button
    readonly property color error: dark ? "#F2B8B5" : "#B3261C"
}
