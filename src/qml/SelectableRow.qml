// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material

// A row of a list with a selection mode (SPEC.MD 3.11.3). The screen gives it the contentItem and binds `checked` to
// the selection of its model. A long press starts the mode (longPressed), a tap opens the row (activated); in the mode
// both toggle the row (toggleRequested) and a checkbox is shown on the right.
ItemDelegate {
    id: root

    // True while the selection mode is on
    property bool selecting: false
    // The text a screen reader reads for the row (the state "selected / not selected" is added in the mode)
    property string accessibleText

    // A tap while the mode is off
    signal activated()
    // A long press while the mode is off: the screen starts the mode and selects this row
    signal longPressed()
    // A tap on the row or on its checkbox, or a long press, while the mode is on
    signal toggleRequested()

    focusPolicy: Qt.NoFocus // the key events (Back) must stay in the StackView
    leftPadding: 16
    // Room for the checkbox
    rightPadding: root.selecting ? 16 + selectionBox.width : 16
    highlighted: root.selecting && root.checked

    // One element for a screen reader: the lines and the state (the labels are not read separately)
    Accessible.role: root.selecting ? Accessible.CheckBox : Accessible.Button
    Accessible.name: root.selecting
        ? root.accessibleText + ", " + (root.checked ? qsTr("selected") : qsTr("not selected"))
        : root.accessibleText
    Accessible.checkable: root.selecting
    Accessible.checked: root.checked
    Accessible.onPressAction: root.clicked()
    // The long press for a screen reader: the toggle action starts the selection mode
    Accessible.onToggleAction: root.selecting ? root.toggleRequested() : root.longPressed()

    onClicked: {
        if (root.selecting)
            root.toggleRequested()
        else
            root.activated()
    }
    onPressAndHold: {
        Haptics.longPress()
        if (root.selecting)
            root.toggleRequested()
        else
            root.longPressed()
    }

    CheckBox {
        id: selectionBox

        anchors.right: parent.right
        anchors.rightMargin: 4
        anchors.verticalCenter: parent.verticalCenter
        visible: root.selecting
        focusPolicy: Qt.NoFocus
        checked: root.checked
        Accessible.ignored: true
        onToggled: root.toggleRequested()
    }
}
