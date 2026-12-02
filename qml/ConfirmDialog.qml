// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

import QtQuick
import QtQuick.Controls

// A modal question answered with OK / Cancel; the title and the message say what is going to happen.
// The text is two steps larger than the default (Style.confirmFontSteps)
Dialog {
    id: root

    Overlay.modal: Rectangle {
        color: Style.modalDim
    }

    property string message

    signal confirmed()

    modal: true
    anchors.centerIn: Overlay.overlay
    width: Math.min(400, Overlay.overlay ? Overlay.overlay.width - 48 : 400)

    header: Label {
        visible: root.title.length > 0
        text: root.title
        elide: Text.ElideRight
        font.bold: true
        font.pixelSize: Style.confirmFontSize(Style.baseFontSize + 2)
        leftPadding: 24
        rightPadding: 24
        topPadding: 24
        bottomPadding: 8
    }

    Label {
        width: parent.width
        text: root.message
        wrapMode: Text.Wrap
        font.pixelSize: Style.confirmFontSize(Style.baseFontSize)
    }

    footer: DialogButtonBox {
        DialogButton {
            text: qsTr("Cancel")
            font.pixelSize: Style.confirmFontSize(Style.baseFontSize)
            DialogButtonBox.buttonRole: DialogButtonBox.RejectRole
        }
        DialogButton {
            text: qsTr("OK")
            font.pixelSize: Style.confirmFontSize(Style.baseFontSize)
            DialogButtonBox.buttonRole: DialogButtonBox.AcceptRole
        }
    }

    onAccepted: confirmed()
}
