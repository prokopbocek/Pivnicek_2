// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material

// The list of the standard entries of a beer check that unfolds under the primary entry (SPEC.MD 3.14): the rows of the
// standard check with their "+" and "-" buttons. It counts the entries but never removes one ("-" stops at 0) and has no way
// to change the primary entry; that is done in the check editing dialog. It lies over the tally and scrolls when the rows do
// not fit in maximumHeight. The beer check keeps it out of the area of the counting gesture (3.8 rule 4).
Pane {
    id: root

    required property StandardEntryModel entries
    // Whether the list is unfolded
    property bool unfolded: false
    // The height of the unfolded list at most; a longer list scrolls
    property real maximumHeight: 300

    padding: 0
    height: root.unfolded ? Math.min(root.maximumHeight, entryDisplay.height) : 0
    // Invisible while folded; the list is laid out as soon as it unfolds, so its height is known at once
    visible: root.unfolded || root.height > 0
    Material.elevation: 4

    Behavior on height {
        NumberAnimation {
            duration: 150
            easing.type: Easing.OutCubic
        }
    }

    // The rows are measured in a view of the full height, so that the height of a short list is its content
    Item {
        anchors.fill: parent
        clip: true

        Flickable {
            id: flickable

            width: parent.width
            height: root.maximumHeight
            contentWidth: width
            contentHeight: entryDisplay.height
            // No bounce; the list moves only when the entries do not fit
            boundsBehavior: Flickable.StopAtBounds
            interactive: flickable.contentHeight > root.height

            ScrollBar.vertical: ScrollBar {
                policy: flickable.interactive ? ScrollBar.AlwaysOn : ScrollBar.AlwaysOff
            }

            EntryDisplay {
                id: entryDisplay

                width: flickable.contentWidth
                model: root.entries
                // The entries are counted but never removed here
                removable: false

                Accessible.name: qsTr("Other entries")

                onIncrementRequested: (entryId, row) => root.entries.increment(row)
                onDecrementRequested: (entryId, row) => root.entries.decrement(row)
            }
        }
    }
}
