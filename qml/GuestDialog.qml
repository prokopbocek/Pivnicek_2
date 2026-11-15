// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

// The guest dialog: edits the name, the age, the gender and the weight of the guest of the current session
Page {
    id: root

    required property GuestEditor guestEditor

    // The guest was saved
    signal finished()

    // The errors are shown after the first attempt to save
    property bool showErrors: false
    // GuestEditor.InvalidField flags of the values entered so far
    readonly property int errors: guestEditor.validate(nameField.text, ageField.text, genderBox.currentValue,
                                                       weightField.text)

    title: qsTr("Guest")

    leftPadding: SafeArea.margins.left
    rightPadding: SafeArea.margins.right
    bottomPadding: SafeArea.margins.bottom

    Component.onCompleted: {
        const guest = guestEditor.guest()
        nameField.text = guest.name
        ageField.text = NumberFormat.number(guest.age, 0)
        genderBox.currentIndex = Math.max(0, genderBox.indexOfValue(guest.gender))
        weightField.text = NumberFormat.number(guest.weightKg, 6)
    }

    // Whether the value of the field with the given GuestEditor.InvalidField flag is wrong and the error is shown
    function invalid(flag: int): bool {
        return showErrors && (errors & flag) !== 0
    }

    function save() {
        showErrors = true
        if (errors !== 0)
            return
        if (guestEditor.save(nameField.text, ageField.text, genderBox.currentValue, weightField.text))
            finished()
    }

    Flickable {
        anchors.fill: parent
        contentHeight: form.implicitHeight + 32
        boundsBehavior: Flickable.StopAtBounds
        interactive: contentHeight > height
        clip: true

        ScrollBar.vertical: ScrollBar {}

        ColumnLayout {
            id: form

            x: 16
            y: 16
            width: parent.width - 32
            spacing: 8

            TextField {
                id: nameField

                placeholderText: qsTr("Name")
                Layout.fillWidth: true
                Material.accent: root.invalid(GuestEditor.NameInvalid) ? Material.Red : Material.Amber
                EnterKey.type: Qt.EnterKeyNext
                onAccepted: ageField.forceActiveFocus()
            }
            ErrorLabel {
                shown: root.invalid(GuestEditor.NameInvalid)
                text: qsTr("Enter a name.")
            }

            TextField {
                id: ageField

                placeholderText: qsTr("Age (years)")
                inputMethodHints: Qt.ImhDigitsOnly
                Layout.fillWidth: true
                Material.accent: root.invalid(GuestEditor.AgeInvalid) ? Material.Red : Material.Amber
                EnterKey.type: Qt.EnterKeyNext
                onAccepted: weightField.forceActiveFocus()
            }
            ErrorLabel {
                shown: root.invalid(GuestEditor.AgeInvalid)
                text: qsTr("Enter the age as a whole number from 1 to 120, or leave it empty.")
            }

            ComboBox {
                id: genderBox

                textRole: "text"
                valueRole: "value"
                Accessible.name: qsTr("Gender")
                Layout.fillWidth: true
                Layout.minimumHeight: Style.touchTarget
                model: [
                    {value: GuestEditor.NotSpecified, text: qsTr("Gender: not specified")},
                    {value: GuestEditor.Male, text: qsTr("Gender: male")},
                    {value: GuestEditor.Female, text: qsTr("Gender: female")},
                    {value: GuestEditor.Other, text: qsTr("Gender: other")}
                ]
            }

            TextField {
                id: weightField

                placeholderText: qsTr("Weight (kg)")
                inputMethodHints: Qt.ImhFormattedNumbersOnly
                Layout.fillWidth: true
                Material.accent: root.invalid(GuestEditor.WeightInvalid) ? Material.Red : Material.Amber
                EnterKey.type: Qt.EnterKeyDone
                onAccepted: root.save()
            }
            ErrorLabel {
                shown: root.invalid(GuestEditor.WeightInvalid)
                text: qsTr("Enter the weight in kg from 1 to 500, or leave it empty.")
            }

            Button {
                text: qsTr("Save")
                implicitHeight: Style.touchTarget
                Material.background: Material.Amber
                Material.foreground: Style.onAccent
                Layout.fillWidth: true
                Layout.topMargin: 16
                onClicked: root.save()
            }
        }
    }

    // Red text under a field with a wrong value
    component ErrorLabel: Label {
        property bool shown: false

        visible: shown
        wrapMode: Text.Wrap
        font.pixelSize: 12
        color: Style.error
        Layout.fillWidth: true
        Layout.leftMargin: 4
    }
}
