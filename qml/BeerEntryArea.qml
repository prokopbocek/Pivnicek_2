// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

// The entry area at the top of the beer check screen (SPEC.MD 3.14). Row 1 has the animated glass on the left, then the
// alcohol concentration and the sober time estimate (3.15, 3.17 point 6). Row 2, the last one, is the primary entry: it looks and
// measures like an entry row of EntryDisplay without the category icon: [-] name (volume, alcohol) counter [+]; the list
// of the standard entries unfolds right under it.
ColumnLayout {
    id: root

    required property SessionController sessionController
    // Whether the list of the standard entries under the primary entry is unfolded (owned by the check view, not stored)
    property bool entriesUnfolded: false

    // "+" was pressed (the beer is counted by the owner)
    signal incrementRequested()
    // "-" was pressed or the counter was pressed long (the owner asks for the confirmation and takes the last beer back)
    signal decrementRequested()
    // The glass was touched (the owner opens the check editing dialog, SPEC.MD 3.14)
    signal editRequested()
    // The primary entry was touched (the owner unfolds or folds the list of the standard entries, SPEC.MD 3.14)
    signal entriesToggleRequested()

    // Whether the point (in the coordinates of this item) is on one of the buttons; a touch there is never the counting
    // gesture (3.8 rule 4)
    function isOnButton(point: point): bool {
        return entry.contains(entry.mapFromItem(root, point))
            || soberTime.contains(soberTime.mapFromItem(root, point))
            || glass.contains(glass.mapFromItem(root, point))
    }

    // Whether the point (in the coordinates of this item) is on the row of the primary entry outside its buttons: a touch there
    // unfolds or folds the list of the standard entries
    function isOnEntryToggle(point: point): bool {
        const local = entry.mapFromItem(root, point)
        return entry.contains(local)
            && !minusButton.contains(minusButton.mapFromItem(root, point))
            && !plusButton.contains(plusButton.mapFromItem(root, point))
            && !counter.contains(counter.mapFromItem(root, point))
    }

    // The unfolded list is only worth showing when there is a standard entry
    readonly property bool hasStandardEntries: root.sessionController.standardEntries.count > 0

    spacing: 0

    RowLayout {
        spacing: 8
        Layout.fillWidth: true
        Layout.fillHeight: false
        Layout.alignment: Qt.AlignTop
        Layout.leftMargin: 8
        Layout.rightMargin: 8
        Layout.topMargin: 4
        Layout.bottomMargin: 4

        EntryGlass {
            id: glass

            lastBeerAt: root.sessionController.lastBeerAt
            averageMinutes: root.sessionController.averageBeerMinutes
            beerCount: root.sessionController.beerCount
            category: root.sessionController.beerCategory
            Layout.preferredHeight: 104
            Layout.preferredWidth: 104 * 96 / 80 // the proportions of the drawing (the mug and the sun)

            // A touch opens the check editing dialog; it never counts a beer (isOnButton)
            TapHandler {
                onTapped: root.editRequested()
            }
            Accessible.role: Accessible.Button
            Accessible.onPressAction: root.editRequested()
        }

        // The alcohol concentration (3.15)
        ColumnLayout {
            id: concentration

            spacing: 0
            Layout.fillWidth: true
            Layout.preferredWidth: 1 // the two parts share the rest of the row equally
            Layout.alignment: Qt.AlignVCenter
            Accessible.role: Accessible.StaticText
            Accessible.name: qsTr("Alcohol concentration: %1 per mille")
                .arg(NumberFormat.revision >= 0 ? NumberFormat.number(root.sessionController.alcoholPromile, 2) : "")

            Label {
                text: qsTr("Alcohol")
                font.pixelSize: 13
                opacity: 0.7
                horizontalAlignment: Text.AlignHCenter
                Layout.fillWidth: true
                Accessible.ignored: true
            }
            Label {
                // The revision makes it evaluated again when the language changes
                text: NumberFormat.revision >= 0 ? NumberFormat.promille(root.sessionController.alcoholPromile) : ""
                font.pixelSize: 24
                font.bold: true
                fontSizeMode: Text.HorizontalFit
                minimumPixelSize: 14
                horizontalAlignment: Text.AlignHCenter
                Layout.fillWidth: true
                Accessible.ignored: true
            }
        }

        // The sober time estimate (3.15): the date and time of getting sober ("Sober at"), a touch toggles the remaining time
        // in hours and minutes ("Sober in")
        Control {
            id: soberTime

            // True while the remaining time is shown (not stored)
            property bool showRemaining: false
            // The time of the display in milliseconds since the epoch
            property real now: Date.now()
            readonly property real soberAt: root.sessionController.soberAt
            // No estimate without beer records
            readonly property bool hasEstimate: soberTime.soberAt >= 0
            readonly property bool isSober: root.sessionController.alcoholPromile <= 0 || soberTime.soberAt <= soberTime.now
            // The label is not shown when sober
            readonly property bool showLabel: !soberTime.hasEstimate || !soberTime.isSober
            // The milliseconds to the next change of the shown value: the next minute of the clock, or in the remaining time
            // the next whole minute of it; never after the moment of getting sober (a few ms are added: timers can be early)
            readonly property int nextChange: {
                const remaining = soberTime.soberAt - soberTime.now
                const wait = soberTime.showRemaining ? (remaining % 60000 || 60000) : 60000 - soberTime.now % 60000
                return Math.max(50, Math.min(wait, remaining)) + 50
            }
            readonly property string valueText: {
                if (!soberTime.hasEstimate)
                    return "–" // not language dependent
                if (soberTime.isSober)
                    return qsTr("Sober")
                if (soberTime.showRemaining)
                    return NumberFormat.countdown(soberTime.soberAt - soberTime.now)
                const sober = new Date(soberTime.soberAt)
                // No date part when it is today, the word instead of the date when it is tomorrow
                const today = new Date(soberTime.now)
                if (sober.toDateString() === today.toDateString())
                    return Qt.formatTime(sober, "HH:mm")
                const tomorrow = new Date(today.getFullYear(), today.getMonth(), today.getDate() + 1)
                if (sober.toDateString() === tomorrow.toDateString())
                    return qsTr("Tomorrow") + " " + Qt.formatTime(sober, "HH:mm")
                return NumberFormat.dateTime(sober)
            }

            padding: 0
            Layout.fillWidth: true
            Layout.preferredWidth: 1
            Layout.alignment: Qt.AlignVCenter
            Layout.minimumHeight: Style.touchTarget

            Accessible.role: Accessible.Button
            Accessible.name: soberTime.showLabel
                ? qsTr("Sober time estimate, %1: %2").arg(soberTime.showRemaining ? qsTr("Sober in") : qsTr("Sober at")).arg(soberTime.valueText)
                : qsTr("Sober time estimate: %1").arg(soberTime.valueText)
            Accessible.onPressAction: soberTime.toggle()

            function toggle() {
                if (!soberTime.hasEstimate)
                    return
                soberTime.now = Date.now()
                soberTime.showRemaining = !soberTime.showRemaining
            }

            contentItem: ColumnLayout {
                spacing: 0

                Label {
                    visible: soberTime.showLabel
                    text: soberTime.showRemaining ? qsTr("Sober in") : qsTr("Sober at")
                    font.pixelSize: 13
                    opacity: 0.7
                    horizontalAlignment: Text.AlignHCenter
                    Layout.fillWidth: true
                    Accessible.ignored: true
                }
                Label {
                    // The date and the time are always two lines (the date is the wider one, so it decides the size of the font)
                    text: NumberFormat.revision >= 0 ? soberTime.valueText.replace(" ", "\n") : ""
                    font.pixelSize: 20
                    font.bold: true
                    fontSizeMode: Text.HorizontalFit // a narrow column (landscape) must not let the date run into the concentration
                    minimumPixelSize: 12
                    horizontalAlignment: Text.AlignHCenter
                    Layout.fillWidth: true
                    Accessible.ignored: true
                }
            }

            TapHandler {
                onTapped: soberTime.toggle()
            }

            // The value is refreshed once a minute (at the change of the minute), only while it is visible
            Timer {
                interval: soberTime.nextChange
                repeat: true
                running: soberTime.hasEstimate && !soberTime.isSober && root.visible
                onTriggered: {
                    soberTime.now = Date.now()
                    // The moment of getting sober came: the concentration is calculated again
                    if (soberTime.now >= soberTime.soberAt)
                        root.sessionController.refreshAlcohol()
                }
            }

            Connections {
                target: root.sessionController

                function onAlcoholChanged() {
                    soberTime.now = Date.now()
                }
            }
        }
    }

    // Same metrics as the entry row of EntryDisplay; a touch on the row (outside its buttons) unfolds the standard entries; the list folds again when
    // anything outside it is touched (the owner folds it, SPEC.MD 3.14)
    ItemDelegate {
        id: entry

        Accessible.name: root.hasStandardEntries
            ? (root.entriesUnfolded ? qsTr("Hide other entries") : qsTr("Show other entries")) : ""
        leftPadding: 8
        rightPadding: 8
        focusPolicy: Qt.NoFocus
        Layout.fillWidth: true
        Layout.fillHeight: false
        onClicked: {
            if (root.hasStandardEntries)
                root.entriesToggleRequested()
        }
        contentItem: RowLayout {
            spacing: 8

            RoundButton {
                id: minusButton

                display: AbstractButton.IconOnly
                enabled: root.sessionController.beerCount > 0
                Layout.preferredWidth: Style.touchTarget
                Layout.preferredHeight: Style.touchTarget
                icon.source: Icons.minus
                Accessible.name: qsTr("Remove last beer")
                onClicked: root.decrementRequested()
            }

            ItemSummary {
                showIcon: false
                category: ItemCategory.Beer
                name: root.sessionController.beerName
                volumeMl: root.sessionController.beerVolumeMl
                alcohol: root.sessionController.beerAlcohol
                Layout.fillWidth: true
            }

            Label {
                id: counter

                text: root.sessionController.beerCount
                font.pixelSize: 24
                font.bold: true
                horizontalAlignment: Text.AlignHCenter
                Layout.minimumWidth: 40
                Accessible.ignored: true // the tally sheet below says it (once)

                // Takes the last beer back (after a confirmation)
                TapHandler {
                    onLongPressed: {
                        if (root.sessionController.beerCount > 0) {
                            Haptics.longPress()
                            root.decrementRequested()
                        }
                    }
                }
            }

            RoundButton {
                id: plusButton

                display: AbstractButton.IconOnly
                Layout.preferredWidth: Style.touchTarget
                Layout.preferredHeight: Style.touchTarget
                icon.source: Icons.plus
                Accessible.name: qsTr("Add a beer")
                onClicked: {
                    Haptics.confirm()
                    root.incrementRequested()
                }
            }
        }

        // Separator
        Rectangle {
            anchors.bottom: parent.bottom
            width: parent.width
            height: 1
            color: Qt.alpha(entry.Material.foreground, 0.12)
        }
    }

    // The values are calculated again every time the screen appears and when the application returns to the front
    // (the timers sleep in the background)
    onVisibleChanged: {
        if (root.visible)
            root.sessionController.refreshAlcohol()
    }

    Connections {
        target: Application

        function onStateChanged() {
            if (Application.state === Qt.ApplicationActive)
                root.sessionController.refreshAlcohol()
        }
    }
}
