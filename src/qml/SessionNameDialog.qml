// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

// The name of the active session (SPEC.MD 3.7), opened by a touch on the title of the check screen. OK is available while
// the name is not empty (after trimming); the date and the location are not touched.
Dialog {
    id: root

    Overlay.modal: Rectangle {
        color: Style.modalDim
    }

    required property SessionController sessionController

    // The user changed the text; an empty field is not reported before that
    property bool edited: false

    readonly property bool valid: nameField.text.trim() !== ""

    function openEdit() {
        root.edited = false
        nameField.text = root.sessionController.name
        root.open()
    }

    function save() {
        if (root.valid)
            root.accept()
    }

    title: qsTr("Session name")
    modal: true
    // In the upper part, so that the on-screen keyboard does not cover the field
    x: Overlay.overlay ? (Overlay.overlay.width - width) / 2 : 0
    y: Overlay.overlay ? Overlay.overlay.height / 6 : 0
    width: Math.min(360, Overlay.overlay ? Overlay.overlay.width - 48 : 360)

    contentItem: ColumnLayout {
        spacing: 4

        TextField {
            id: nameField

            placeholderText: qsTr("Name")
            Layout.fillWidth: true
            Material.accent: root.edited && !root.valid ? Material.Red : Material.Amber
            EnterKey.type: Qt.EnterKeyDone
            onTextEdited: root.edited = true
            onAccepted: root.save()
        }

        Label {
            visible: root.edited && !root.valid
            text: qsTr("Enter a name.")
            wrapMode: Text.Wrap
            font.pixelSize: 12
            color: Style.error
            Layout.fillWidth: true
            Layout.leftMargin: 4
        }
    }

    footer: DialogButtonBox {
        DialogButton {
            text: qsTr("Cancel")
            DialogButtonBox.buttonRole: DialogButtonBox.RejectRole
        }
        DialogButton {
            text: qsTr("OK")
            enabled: root.valid
            DialogButtonBox.buttonRole: DialogButtonBox.AcceptRole
        }
    }

    onOpened: nameField.forceActiveFocus()
    onAccepted: root.sessionController.renameSession(nameField.text)
}
