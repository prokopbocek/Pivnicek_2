// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

// The sessions screen: the closed sessions, newest first. Tapping a row opens the session dialog.
Page {
    id: root

    required property SessionModel sessionModel

    // The row of the session with the given id was tapped
    signal sessionRequested(int sessionId)

    title: qsTr("Sessions")

    leftPadding: SafeArea.margins.left
    rightPadding: SafeArea.margins.right

    ListView {
        id: list

        anchors.fill: parent
        clip: true
        model: root.sessionModel
        bottomMargin: SafeArea.margins.bottom

        ScrollBar.vertical: ScrollBar {}

        delegate: ItemDelegate {
            id: row

            required property int sessionId
            required property string name
            required property date sessionDate
            required property string address
            required property bool beerCheck
            required property int count
            required property string beerName

            // "12 × Pilsner Urquell Velký"; a beer check without a beer and a standard check give just the number
            readonly property string summary: beerCheck
                ? (beerName !== "" ? count + " × " + beerName : qsTr("%n beer(s)", "", count))
                : qsTr("%n entry(ies)", "", count)
            // "sobota 15. listopadu 2026 · U Fleků"
            readonly property string dateAndAddress: {
                const date = sessionDate.toLocaleDateString(Qt.locale(), Locale.LongFormat)
                return address !== "" ? date + " · " + address : date
            }

            width: ListView.view.width
            leftPadding: 16
            rightPadding: 16
            // One element for a screen reader: the three lines and the tap (the labels are not read separately)
            Accessible.role: Accessible.Button
            Accessible.name: row.name + ", " + row.dateAndAddress + ", " + row.summary
            Accessible.onPressAction: row.clicked()
            onClicked: root.sessionRequested(sessionId)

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
                    text: row.dateAndAddress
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
}
