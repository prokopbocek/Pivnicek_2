// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

// The session dialog: edits the name, the date and the location of a closed session, deletes it, and shows what was on
// its check (read-only)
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
    // What was on the check: a beer check has the beer and the number of beers, a standard check has entries
    property bool beerCheck: false
    property int checkCount: 0
    property string beerName
    property int beerCategory: ItemCategory.Beer
    property var beerVolumeMl
    property var beerAlcohol
    property var entries: []
    // The errors are shown after the first attempt to save
    property bool showErrors: false
    // SessionModel.InvalidField flags of the values entered so far
    readonly property int errors: sessionModel.validate(nameField.text, dateText)
    readonly property string longDate: {
        const parts = dateText.split("-")
        const date = new Date(parseInt(parts[0]), parseInt(parts[1]) - 1, parseInt(parts[2]))
        return isNaN(date.getTime()) ? "" : date.toLocaleDateString(Qt.locale(), Locale.LongFormat)
    }

    title: qsTr("Session")

    leftPadding: SafeArea.margins.left
    rightPadding: SafeArea.margins.right
    bottomPadding: SafeArea.margins.bottom

    Component.onCompleted: {
        const session = sessionModel.get(sessionModel.indexOfId(sessionId))
        savedName = session.name
        beerCheck = session.beerCheck
        checkCount = session.count
        beerName = session.beerName
        beerCategory = session.beerCategory
        beerVolumeMl = session.beerVolumeMl
        beerAlcohol = session.beerAlcohol
        entries = sessionModel.entries(sessionId)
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
                Material.accent: root.invalid(SessionModel.NameInvalid) ? Material.Red : Material.Amber
                EnterKey.type: Qt.EnterKeyNext
                onAccepted: locationField.forceActiveFocus()
            }
            ErrorLabel {
                shown: root.invalid(SessionModel.NameInvalid)
                text: qsTr("Enter a name.")
            }

            Button {
                id: dateButton

                text: root.longDate !== "" ? root.longDate : qsTr("Choose date")
                icon.source: Icons.edit
                implicitHeight: Style.touchTarget
                Layout.fillWidth: true
                Accessible.name: qsTr("Date: %1").arg(text)
                onClicked: datePicker.openAt(root.dateText)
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

            Button {
                text: qsTr("Save")
                implicitHeight: Style.touchTarget
                Material.background: Material.Amber
                Material.foreground: Style.onAccent
                Layout.fillWidth: true
                Layout.topMargin: 16
                onClicked: root.save()
            }

            Button {
                text: qsTr("Delete")
                implicitHeight: Style.touchTarget
                icon.source: Icons.remove
                flat: true
                Material.foreground: Style.error
                Layout.fillWidth: true
                onClicked: deleteDialog.open()
            }

            // What was on the check (it cannot be changed any more)
            Label {
                text: qsTr("Check")
                font.pixelSize: 14
                font.weight: Font.Medium
                color: Style.textButton
                Layout.fillWidth: true
                Layout.topMargin: 16
            }

            ItemSummary {
                visible: root.beerCheck && root.beerName !== ""
                category: root.beerCategory
                name: root.beerName
                volumeMl: root.beerVolumeMl
                alcohol: root.beerAlcohol
                Layout.fillWidth: true
            }

            Label {
                visible: root.beerCheck
                text: qsTr("%n beer(s)", "", root.checkCount)
                font.pixelSize: 24
                font.bold: true
                Layout.fillWidth: true
            }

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
                visible: !root.beerCheck && root.entries.length === 0
                text: qsTr("The check is empty.")
                opacity: 0.7
                Layout.fillWidth: true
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
