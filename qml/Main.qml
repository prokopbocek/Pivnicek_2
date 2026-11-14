// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

import QtQuick
import QtQuick.Controls

ApplicationWindow {
    id: root

    width: 360
    height: 640
    visible: true
    title: "Pivníček 2.0"

    // The application name is the same in Czech and English, so it is not translated.
    Label {
        anchors.centerIn: parent
        text: "Pivníček 2.0"
        font.pixelSize: 32
    }
}
