// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

pragma ComponentBehavior: Bound

import QtQuick

// The tally area of the beer check: a sheet of paper with one hand-drawn mark per counted beer (SPEC.MD 3.8). The
// marks are laid out in rows from the top left; when the sheet is full the rows get closer to each other.
Rectangle {
    id: root

    // The number of marks, and the check they belong to (it chooses the shapes)
    required property int count
    required property real checkId

    // A mark is about 2 cm long (the physical size of the screen); 2 cm at 160 dpi when the density is not known
    readonly property real markLength: {
        const length = BeerMarks.markLength(Screen.pixelDensity)
        return length > 0 ? length : 126
    }
    // The marks are drawn on a 1:5 sheet (resources/marks/mark<n>.svg)
    readonly property real markWidth: markLength / 5
    readonly property real cellWidth: markWidth * 2
    readonly property real margin: 12
    readonly property int marksPerRow: Math.max(1, Math.floor((width - 2 * margin - cellWidth / 2) / cellWidth))
    readonly property int rowCount: Math.ceil(count / marksPerRow)
    // The distance of two rows: roomy while there is space, tighter (down to a fraction of the mark) when the sheet
    // is full
    readonly property real rowHeight: {
        const roomy = markLength * 1.15
        if (rowCount <= 1)
            return roomy
        const available = (height - 2 * margin - markLength) / (rowCount - 1)
        return Math.max(markLength * 0.12, Math.min(roomy, available))
    }
    readonly property real leftOffset: (width - marksPerRow * cellWidth - cellWidth / 2 + (cellWidth - markWidth)) / 2

    // Paper and ink: the same in the light and in the dark theme, so that the marks are always readable
    color: "#FFF8E7"
    border.color: "#D9CFB8"
    radius: 8
    clip: true

    Repeater {
        model: root.count

        delegate: Image {
            id: mark

            required property int index

            // Every other row is shifted by half a mark, so that closer rows do not run into one long line
            x: root.leftOffset + (index % root.marksPerRow) * root.cellWidth
               + (Math.floor(index / root.marksPerRow) % 2) * root.cellWidth / 2
            y: root.margin + Math.floor(index / root.marksPerRow) * root.rowHeight
            width: root.markWidth
            height: root.markLength
            sourceSize: Qt.size(width, height)
            source: "qrc:/qt/qml/Pivnicek/marks/mark" + (BeerMarks.shape(root.checkId, index) + 1) + ".svg"
        }
    }
}
