// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material

// The beer history at the bottom of the beer check screen (SPEC.MD 3.14): the date and time of every beer, newest
// first. Folded it shows only the last record; a touch or a swipe up unfolds it up to maximumHeight, with a scroll bar
// when the records do not fit; a touch or a swipe down folds it. A swipe down inside the unfolded list scrolls it when it
// is not at its top and folds the section when it is (Q25). The beer check keeps this item out of the area of the
// counting gesture, so these swipes never count a beer.
Pane {
    id: root

    required property BeerHistoryModel history
    // The height of the unfolded section (the middle of the screen)
    property real maximumHeight: 300

    // Whether the section is unfolded (it is folded while there is nothing more to show than the last record)
    property bool unfolded: false
    // The height of a record and of the folded section
    readonly property real rowHeight: Style.touchTarget
    // The vertical distance (dp) a drag must cover to be a swipe
    readonly property real swipeDistance: 24
    // Whether the records do not fit in the unfolded section, so the list scrolls
    readonly property bool scrollable: root.unfolded && recordList.contentHeight > recordList.height + 1

    function unfold() {
        if (root.history.count > 1)
            root.unfolded = true
    }

    function fold() {
        root.unfolded = false
    }

    function toggle() {
        if (root.unfolded)
            root.fold()
        else
            root.unfold()
    }

    padding: 0
    height: root.unfolded
        ? Math.min(root.maximumHeight, Math.max(root.rowHeight, recordList.contentHeight))
        : root.rowHeight
    Material.elevation: 4

    Behavior on height {
        NumberAnimation {
            duration: 150
            easing.type: Easing.OutCubic
        }
    }

    // One element for a screen reader: the number of records and the last one
    Accessible.role: Accessible.Button
    Accessible.name: root.history.count === 0
        ? qsTr("Beer history, empty")
        : qsTr("Beer history, %n record(s), last: %1", "", root.history.count).arg(root.history.newestText)
    Accessible.onPressAction: root.toggle()

    Connections {
        target: root.history

        function onCountChanged() {
            if (root.history.count <= 1)
                root.fold()
        }
    }

    ListView {
        id: recordList

        anchors.fill: parent
        model: root.history
        clip: true
        interactive: root.scrollable
        boundsBehavior: Flickable.DragOverBounds

        ScrollBar.vertical: ScrollBar {
            policy: root.scrollable ? ScrollBar.AlwaysOn : ScrollBar.AlwaysOff
        }

        // A swipe down at the top of the list folds the section; anywhere else it scrolls
        onDragEnded: {
            if (root.scrollable && recordList.atYBeginning && recordList.verticalOvershoot < -root.swipeDistance)
                root.fold()
        }

        delegate: Item {
            id: record

            required property string dateText
            required property string timeText
            required property bool newDay

            width: ListView.view.width
            height: root.rowHeight

            // The date on the left (bold when it is the first record of its day), the time on the right
            Label {
                anchors.left: parent.left
                anchors.leftMargin: 16
                anchors.right: timeLabel.left
                anchors.rightMargin: 8
                anchors.verticalCenter: parent.verticalCenter
                text: record.dateText
                font.pixelSize: 16
                font.bold: record.newDay
                elide: Text.ElideRight
                Accessible.ignored: true // the section reads itself
            }
            Label {
                id: timeLabel

                anchors.right: parent.right
                anchors.rightMargin: 16 + Style.touchTarget // room for the chevron
                anchors.verticalCenter: parent.verticalCenter
                text: record.timeText
                font.pixelSize: 16
                font.bold: true
                Accessible.ignored: true
            }
        }
    }

    Label {
        anchors.left: parent.left
        anchors.leftMargin: 16
        anchors.verticalCenter: parent.top
        anchors.verticalCenterOffset: root.rowHeight / 2
        visible: root.history.count === 0
        text: qsTr("No beers recorded yet")
        font.pixelSize: 16
        opacity: 0.6
        Accessible.ignored: true
    }

    // The fold / unfold button; a touch on it is its own, the handler of the whole section below leaves it out
    ToolButton {
        id: chevron

        anchors.right: parent.right
        anchors.top: parent.top
        width: Style.touchTarget
        height: root.rowHeight
        visible: root.history.count > 1
        focusPolicy: Qt.NoFocus
        icon.source: root.unfolded ? Icons.expand : Icons.collapse
        Accessible.ignored: true
        onClicked: root.toggle()
    }

    // A touch folds or unfolds
    TapHandler {
        onTapped: eventPoint => {
            if (!chevron.visible || !chevron.contains(chevron.mapFromItem(root, eventPoint.position)))
                root.toggle()
        }
    }

    // A swipe up unfolds (a folded list does not scroll); once unfolded, a list that scrolls takes the swipes itself
    // (it folds the section at its top, see onDragEnded) and a list that fits is folded by a swipe down here
    DragHandler {
        id: swipe

        property real distance: 0

        enabled: !root.scrollable
        target: null
        xAxis.enabled: false
        onCentroidChanged: {
            if (active)
                swipe.distance = centroid.position.y - centroid.pressPosition.y
        }
        onActiveChanged: {
            if (active)
                swipe.distance = 0
            else if (!root.unfolded && swipe.distance < -root.swipeDistance)
                root.unfold()
            else if (root.unfolded && swipe.distance > root.swipeDistance)
                root.fold()
        }
    }
}
