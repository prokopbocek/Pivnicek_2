// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

pragma Singleton

import QtQuick

// Colours that the Material style does not choose well by itself
QtObject {
    // Text and icons on an amber background (white would not be readable on it)
    readonly property color onAccent: "#1C1B1F"
    // App bar in the dark theme: dark amber, so that it matches the light system status bar icons
    readonly property color darkToolBar: "#5D4300"
}
