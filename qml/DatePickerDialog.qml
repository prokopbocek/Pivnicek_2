// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

// A calendar for choosing a date. Tapping a day picks it and closes the dialog.
Dialog {
    id: root

    Overlay.modal: Rectangle {
        color: Style.modalDim
    }

    // The month that is shown: the year and the month 0-11
    property int year: new Date().getFullYear()
    property int month: new Date().getMonth()
    // The chosen day (highlighted); 0 when there is none
    property int selectedYear: 0
    property int selectedMonth: 0
    property int selectedDay: 0

    // The chosen date as text in the form yyyy-mm-dd
    signal picked(string isoDate)

    // Opens the calendar at the month of the given date (text in the form yyyy-mm-dd; today when it is not valid)
    function openAt(isoDate: string) {
        const parts = isoDate.split("-")
        const date = new Date(parseInt(parts[0]), parseInt(parts[1]) - 1, parseInt(parts[2]))
        const valid = parts.length === 3 && !isNaN(date.getTime())
        const shown = valid ? date : new Date()
        year = shown.getFullYear()
        month = shown.getMonth()
        selectedYear = valid ? year : 0
        selectedMonth = valid ? month : 0
        selectedDay = valid ? date.getDate() : 0
        open()
    }

    function showMonth(offset: int) {
        const shown = new Date(year, month + offset, 1)
        year = shown.getFullYear()
        month = shown.getMonth()
    }

    function pad(value: int): string {
        return value < 10 ? "0" + value : String(value)
    }

    // In landscape there is no room for the title (the month is shown anyway)
    readonly property bool landscape: Overlay.overlay !== null && Overlay.overlay.width > Overlay.overlay.height

    title: root.landscape ? "" : qsTr("Choose date")
    modal: true
    anchors.centerIn: Overlay.overlay
    // Seven days of 48 dp (Style.touchTarget) when the screen is wide enough: the side padding is small
    width: Math.min(7 * Style.touchTarget + 8, Overlay.overlay ? Overlay.overlay.width - 16 : 344)
    leftPadding: 4
    rightPadding: 4
    // In landscape the calendar is higher than the screen: the dialog is as high as the screen and the content scrolls
    height: Math.min(implicitHeight, Overlay.overlay ? Overlay.overlay.height - 16 : implicitHeight)

    contentItem: Flickable {
        id: scroller

        implicitHeight: calendar.implicitHeight
        contentWidth: width
        contentHeight: calendar.implicitHeight
        boundsBehavior: Flickable.StopAtBounds
        interactive: contentHeight > height
        clip: true

        ScrollBar.vertical: ScrollBar {}

        ColumnLayout {
            id: calendar

            width: scroller.width
            spacing: 0

            RowLayout {
                Layout.fillWidth: true

                ToolButton {
                    text: "‹"
                    font.pixelSize: 28
                    focusPolicy: Qt.NoFocus
                    Layout.minimumWidth: Style.touchTarget
                    Layout.minimumHeight: Style.touchTarget
                    Accessible.name: qsTr("Previous month")
                    onClicked: root.showMonth(-1)
                }

                Label {
                    text: Qt.locale().standaloneMonthName(root.month) + " " + root.year
                    font.pixelSize: 16
                    font.weight: Font.Medium
                    horizontalAlignment: Text.AlignHCenter
                    elide: Text.ElideRight
                    Layout.fillWidth: true
                }

                ToolButton {
                    text: "›"
                    font.pixelSize: 28
                    focusPolicy: Qt.NoFocus
                    Layout.minimumWidth: Style.touchTarget
                    Layout.minimumHeight: Style.touchTarget
                    Accessible.name: qsTr("Next month")
                    onClicked: root.showMonth(1)
                }
            }

            DayOfWeekRow {
                locale: grid.locale
                Layout.fillWidth: true
            }

            MonthGrid {
                id: grid

                month: root.month
                year: root.year
                locale: Qt.locale()
                Layout.fillWidth: true
                Layout.preferredHeight: 6 * Style.touchTarget

                delegate: Item {
                    id: cell

                    required property int day
                    required property int month
                    required property int year
                    required property bool today

                    readonly property bool inMonth: month === grid.month
                    readonly property bool selected: inMonth && year === root.selectedYear
                                                     && month === root.selectedMonth && day === root.selectedDay

                    Rectangle {
                        anchors.centerIn: parent
                        width: Math.min(parent.width, parent.height) - 4
                        height: width
                        radius: width / 2
                        visible: cell.inMonth && (cell.selected || cell.today)
                        color: cell.selected ? Material.accent : "transparent"
                        border.width: cell.today && !cell.selected ? 1 : 0
                        border.color: Material.accent
                    }

                    Label {
                        anchors.centerIn: parent
                        visible: cell.inMonth
                        text: cell.day
                        color: cell.selected ? Style.onAccent : Material.foreground
                    }

                    // The days of the month are the buttons of a screen reader (the grid has no accessible children)
                    Accessible.ignored: !cell.inMonth
                    Accessible.role: Accessible.Button
                    Accessible.name: new Date(cell.year, cell.month, cell.day).toLocaleDateString(Qt.locale(), Locale.LongFormat)
                    Accessible.onPressAction: grid.clicked(new Date(cell.year, cell.month, cell.day))
                }

                onClicked: date => {
                    root.picked(date.getFullYear() + "-" + root.pad(date.getMonth() + 1) + "-" + root.pad(date.getDate()))
                    root.close()
                }
            }
        }
    }

    footer: DialogButtonBox {
        DialogButton {
            text: qsTr("Cancel")
            DialogButtonBox.buttonRole: DialogButtonBox.RejectRole
        }
    }
}
