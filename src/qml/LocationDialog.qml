// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

// The name of a location (SPEC.MD 3.12): adds a new one (openNew) or renames an existing one (openRename). OK is
// available while the name is valid: not empty and not used by another location (case-insensitive).
Dialog {
    id: root

    Overlay.modal: Rectangle {
        color: Style.modalDim
    }

    required property LocationModel locationModel

    // Id of the renamed location, -1 for a new one
    property int locationId: -1
    // The user changed the text; an empty field is not reported before that
    property bool edited: false

    readonly property bool isNew: root.locationId < 0
    // LocationModel.InvalidField flags of the name entered so far
    readonly property int errors: root.locationModel.validate(nameField.text, root.locationId)
    readonly property bool showError: (root.errors & LocationModel.NameTaken) !== 0
                                      || (root.edited && (root.errors & LocationModel.NameMissing) !== 0)

    function openNew() {
        root.locationId = -1
        root.edited = false
        nameField.text = ""
        root.open()
    }

    function openRename(id: int, name: string) {
        root.locationId = id
        root.edited = false
        nameField.text = name
        root.open()
    }

    function save() {
        if (root.errors !== 0)
            return
        root.accept()
    }

    title: root.isNew ? qsTr("New location") : qsTr("Rename location")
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
            Material.accent: root.showError ? Material.Red : Material.Amber
            EnterKey.type: Qt.EnterKeyDone
            onTextEdited: root.edited = true
            onAccepted: root.save()
        }

        Label {
            visible: root.showError
            text: (root.errors & LocationModel.NameTaken) !== 0
                  ? qsTr("A location with this name already exists.")
                  : qsTr("Enter a name.")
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
            enabled: root.errors === 0
            DialogButtonBox.buttonRole: DialogButtonBox.AcceptRole
        }
    }

    onOpened: nameField.forceActiveFocus()
    onAccepted: {
        if (root.isNew)
            root.locationModel.add(nameField.text)
        else
            root.locationModel.rename(root.locationId, nameField.text)
    }
}
