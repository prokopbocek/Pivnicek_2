// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

pragma ComponentBehavior: Bound

import QtQuick

// The tally area of the beer check: a sheet of paper with one hand-drawn mark per counted unit of every entry (SPEC.MD
// 3.8): bars for beer, letters V for wine, little men for drinks. The marks are laid out in rows from the top left,
// entry after entry; when the sheet is full, all marks become smaller together (the whole sheet is rescaled), so that
// they never overlap. The owner may place an item (the total of the check, 3.17 point 9) at the bottom of the sheet and
// tell the sheet the height to keep free for it (`reservedBottom`): the marks are laid out above that strip.
Rectangle {
    id: root

    // The marks in the order they are drawn (BeerMarks.mark: the set and the shape of every one)
    required property list<int> marks
    readonly property int count: marks.length
    // The height of the strip at the bottom that the marks must not use; at most 40 % of the sheet
    property real reservedBottom: 0
    readonly property real markAreaHeight: height - Math.min(reservedBottom, height * 0.4)

    // A mark is about 2 cm long (the physical size of the screen); 2 cm at 160 dpi when the density is not known
    readonly property real fullMarkLength: {
        const length = BeerMarks.markLength(Screen.pixelDensity)
        return length > 0 ? length : 126
    }
    readonly property real margin: 12
    // The distance of two rows, as a multiple of the length of a mark
    readonly property real rowPitch: 1.15
    // 1 while the marks fit in their full size, less when the sheet is full
    readonly property real scale: fitScale(count, width, markAreaHeight)
    readonly property real markLength: fullMarkLength * scale
    // Every mark has a cell of the same width, 2/5 of its length (a bar is 1/5 wide, a V and a man 2/5, BeerMarks.aspect)
    readonly property real cellWidth: markLength * 0.4
    readonly property int marksPerRow: perRow(markLength, width)
    readonly property real rowHeight: markLength * rowPitch
    readonly property real leftOffset: (width - marksPerRow * cellWidth) / 2

    // How many marks of the given length fit in a row of the given width
    function perRow(length: real, sheetWidth: real): int {
        const cell = length * 0.4
        return Math.max(1, Math.floor((sheetWidth - 2 * margin - cell / 2) / cell))
    }

    // Whether all the marks fit on the sheet when a mark has the given length
    function fits(length: real, marks: int, sheetWidth: real, sheetHeight: real): bool {
        const rows = Math.ceil(marks / perRow(length, sheetWidth))
        return 2 * margin + length + (rows - 1) * length * rowPitch <= sheetHeight
    }

    // The largest scale (at most 1) at which all the marks fit: found by bisection, the number of marks that fit
    // grows as the marks get smaller
    function fitScale(marks: int, sheetWidth: real, sheetHeight: real): real {
        if (marks <= 0 || sheetWidth <= 0 || sheetHeight <= 0 || fits(fullMarkLength, marks, sheetWidth, sheetHeight))
            return 1
        let low = 0.02
        let high = 1
        for (let i = 0; i < 24; ++i) {
            const middle = (low + high) / 2
            if (fits(fullMarkLength * middle, marks, sheetWidth, sheetHeight))
                low = middle
            else
                high = middle
        }
        return low
    }

    // Paper and ink: the same in the light and in the dark theme, so that the marks are always readable
    color: "#FFF8E7"
    border.color: "#D9CFB8"
    radius: 8
    clip: true

    // The marks are pictures; the owner gives the sheet its accessible name ("12 beers")
    Accessible.role: Accessible.Graphic

    Repeater {
        model: root.marks

        delegate: Image {
            id: mark

            required property int index
            required property int modelData

            // Every other row is shifted by half a mark, so that closer rows do not run into one long line
            x: root.leftOffset + (index % root.marksPerRow) * root.cellWidth
               + (Math.floor(index / root.marksPerRow) % 2) * root.cellWidth / 2
            y: root.margin + Math.floor(index / root.marksPerRow) * root.rowHeight
            width: root.markLength * BeerMarks.aspect(mark.modelData)
            height: root.markLength
            // Rendered once at the full size and scaled, so that the sheet can shrink smoothly
            sourceSize: Qt.size(root.fullMarkLength * BeerMarks.aspect(mark.modelData), root.fullMarkLength)
            source: BeerMarks.source(mark.modelData)
        }
    }
}
