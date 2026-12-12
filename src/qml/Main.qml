// Copyright (c) 2026 Prokop Bocek. All rights reserved.
// This file was created by Prokop Bocek.

import QtQuick
import QtQuick.Controls
import QtQuick.Controls.Material
import QtQuick.Layouts

ApplicationWindow {
    id: root

    width: 360
    height: 640
    visible: true
    title: appName

    // The name is the same in Czech and English, but it is a translated text like all the others
    readonly property string appName: qsTr("Pivníček 2.0")
    // The title of the check screen: the name of the session once it is started
    readonly property string checkTitle: sessionController.started ? sessionController.name : qsTr("New session")

    // Created in C++ (main.cpp)
    required property AppSettings appSettings
    required property MenuItemModel menuItemModel
    required property PrimaryItemModel primaryItemModel
    required property CheckModel checkModel
    required property SessionController sessionController
    required property CheckEditor checkEditor
    required property GuestEditor guestEditor
    required property SessionModel sessionModel
    required property LocationModel locationModel

    // Whether the focus is in a popup (a dialog, the main menu): then Back belongs to the popup, which closes itself
    readonly property bool popupFocused: {
        let item = root.activeFocusItem
        while (item) {
            if (item === root.overlay)
                return true
            item = item.parent
        }
        return false
    }

    // The Android back button and gesture: a window-level shortcut works whichever item has the focus (the key events
    // of a focused item would not arrive when no item has the focus). It is off while a popup has the focus, so that the
    // popup gets the key and closes. The "Back" sequence, not StandardKey.Back (that one also binds Backspace and Alt+Left).
    // On the check (the bottom of the stack) goBack() does nothing, so the application is not folded (SPEC.MD 3.17).
    Shortcut {
        sequences: ["Back"]
        enabled: Qt.platform.os === "android" && !root.popupFocused
        onActivated: root.goBack()
    }

    // The current screen when it has a selection mode (Sessions, Locations), otherwise null
    readonly property SelectionPage selectionPage: stack.currentItem as SelectionPage

    // Opens the menu configuration screen (if it is not open yet)
    function openMenuConfiguration() {
        if (stack.depth === 1)
            stack.push(menuConfigurationScreen)
    }

    // Opens the settings screen (from the check screen)
    function openSettings() {
        if (stack.depth === 1)
            stack.push(settingsScreen)
    }

    // Opens the guest dialog (from the check screen)
    function openGuest() {
        if (stack.depth === 1)
            stack.push(guestDialog)
    }

    // Opens the sessions screen (from the check screen)
    function openSessions() {
        if (stack.depth === 1)
            stack.push(sessionsScreen)
    }

    // Opens the locations screen (from the check screen)
    function openLocations() {
        if (stack.depth === 1)
            stack.push(locationsScreen)
    }

    // Opens the session dialog of the closed session with the given id (from the sessions screen)
    function openSession(sessionId) {
        stack.push(sessionDialog, {sessionId: sessionId})
    }

    // Opens the check editing dialog (from the beer check screen)
    function openCheckEditing() {
        if (stack.depth === 1)
            stack.push(checkEditDialog)
    }

    // Opens the About screen (from the check screen)
    function openAbout() {
        if (stack.depth === 1)
            stack.push(aboutScreen)
    }

    // The location chosen for the check that is being started (-1 = none); kept while the beer is being chosen
    property int pendingLocationId: -1

    // Starts a check of the chosen type: first the location (when there is one to choose), then for a beer check the beer
    function startCheck(beerCheck) {
        // With no beer in the menu the first one has to be configured; the check is started afterwards
        if (beerCheck && root.primaryItemModel.offeredCount === 0) {
            root.chooseBeer()
        } else if (root.locationModel.count > 0) {
            locationChoice.beerCheck = beerCheck
            locationChoice.show()
        } else {
            root.locationDecided(beerCheck, -1)
        }
    }

    // The location is decided (-1 = none): starts a standard check, or goes on to the choice of the beer
    function locationDecided(beerCheck, locationId) {
        root.pendingLocationId = locationId
        if (beerCheck)
            root.chooseBeer()
        else
            root.sessionController.startStandardCheck(locationId)
    }

    // Starts the choice of the beer of a beer check; with no beer in the menu the first one has to be configured
    function chooseBeer() {
        if (root.primaryItemModel.offeredCount > 0) {
            beerSelection.show()
        } else {
            root.openMenuConfiguration()
            root.openItemConfiguration(-1)
        }
    }

    // Opens the item configuration dialog of the item with the given id, or of a new item for -1 (pre-selecting the
    // given category, SPEC.MD 3.19)
    function openItemConfiguration(itemId, category = ItemCategory.Beer) {
        stack.push(itemConfigurationDialog, {itemId: itemId, category: category})
    }

    // Back from a screen (the arrow, the Android button): one level up, to the screen it was opened from. On the check
    // (the bottom of the stack) it does nothing.
    function goBack() {
        // The selection mode is left first (SPEC.MD 3.11.3)
        if (root.selectionPage && root.selectionPage.selecting)
            root.selectionPage.cancelSelection()
        // A page that asks first (the check editing dialog with unsaved changes) handles the back itself
        else if (stack.depth > 1 && stack.currentItem && stack.currentItem.handleBack && stack.currentItem.handleBack())
            return
        else if (stack.depth > 1)
            stack.pop()
    }

    // Light / dark: the choice of the settings screen, otherwise the system (Style.dark follows both)
    Material.theme: Style.dark ? Material.Dark : Material.Light
    Material.primary: Material.Amber
    Material.accent: Material.Amber

    // Shows the title of the session on the check screen (while the session is new it is "New session") and the title
    // of the page on the other screens
    header: ToolBar {
        // Dark amber in dark mode, so it matches the light system status bar icons
        Material.primary: Style.dark ? Style.darkToolBar : Material.Amber

        RowLayout {
            anchors.fill: parent

            ToolButton {
                visible: stack.depth > 1
                focusPolicy: Qt.NoFocus // the key events (Back) must stay in the StackView
                display: AbstractButton.IconOnly
                Layout.minimumWidth: Style.touchTarget
                Layout.minimumHeight: Style.touchTarget
                icon.source: Icons.back
                Accessible.name: qsTr("Back")
                onClicked: root.goBack()
            }

            Label {
                id: titleLabel

                // The title of an active session opens the dialog of its name (the new session is not editable)
                readonly property bool editable: stack.depth === 1 && root.sessionController.started

                // While a page is being pushed the current item can still be the check (it has no title)
                text: stack.depth > 1 && stack.currentItem && stack.currentItem.title !== undefined
                      ? stack.currentItem.title : root.checkTitle
                font.pixelSize: 20
                font.weight: Font.Medium
                elide: Text.ElideRight
                verticalAlignment: Text.AlignVCenter
                leftPadding: stack.depth > 1 ? 0 : 16
                Layout.fillWidth: true
                Layout.fillHeight: true

                Accessible.role: titleLabel.editable ? Accessible.Button : Accessible.StaticText
                Accessible.name: titleLabel.editable ? qsTr("Session name: %1. Edit").arg(titleLabel.text) : titleLabel.text
                Accessible.onPressAction: {
                    if (titleLabel.editable)
                        sessionNameDialog.openEdit()
                }

                TapHandler {
                    enabled: titleLabel.editable
                    onTapped: sessionNameDialog.openEdit()
                }
            }

            SelectionBar {
                visible: root.selectionPage !== null && root.selectionPage.selecting
                allSelected: root.selectionPage !== null && root.selectionPage.allSelected
                deleteEnabled: root.selectionPage !== null && root.selectionPage.selectedCount > 0
                onCancelRequested: root.selectionPage.cancelSelection()
                onSelectAllRequested: root.selectionPage.selectAllRequested()
                onDeleteRequested: root.selectionPage.deleteRequested()
            }

            ToolButton {
                id: menuButton

                visible: stack.depth === 1
                focusPolicy: Qt.NoFocus
                display: AbstractButton.IconOnly
                Layout.minimumWidth: Style.touchTarget
                Layout.minimumHeight: Style.touchTarget
                icon.source: Icons.menu
                Accessible.name: qsTr("Main menu")
                onClicked: mainMenu.open()

                Menu {
                    id: mainMenu

                    x: menuButton.width - width
                    y: menuButton.height
                    width: Math.max(implicitWidth, 280)

                    MenuItem {
                        text: qsTr("Menu")
                        icon.source: Icons.edit
                        onTriggered: root.openMenuConfiguration()
                    }
                    MenuItem {
                        text: qsTr("Guest")
                        icon.source: Icons.guest
                        onTriggered: root.openGuest()
                    }
                    MenuItem {
                        text: qsTr("Sessions")
                        icon.source: Icons.receipt
                        onTriggered: root.openSessions()
                    }
                    MenuItem {
                        text: qsTr("Locations")
                        icon.source: Icons.pin
                        onTriggered: root.openLocations()
                    }
                    MenuItem {
                        text: qsTr("Settings")
                        icon.source: Icons.settings
                        onTriggered: root.openSettings()
                    }
                    MenuItem {
                        text: qsTr("About")
                        icon.source: Icons.info
                        onTriggered: root.openAbout()
                    }
                }
            }
        }
    }

    StackView {
        id: stack

        anchors.fill: parent

        initialItem: Item {
            // The check of an active session, or the choice of the check type while the session is new
            CheckScreen {
                anchors.fill: parent
                visible: root.sessionController.started && !root.sessionController.beerCheck
                checkModel: root.checkModel
                onAddRequested: {
                    if (root.menuItemModel.count > 0) {
                        itemPicker.open()
                    } else {
                        // Nothing to choose from yet: configure the first item
                        root.openMenuConfiguration()
                        root.openItemConfiguration(-1)
                    }
                }
                onRemoveRequested: (row, name) => {
                    removeDialog.row = row
                    removeDialog.itemName = name
                    removeDialog.open()
                }
            }

            BeerCheckView {
                anchors.fill: parent
                visible: root.sessionController.started && root.sessionController.beerCheck
                sessionController: root.sessionController
                onEditRequested: root.openCheckEditing()
            }

            NewSessionView {
                anchors.fill: parent
                visible: !root.sessionController.started
                onBeerCheckChosen: root.startCheck(true)
                onStandardCheckChosen: root.startCheck(false)
            }
        }
    }

    Component {
        id: menuConfigurationScreen

        MenuConfigurationScreen {
            menuItemModel: root.menuItemModel
            onAddRequested: category => root.openItemConfiguration(-1, category)
            onEditRequested: itemId => root.openItemConfiguration(itemId)
            onGoToCheckRequested: stack.pop(null)
        }
    }

    Component {
        id: settingsScreen

        SettingsScreen {
            appSettings: root.appSettings
        }
    }

    // Save returns to the check screen
    Component {
        id: guestDialog

        GuestDialog {
            guestEditor: root.guestEditor
            onFinished: stack.pop()
        }
    }

    Component {
        id: sessionsScreen

        SessionsScreen {
            sessionModel: root.sessionModel
            onSessionRequested: sessionId => root.openSession(sessionId)
        }
    }

    Component {
        id: locationsScreen

        LocationsScreen {
            locationModel: root.locationModel
        }
    }

    // Save and Delete return to the sessions screen
    Component {
        id: sessionDialog

        SessionDialog {
            sessionModel: root.sessionModel
            onFinished: stack.pop()
        }
    }

    // OK (it applies the draft at once) and Cancel (after a confirmation when the draft has changes) return to the check screen
    Component {
        id: checkEditDialog

        CheckEditDialog {
            checkEditor: root.checkEditor
            menuItemModel: root.menuItemModel
            onFinished: stack.pop()
        }
    }

    Component {
        id: aboutScreen

        AboutScreen {}
    }

    Component {
        id: itemConfigurationDialog

        // Save and Delete return to the menu configuration screen
        ItemConfigurationDialog {
            menuItemModel: root.menuItemModel
            onFinished: stack.pop()
        }
    }

    // The "New session" button belongs to the check of an active session only
    footer: Pane {
        visible: stack.depth === 1 && root.sessionController.started
        leftPadding: 12 + SafeArea.margins.left
        rightPadding: 12 + SafeArea.margins.right
        bottomPadding: 12 + SafeArea.margins.bottom

        Button {
            width: parent.width
            text: qsTr("New session")
            implicitHeight: Style.touchTarget
            onClicked: newSessionDialog.open()
        }
    }

    ItemPickerDialog {
        id: itemPicker

        menuItemModel: root.menuItemModel
        onPicked: itemId => root.checkModel.addMenuItem(itemId)
    }

    BeerSelectionDialog {
        id: beerSelection

        primaryItemModel: root.primaryItemModel
        onBeerChosen: itemId => root.sessionController.startBeerCheck(itemId, root.pendingLocationId)
    }

    // Cancelling it (Back, a tap outside) leaves the check screen in the new session state
    LocationChoiceDialog {
        id: locationChoice

        // The type of the check that is being started
        property bool beerCheck: false

        locationModel: root.locationModel
        onLocationChosen: locationId => root.locationDecided(locationChoice.beerCheck, locationId)
        onSkipped: root.locationDecided(locationChoice.beerCheck, -1)
    }

    // The name of the active session, opened by a touch on the title of the check screen
    SessionNameDialog {
        id: sessionNameDialog

        sessionController: root.sessionController
    }

    // Asked after a long press on a row of the check
    ConfirmDialog {
        id: removeDialog

        // The row of the check that is asked about
        property int row: -1
        property string itemName

        title: qsTr("Remove item")
        message: qsTr("Do you want to remove \"%1\" from the check?").arg(itemName)
        onConfirmed: root.checkModel.remove(row)
    }

    // Nothing is deleted: the closed session is kept, but it cannot be re-opened
    ConfirmDialog {
        id: newSessionDialog

        title: qsTr("Close session")
        message: qsTr("Close the current session and start a new one? A closed session cannot be re-opened.")
        onConfirmed: root.sessionController.newSession()
    }

    // The loading animation over everything (the window, the app bar and the dialogs), only when the application starts
    LoadingScreen {
        parent: Overlay.overlay
        anchors.fill: parent
        z: 100
        title: root.appName
    }
}
