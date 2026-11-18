// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

pragma ComponentBehavior: Bound

import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

// The About screen (SPEC.MD 3.6): the application, its freeware terms, the data note, "Built with Qt" with the
// addresses of Qt, and the full legal texts (in expandable sections, because they are very long).
Page {
    id: root

    title: qsTr("About")

    leftPadding: SafeArea.margins.left
    rightPadding: SafeArea.margins.right

    // The heading of a section
    component Heading: Label {
        font.pixelSize: 14
        font.weight: Font.Medium
        color: Style.textButton
        Layout.fillWidth: true
        Layout.leftMargin: 16
        Layout.rightMargin: 16
        Layout.topMargin: 20
        Layout.bottomMargin: 4
    }

    // A paragraph of a section
    component Body: Label {
        textFormat: Text.PlainText
        wrapMode: Text.Wrap
        Layout.fillWidth: true
        Layout.leftMargin: 16
        Layout.rightMargin: 16
        Layout.bottomMargin: 8
    }

    // An address that opens in the browser (it needs no permission)
    component Link: ItemDelegate {
        id: link

        required property string caption
        required property string address

        Layout.fillWidth: true
        Layout.minimumHeight: Style.touchTarget
        leftPadding: 16
        rightPadding: 16
        Accessible.name: caption + ". " + address
        onClicked: Qt.openUrlExternally(address)

        contentItem: ColumnLayout {
            spacing: 0

            Label {
                text: link.caption
                Layout.fillWidth: true
            }
            Label {
                text: link.address
                color: Style.textButton
                font.pixelSize: 13
                wrapMode: Text.WrapAnywhere
                Layout.fillWidth: true
            }
        }
    }

    // A long text that is shown when the heading is tapped; it is created only then
    component Expander: ColumnLayout {
        id: expander

        required property string title
        // An AboutInfo.Document
        required property int document
        property bool expanded: false

        spacing: 0
        Layout.fillWidth: true

        ItemDelegate {
            text: expander.title
            icon.source: expander.expanded ? Icons.collapse : Icons.expand
            font.weight: Font.Medium
            leftPadding: 16
            rightPadding: 16
            Layout.fillWidth: true
            Layout.minimumHeight: Style.touchTarget
            Accessible.expandable: true
            Accessible.expanded: expander.expanded
            onClicked: expander.expanded = !expander.expanded
        }

        Repeater {
            model: expander.expanded ? AboutInfo.documentBlocks(expander.document) : []

            delegate: Label {
                required property string modelData

                text: modelData
                textFormat: Text.PlainText
                wrapMode: Text.Wrap
                font.pixelSize: 13
                Layout.fillWidth: true
                Layout.leftMargin: 16
                Layout.rightMargin: 16
                Layout.bottomMargin: 8
            }
        }
    }

    Flickable {
        anchors.fill: parent
        clip: true
        contentHeight: column.implicitHeight
        bottomMargin: SafeArea.margins.bottom + 16
        boundsBehavior: Flickable.StopAtBounds
        interactive: contentHeight > height

        ColumnLayout {
            id: column

            width: parent.width
            spacing: 0

            // The application
            Image {
                source: Icons.beer
                sourceSize.width: 144
                sourceSize.height: 144
                Layout.preferredWidth: 72
                Layout.preferredHeight: 72
                Layout.alignment: Qt.AlignHCenter
                Layout.topMargin: 24
                Accessible.ignored: true
            }
            Label {
                text: qsTr("Pivníček 2.0")
                font.pixelSize: 24
                font.weight: Font.Medium
                Layout.alignment: Qt.AlignHCenter
                Layout.topMargin: 8
            }
            Label {
                text: qsTr("Version %1").arg(AboutInfo.appVersion)
                Layout.alignment: Qt.AlignHCenter
            }
            Label {
                text: qsTr("Copyright © 2026 Prokop Bocek")
                Layout.alignment: Qt.AlignHCenter
            }

            // The terms of use
            Heading {
                text: qsTr("Freeware terms")
            }
            Body {
                // The revision makes it evaluated again when the language changes
                text: NumberFormat.revision >= 0 ? AboutInfo.freewareTerms() : ""
            }

            Heading {
                text: qsTr("Your data")
            }
            Body {
                text: qsTr("Everything you enter is stored only on this phone. The application does not use the network and sends nothing anywhere.")
            }
            Body {
                text: qsTr("The only permission the application asks for is showing notifications. It is used only for the reminders of a missed beer in the beer check, which are shown only while the application is running and can be switched off in the settings.")
            }

            Heading {
                text: qsTr("Alcohol estimate")
            }
            Body {
                text: qsTr("The alcohol concentration and the sober time shown in the beer check are a rough calculation, not a measurement. They are not a statement that it is safe to drive.")
            }

            // Qt
            Heading {
                text: qsTr("Built with Qt")
            }
            Body {
                text: qsTr("This application is built with Qt %1. Qt is used under the GNU Lesser General Public License version 3 (LGPLv3), unmodified and linked dynamically, so you can replace the Qt libraries with another version of Qt. Qt is free software; its source code can be downloaded from the addresses below.").arg(AboutInfo.qtVersion)
            }
            Link {
                caption: qsTr("Source code of Qt %1 (complete archive)").arg(AboutInfo.qtVersion)
                address: AboutInfo.qtSourceUrl
            }
            Link {
                caption: qsTr("Source code of Qt %1 (individual modules)").arg(AboutInfo.qtVersion)
                address: AboutInfo.qtModulesUrl
            }
            Link {
                caption: qsTr("Qt download page")
                address: AboutInfo.qtDownloadUrl
            }

            // The legal texts
            Heading {
                text: qsTr("Licences")
            }
            Body {
                text: qsTr("The LGPL is an additional permission on top of the GPL, so the full texts of both are included. The legal texts are shown in their official English wording.")
            }
            Expander {
                title: qsTr("GNU LGPL version 3 – full text")
                document: AboutInfo.Lgpl
            }
            Expander {
                title: qsTr("GNU GPL version 3 – full text")
                document: AboutInfo.Gpl
            }
            Expander {
                title: qsTr("Third-party notices")
                document: AboutInfo.ThirdPartyNotices
            }
            Expander {
                title: qsTr("Handwriting font Patrick Hand – SIL Open Font License")
                document: AboutInfo.FontLicense
            }
        }
    }
}
