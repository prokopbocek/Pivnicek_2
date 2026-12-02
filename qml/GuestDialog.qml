// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

// The guest dialog: edits the name, the gender, the age, the weight, the height, the beer grace period, the
// average beer consumption time and the sobriety threshold of the guest of the current session. Every field is
// pre-filled; a value that does not
// pass the check is replaced by its default when saving, and the dialog stays open with an info line (SPEC.MD 3.13).
Page {
    id: root

    required property GuestEditor guestEditor

    // The guest was saved
    signal finished()

    // The gender: a GuestEditor.Gender value
    property int gender: GuestEditor.Male
    // Values out of range were replaced by their defaults; the next save leaves the dialog
    property bool valuesReset: false

    title: qsTr("Guest")

    leftPadding: SafeArea.margins.left
    rightPadding: SafeArea.margins.right
    bottomPadding: SafeArea.margins.bottom

    Component.onCompleted: fill()

    // Shows the guest of the current session in the fields
    function fill() {
        const guest = guestEditor.guest()
        nameField.text = guest.name
        gender = guest.gender
        ageField.text = NumberFormat.number(guest.age, 0)
        weightField.text = NumberFormat.number(guest.weightKg, 6)
        heightField.text = NumberFormat.number(guest.heightCm, 0)
        graceField.text = NumberFormat.number(guest.beerGraceMinutes, 0)
        averageField.text = NumberFormat.number(guest.avgBeerMinutes, 0)
        thresholdField.text = NumberFormat.number(guest.sobrietyThreshold, 6)
    }

    function save() {
        const replaced = guestEditor.save(nameField.text, ageField.text, gender, weightField.text, heightField.text,
                                          graceField.text, averageField.text, thresholdField.text)
        if (replaced < 0)
            return
        if (replaced === 0) {
            finished()
            return
        }
        // Show what was stored instead of the wrong values
        fill()
        valuesReset = true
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
                Material.accent: Material.Amber
                EnterKey.type: Qt.EnterKeyNext
                onAccepted: ageField.forceActiveFocus()
            }

            RowLayout {
                spacing: 16
                Layout.fillWidth: true

                Label {
                    text: qsTr("Gender")
                    Layout.leftMargin: 4
                }
                RadioButton {
                    text: qsTr("Male")
                    checked: root.gender === GuestEditor.Male
                    Material.accent: Material.Amber
                    Layout.minimumHeight: Style.touchTarget
                    onClicked: root.gender = GuestEditor.Male
                }
                RadioButton {
                    text: qsTr("Female")
                    checked: root.gender === GuestEditor.Female
                    Material.accent: Material.Amber
                    Layout.minimumHeight: Style.touchTarget
                    onClicked: root.gender = GuestEditor.Female
                }
            }

            TextField {
                id: ageField

                placeholderText: qsTr("Age (years)")
                inputMethodHints: Qt.ImhDigitsOnly
                Layout.fillWidth: true
                Material.accent: Material.Amber
                EnterKey.type: Qt.EnterKeyNext
                onAccepted: weightField.forceActiveFocus()
            }

            TextField {
                id: weightField

                placeholderText: qsTr("Weight (kg)")
                inputMethodHints: Qt.ImhFormattedNumbersOnly
                Layout.fillWidth: true
                Material.accent: Material.Amber
                EnterKey.type: Qt.EnterKeyNext
                onAccepted: heightField.forceActiveFocus()
            }

            TextField {
                id: heightField

                placeholderText: qsTr("Height (cm)")
                inputMethodHints: Qt.ImhDigitsOnly
                Layout.fillWidth: true
                Material.accent: Material.Amber
                EnterKey.type: Qt.EnterKeyNext
                onAccepted: graceField.forceActiveFocus()
            }

            TextField {
                id: graceField

                placeholderText: qsTr("Beer grace period (minutes)")
                inputMethodHints: Qt.ImhDigitsOnly
                Layout.fillWidth: true
                Material.accent: Material.Amber
                EnterKey.type: Qt.EnterKeyNext
                onAccepted: averageField.forceActiveFocus()
            }

            TextField {
                id: averageField

                placeholderText: qsTr("Average beer consumption time (minutes)")
                inputMethodHints: Qt.ImhDigitsOnly
                Layout.fillWidth: true
                Material.accent: Material.Amber
                EnterKey.type: Qt.EnterKeyNext
                onAccepted: thresholdField.forceActiveFocus()
            }

            Label {
                text: qsTr("The default for new beer checks. A running beer check keeps its own value.")
                wrapMode: Text.Wrap
                font.pixelSize: 12
                opacity: 0.7
                Layout.fillWidth: true
                Layout.leftMargin: 4
            }

            TextField {
                id: thresholdField

                placeholderText: qsTr("Sobriety threshold (‰)")
                inputMethodHints: Qt.ImhFormattedNumbersOnly
                Layout.fillWidth: true
                Material.accent: Material.Amber
                EnterKey.type: Qt.EnterKeyDone
                onAccepted: root.save()
            }

            Label {
                visible: root.valuesReset
                text: qsTr("Values out of range were reset to the defaults.")
                wrapMode: Text.Wrap
                font.pixelSize: 12
                color: Style.error
                Layout.fillWidth: true
                Layout.leftMargin: 4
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
}
