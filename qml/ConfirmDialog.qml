// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

import QtQuick
import QtQuick.Controls

// A modal question with a confirm and a cancel button
Dialog {
    id: root

    Overlay.modal: Rectangle {
        color: Style.modalDim
    }

    property string message
    property string confirmText: qsTr("OK")

    signal confirmed()

    modal: true
    anchors.centerIn: Overlay.overlay
    width: Math.min(360, Overlay.overlay ? Overlay.overlay.width - 48 : 360)

    Label {
        width: parent.width
        text: root.message
        wrapMode: Text.Wrap
    }

    footer: DialogButtonBox {
        DialogButton {
            text: qsTr("Cancel")
            DialogButtonBox.buttonRole: DialogButtonBox.RejectRole
        }
        DialogButton {
            text: root.confirmText
            DialogButtonBox.buttonRole: DialogButtonBox.AcceptRole
        }
    }

    onAccepted: confirmed()
}
