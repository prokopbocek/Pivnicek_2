// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

// The settings screen: the theme, the language, the alcohol metering and the notifications. A choice is applied and remembered at once.
Page {
    id: root

    required property AppSettings appSettings

    title: qsTr("Settings")

    leftPadding: SafeArea.margins.left
    rightPadding: SafeArea.margins.right

    // A radio button of a list of choices
    component Choice: RadioDelegate {
        // The value that the choice stands for, and the value that is set now
        required property string value
        property string current

        signal chosen(string value)

        Layout.fillWidth: true
        Layout.minimumHeight: Style.touchTarget
        leftPadding: 16
        rightPadding: 16
        checked: current === value
        onClicked: chosen(value)
    }

    // The heading of a list of choices
    component Heading: Label {
        font.pixelSize: 14
        font.weight: Font.Medium
        color: Style.textButton
        Layout.fillWidth: true
        Layout.leftMargin: 16
        Layout.rightMargin: 16
        Layout.topMargin: 16
        Layout.bottomMargin: 4
    }

    Flickable {
        anchors.fill: parent
        clip: true
        contentHeight: column.implicitHeight
        bottomMargin: SafeArea.margins.bottom
        boundsBehavior: Flickable.StopAtBounds
        interactive: contentHeight > height

        ColumnLayout {
            id: column

            width: parent.width
            spacing: 0

            Heading {
                text: qsTr("Theme")
            }
            // Every list has its own parent: radio buttons with the same parent exclude each other
            ColumnLayout {
                spacing: 0
                Layout.fillWidth: true

                Choice {
                    text: qsTr("System default")
                    value: "system"
                    current: root.appSettings.theme
                    onChosen: value => root.appSettings.theme = value
                }
                Choice {
                    text: qsTr("Light")
                    value: "light"
                    current: root.appSettings.theme
                    onChosen: value => root.appSettings.theme = value
                }
                Choice {
                    text: qsTr("Dark")
                    value: "dark"
                    current: root.appSettings.theme
                    onChosen: value => root.appSettings.theme = value
                }
            }

            Heading {
                text: qsTr("Language")
            }
            ColumnLayout {
                spacing: 0
                Layout.fillWidth: true

                Choice {
                    text: qsTr("System default")
                    value: "system"
                    current: root.appSettings.language
                    onChosen: value => root.appSettings.language = value
                }
                // The names of the languages are written in the language itself
                Choice {
                    text: qsTr("Čeština")
                    value: "cs"
                    current: root.appSettings.language
                    onChosen: value => root.appSettings.language = value
                }
                Choice {
                    text: qsTr("English")
                    value: "en"
                    current: root.appSettings.language
                    onChosen: value => root.appSettings.language = value
                }
            }

            Heading {
                text: qsTr("Alcohol metering")
            }
            ColumnLayout {
                spacing: 0
                Layout.fillWidth: true

                Choice {
                    text: qsTr("Continuous")
                    value: "continuous"
                    current: root.appSettings.alcoholMetering
                    onChosen: value => root.appSettings.alcoholMetering = value
                }
                Choice {
                    text: qsTr("Immediate")
                    value: "immediate"
                    current: root.appSettings.alcoholMetering
                    onChosen: value => root.appSettings.alcoholMetering = value
                }
            }

            SwitchDelegate {
                text: qsTr("Notifications")
                checked: root.appSettings.notifications
                onToggled: root.appSettings.notifications = checked
                Accessible.role: Accessible.CheckBox
                Layout.fillWidth: true
                Layout.minimumHeight: Style.touchTarget
                Layout.topMargin: 16
                leftPadding: 16
                rightPadding: 16
            }
        }
    }
}
