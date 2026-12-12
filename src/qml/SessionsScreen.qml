// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

// The sessions screen: the closed sessions, newest first. Tapping a row opens the session dialog; a long press starts
// the selection mode (delete selected sessions), the button at the bottom deletes all of them.
SelectionPage {
    id: root

    required property SessionModel sessionModel

    // The row of the session with the given id was tapped
    signal sessionRequested(int sessionId)

    normalTitle: qsTr("Sessions")
    selectedCount: root.sessionModel ? root.sessionModel.selectedCount : 0
    allSelected: root.sessionModel ? root.sessionModel.allSelected : false

    leftPadding: SafeArea.margins.left
    rightPadding: SafeArea.margins.right

    onSelectAllRequested: root.sessionModel.selectAll()
    onDeleteRequested: {
        if (root.sessionModel.selectedCount > 0) {
            deleteSelectedDialog.count = root.sessionModel.selectedCount
            deleteSelectedDialog.open()
        }
    }
    // Leaving the mode (cancel, Back, after a deletion) leaves no selection behind; the model outlives the screen
    onSelectingChanged: {
        if (!root.selecting)
            root.sessionModel.clearSelection()
    }
    Component.onDestruction: {
        if (root.sessionModel)
            root.sessionModel.clearSelection()
    }

    ListView {
        id: list

        anchors.fill: parent
        clip: true
        model: root.sessionModel
        // The footer with the safe area is shown with the Clear all button
        bottomMargin: clearAllBar.visible ? 0 : SafeArea.margins.bottom

        ScrollBar.vertical: ScrollBar {}

        delegate: SelectableRow {
            id: row

            required property int index
            required property int sessionId
            required property string name
            required property date sessionDate
            required property string location
            required property bool beerCheck
            required property int count
            required property string beerName
            required property int moreEntries
            required property bool selected

            // "12 × Pilsner Urquell Velký" (+ " + 2 more" with standard entries besides the primary one); a beer check
            // without a beer and a standard check give just the number
            readonly property string summary: beerCheck
                ? (beerName !== "" ? count + " × " + beerName : qsTr("%n beer(s)", "", count))
                  + (moreEntries > 0 ? " " + qsTr("+ %n more", "", moreEntries) : "")
                : qsTr("%n entry(ies)", "", count)
            // "sobota 15. listopadu 2026 · U Fleků"
            readonly property string dateAndLocation: {
                const date = sessionDate.toLocaleDateString(Qt.locale(), Locale.LongFormat)
                return row.location !== "" ? date + " · " + row.location : date
            }

            width: ListView.view.width
            selecting: root.selecting
            checked: row.selected
            accessibleText: row.name + ", " + row.dateAndLocation + ", " + row.summary
            onActivated: root.sessionRequested(row.sessionId)
            onLongPressed: {
                root.selecting = true
                root.sessionModel.toggle(row.index)
            }
            onToggleRequested: root.sessionModel.toggle(row.index)

            contentItem: ColumnLayout {
                spacing: 0

                Label {
                    text: row.name
                    font.pixelSize: 18
                    elide: Text.ElideRight
                    Layout.fillWidth: true
                    Accessible.ignored: true
                }
                Label {
                    text: row.dateAndLocation
                    font.pixelSize: 13
                    opacity: 0.7
                    elide: Text.ElideRight
                    Layout.fillWidth: true
                    Accessible.ignored: true
                }
                Label {
                    text: row.summary
                    font.pixelSize: 14
                    elide: Text.ElideRight
                    Layout.fillWidth: true
                    Accessible.ignored: true
                }
            }

            Rectangle {
                anchors.bottom: parent.bottom
                width: parent.width
                height: 1
                color: Qt.alpha(row.Material.foreground, 0.12)
            }
        }
    }

    Label {
        anchors.centerIn: parent
        width: parent.width - 48
        visible: root.sessionModel.count === 0
        text: qsTr("No closed sessions yet. A session is closed with the New session button on the check screen.")
        wrapMode: Text.Wrap
        horizontalAlignment: Text.AlignHCenter
        opacity: 0.7
    }

    // Hidden while the list is empty and while the selection mode is on
    footer: Pane {
        id: clearAllBar

        visible: root.sessionModel.count > 0 && !root.selecting
        leftPadding: 12 + SafeArea.margins.left
        rightPadding: 12 + SafeArea.margins.right
        bottomPadding: 12 + SafeArea.margins.bottom

        Button {
            width: parent.width
            text: qsTr("Clear all")
            implicitHeight: Style.touchTarget
            onClicked: {
                clearAllDialog.count = root.sessionModel.count
                clearAllDialog.open()
            }
        }
    }

    // The number is kept while the dialog is open (the deletion changes the model before the dialog has closed)
    ConfirmDialog {
        id: deleteSelectedDialog

        property int count: 0

        title: qsTr("Delete sessions")
        message: qsTr("Delete %n session(s) with their checks?", "", count)
        onConfirmed: {
            if (root.sessionModel.removeSelected())
                root.cancelSelection()
        }
    }

    ConfirmDialog {
        id: clearAllDialog

        property int count: 0

        title: qsTr("Delete all sessions")
        message: qsTr("Delete all %n closed session(s) with their checks?", "", count)
        onConfirmed: root.sessionModel.removeAll()
    }
}
