// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

// The session dialog: edits the name, the date and the location of a closed session, deletes it, and shows a summary of
// its check (read-only): the entries with their counters and the total. Save and Delete are at the bottom of the screen.
Page {
    id: root

    required property SessionModel sessionModel
    required property int sessionId

    // The session was saved or deleted
    signal finished()

    // The date being edited as text in the form yyyy-mm-dd
    property string dateText
    // Name of the session as it is stored
    property string savedName
    // What was on the check: the entries with a counter greater than 0, and the total price
    property var entries: []
    property real total: 0
    // The errors are shown after the first attempt to save
    property bool showErrors: false
    // SessionModel.InvalidField flags of the values entered so far
    readonly property int errors: sessionModel.validate(nameField.text, dateText)
    // The date in the format of the language (SPEC.MD 2.1)
    readonly property string dateDisplay: {
        const parts = dateText.split("-")
        const date = new Date(parseInt(parts[0]), parseInt(parts[1]) - 1, parseInt(parts[2]))
        return isNaN(date.getTime()) || NumberFormat.revision < 0 ? "" : NumberFormat.date(date)
    }

    title: qsTr("Session")

    leftPadding: SafeArea.margins.left
    rightPadding: SafeArea.margins.right
    bottomPadding: SafeArea.margins.bottom

    Component.onCompleted: {
        const session = sessionModel.get(sessionModel.indexOfId(sessionId))
        savedName = session.name
        entries = sessionModel.entries(sessionId)
        total = sessionModel.total(sessionId)
        nameField.text = session.name
        locationField.text = session.location
        dateText = Qt.formatDate(session.sessionDate, "yyyy-MM-dd")
    }

    // Whether the value of the field with the given SessionModel.InvalidField flag is wrong and the error is shown
    function invalid(flag: int): bool {
        return showErrors && (errors & flag) !== 0
    }

    function save() {
        showErrors = true
        if (errors !== 0)
            return
        if (sessionModel.updateSession(sessionId, nameField.text, dateText, locationField.text))
            finished()
    }

    ColumnLayout {
        anchors.fill: parent
        spacing: 0

        Flickable {
            contentHeight: form.implicitHeight + 32
            boundsBehavior: Flickable.StopAtBounds
            interactive: contentHeight > height
            clip: true
            Layout.fillWidth: true
            Layout.fillHeight: true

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
                    Material.accent: root.invalid(SessionModel.NameInvalid) ? Material.Red : Material.Amber
                    EnterKey.type: Qt.EnterKeyNext
                    onAccepted: locationField.forceActiveFocus()
                }
                ErrorLabel {
                    shown: root.invalid(SessionModel.NameInvalid)
                    text: qsTr("Enter a name.")
                }

                // The date is chosen in the calendar that opens on a touch; the text cannot be typed
                TextField {
                    id: dateField

                    text: root.dateDisplay
                    placeholderText: qsTr("Date")
                    readOnly: true
                    activeFocusOnPress: false
                    Layout.fillWidth: true
                    Material.accent: root.invalid(SessionModel.DateInvalid) ? Material.Red : Material.Amber
                    Accessible.role: Accessible.Button
                    Accessible.name: qsTr("Date: %1").arg(dateField.text)
                    Accessible.onPressAction: datePicker.openAt(root.dateText)

                    TapHandler {
                        onTapped: datePicker.openAt(root.dateText)
                    }
                }
                ErrorLabel {
                    shown: root.invalid(SessionModel.DateInvalid)
                    text: qsTr("Choose a date.")
                }

                TextField {
                    id: locationField

                    placeholderText: qsTr("Location")
                    Layout.fillWidth: true
                    EnterKey.type: Qt.EnterKeyDone
                    onAccepted: root.save()
                }

                // The summary of the check, set apart from the fields above (it cannot be changed any more)
                Pane {
                    id: summary

                    padding: 12
                    Material.elevation: 2
                    Layout.fillWidth: true
                    Layout.topMargin: 24

                    contentItem: ColumnLayout {
                        spacing: 4

                        Repeater {
                            model: root.entries

                            delegate: RowLayout {
                                id: entryRow

                                required property string name
                                required property int category
                                required property var volumeMl
                                required property var alcohol
                                required property int count

                                spacing: 8
                                Layout.fillWidth: true

                                ItemSummary {
                                    category: entryRow.category
                                    name: entryRow.name
                                    volumeMl: entryRow.volumeMl
                                    alcohol: entryRow.alcohol
                                    Layout.fillWidth: true
                                }

                                Label {
                                    text: "× " + entryRow.count
                                    font.pixelSize: 20
                                    font.bold: true
                                }
                            }
                        }

                        Label {
                            visible: root.entries.length === 0
                            text: qsTr("The check is empty.")
                            opacity: 0.7
                            Layout.fillWidth: true
                        }

                        // The total of the check, when there is one
                        RowLayout {
                            visible: root.total > 0
                            spacing: 8
                            Layout.fillWidth: true
                            Layout.topMargin: 8
                            Accessible.role: Accessible.StaticText
                            Accessible.name: qsTr("Total: %1").arg(totalValue.text)

                            Label {
                                text: qsTr("Total")
                                font.pixelSize: 16
                                Layout.fillWidth: true
                                Accessible.ignored: true
                            }
                            Label {
                                id: totalValue

                                text: NumberFormat.revision >= 0 ? NumberFormat.number(root.total, 2) : ""
                                font.pixelSize: 20
                                font.bold: true
                                Accessible.ignored: true
                            }
                        }
                    }
                }
            }
        }

        RowLayout {
            spacing: 12
            Layout.fillWidth: true
            Layout.margins: 12

            Button {
                text: qsTr("Delete")
                implicitHeight: Style.touchTarget
                icon.source: Icons.remove
                flat: true
                Material.foreground: Style.error
                Layout.fillWidth: true
                Layout.preferredWidth: 1
                onClicked: deleteDialog.open()
            }
            Button {
                text: qsTr("Save")
                implicitHeight: Style.touchTarget
                Material.background: Material.Amber
                Material.foreground: Style.onAccent
                Layout.fillWidth: true
                Layout.preferredWidth: 1
                onClicked: root.save()
            }
        }
    }

    DatePickerDialog {
        id: datePicker

        onPicked: isoDate => root.dateText = isoDate
    }

    ConfirmDialog {
        id: deleteDialog

        title: qsTr("Delete session")
        message: qsTr("Delete \"%1\" with its check?").arg(root.savedName)
        onConfirmed: {
            if (root.sessionModel.removeSession(root.sessionId))
                root.finished()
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
