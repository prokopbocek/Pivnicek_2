# Copyright (c) 2026 Prokop Bocek. All rights reserved.
# This file was created by Prokop Bocek.

cmake_minimum_required(VERSION 3.21)

project(Pivnicek VERSION 2.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# The version shown in the About screen (src/aboutinfo.cpp) is the project version; the unit tests get it as well
add_compile_definitions(PIVNICEK_VERSION="${PROJECT_VERSION}")

find_package(Qt6 6.9 REQUIRED COMPONENTS Quick QuickControls2 Sql LinguistTools)

# Source strings (qsTr / tr) are English; Czech and English translation files are kept in translations/.
qt_standard_project_setup(
    REQUIRES 6.9
    I18N_SOURCE_LANGUAGE en
    I18N_TRANSLATED_LANGUAGES cs en
)

# Data layer (database and models). These files are compiled into the application and into the unit tests.
set(PIVNICEK_CORE_SOURCES
    src/item.h
    src/item.cpp
    src/database.h
    src/database.cpp
    src/menuitemmodel.h
    src/menuitemmodel.cpp
    src/menucategorymodel.h
    src/menucategorymodel.cpp
    src/checkmodel.h
    src/checkmodel.cpp
    src/standardentrymodel.h
    src/standardentrymodel.cpp
    src/checkeditor.h
    src/checkeditor.cpp
    src/guest.h
    src/guest.cpp
    src/guesteditor.h
    src/guesteditor.cpp
    src/guestcheck.h
    src/guestcheck.cpp
    src/session.h
    src/session.cpp
    src/sessioncontroller.h
    src/sessioncontroller.cpp
    src/sessionmodel.h
    src/selectablelistmodel.h
    src/selectablelistmodel.cpp
    src/sessionmodel.cpp
    src/locationmodel.h
    src/locationmodel.cpp
    src/location.h
    src/menuseeder.h
    src/menuseeder.cpp
    src/appsettings.h
    src/appsettings.cpp
    src/numberformat.h
    src/numberformat.cpp
    src/haptics.h
    src/haptics.cpp
    src/aboutinfo.h
    src/aboutinfo.cpp
    src/primaryitemmodel.h
    src/primaryitemmodel.cpp
    src/beermarks.h
    src/beermarks.cpp
    src/beerrecord.h
    src/beerrecord.cpp
    src/beerhistorymodel.h
    src/beerhistorymodel.cpp
    src/beerfill.h
    src/beerfill.cpp
    src/alcoholcalculator.h
    src/alcoholcalculator.cpp
    src/reminderschedule.h
    src/reminderschedule.cpp
    src/notifier.h
    src/notifier.cpp
    src/swiperecogniser.h
    src/swiperecogniser.cpp
)
list(TRANSFORM PIVNICEK_CORE_SOURCES PREPEND "${CMAKE_CURRENT_SOURCE_DIR}/")

qt_add_executable(pivnicek
    src/main.cpp
    src/localization.cpp
    src/localization.h
)

# Icons are available as qrc:/qt/qml/Pivnicek/icons/<name>.svg (see qml/Icons.qml)
set(PIVNICEK_ICONS beer drink wine food menu edit plus minus back delete settings info expand collapse receipt guest cancel selectall pin)
set(PIVNICEK_ICON_FILES "")
foreach(icon IN LISTS PIVNICEK_ICONS)
    set(icon_file resources/icons/${icon}.svg)
    set_source_files_properties(${icon_file} PROPERTIES QT_RESOURCE_ALIAS icons/${icon}.svg)
    list(APPEND PIVNICEK_ICON_FILES ${icon_file})
endforeach()

# The hand-drawn tally marks, five shapes in each of three sets (beer bars, wine letters V, drink little men):
# qrc:/qt/qml/Pivnicek/marks/<set><n>.svg (see qml/TallyMarks.qml, src/beermarks.h)
set(PIVNICEK_MARK_FILES "")
foreach(mark_set IN ITEMS mark wine drink)
    foreach(n RANGE 1 5)
        set(mark_file resources/marks/${mark_set}${n}.svg)
        set_source_files_properties(${mark_file} PROPERTIES QT_RESOURCE_ALIAS marks/${mark_set}${n}.svg)
        list(APPEND PIVNICEK_MARK_FILES ${mark_file})
    endforeach()
endforeach()

# The handwriting font of the total of the beer check (SPEC.MD 3.17 point 9): Patrick Hand, SIL Open Font License 1.1
# (LICENSES/OFL-1.1.txt); qrc:/qt/qml/Pivnicek/fonts/PatrickHand-Regular.ttf (see qml/BeerTotal.qml)
set(PIVNICEK_FONT_FILE resources/fonts/PatrickHand-Regular.ttf)
set_source_files_properties(${PIVNICEK_FONT_FILE} PROPERTIES QT_RESOURCE_ALIAS fonts/PatrickHand-Regular.ttf)

# The legal texts of LICENSES/ are compiled into the application (qrc:/qt/qml/Pivnicek/licenses/<file>), so that they
# cannot be missing from the package; the About screen shows them (SPEC.MD 3.6, src/aboutinfo.cpp).
set(PIVNICEK_LICENSE_FILES LGPL-3.0.txt GPL-3.0.txt FREEWARE.txt THIRD_PARTY_NOTICES.txt OFL-1.1.txt)
set(PIVNICEK_LICENSE_RESOURCES "")
foreach(license_file IN LISTS PIVNICEK_LICENSE_FILES)
    set(license_path LICENSES/${license_file})
    set_source_files_properties(${license_path} PROPERTIES QT_RESOURCE_ALIAS licenses/${license_file})
    list(APPEND PIVNICEK_LICENSE_RESOURCES ${license_path})
endforeach()

set_source_files_properties(qml/Icons.qml qml/Style.qml PROPERTIES QT_QML_SINGLETON_TYPE TRUE)

qt_add_qml_module(pivnicek
    URI Pivnicek
    VERSION 1.0
    QML_FILES
        qml/Main.qml
        qml/CheckScreen.qml
        qml/NewSessionView.qml
        qml/CheckTypeButton.qml
        qml/EntryRow.qml
        qml/ConfirmDialog.qml
        qml/Icons.qml
        qml/Style.qml
        qml/AddButton.qml
        qml/DialogButton.qml
        qml/ItemSummary.qml
        qml/CategoryBar.qml
        qml/ItemPickerDialog.qml
        qml/MenuConfigurationScreen.qml
        qml/ItemConfigurationDialog.qml
        qml/SettingsScreen.qml
        qml/AboutScreen.qml
        qml/GuestDialog.qml
        qml/SelectionPage.qml
        qml/SelectionBar.qml
        qml/SelectableRow.qml
        qml/SessionsScreen.qml
        qml/LocationsScreen.qml
        qml/LocationDialog.qml
        qml/LocationChoiceDialog.qml
        qml/SessionDialog.qml
        qml/SessionNameDialog.qml
        qml/DatePickerDialog.qml
        qml/BeerSelectionDialog.qml
        qml/BeerCheckView.qml
        qml/BeerEntryArea.qml
        qml/EntryGlass.qml
        qml/GlassVessel.qml
        qml/BeerMug.qml
        qml/WineGlass.qml
        qml/ShotGlass.qml
        qml/GlassSun.qml
        qml/LoadingScreen.qml
        qml/BeerHistory.qml
        qml/StandardEntryList.qml
        qml/TallyMarks.qml
        qml/BeerTotal.qml
        qml/CheckEditDialog.qml
    RESOURCES
        ${PIVNICEK_ICON_FILES}
        ${PIVNICEK_MARK_FILES}
        ${PIVNICEK_FONT_FILE}
        ${PIVNICEK_LICENSE_RESOURCES}
    SOURCES
        ${PIVNICEK_CORE_SOURCES}
)

# Compiles translations/pivnicek_<lang>.ts into the application resources (/i18n/pivnicek_<lang>.qm).
# The "update_translations" target refreshes the .ts files from the sources.
# IMMEDIATE_CALL is required: the deferred form of this command does not quote paths and breaks when the
# project path contains a space (as in "Qt Projects").
qt_add_translations(pivnicek
    IMMEDIATE_CALL
    SOURCE_TARGETS pivnicek
    TS_FILE_BASE pivnicek
    TS_FILE_DIR ${CMAKE_CURRENT_SOURCE_DIR}/translations
    LUPDATE_OPTIONS -no-obsolete
)

target_include_directories(pivnicek PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src) # the generated QML type registration includes headers by name
target_link_libraries(pivnicek PRIVATE Qt6::Quick Qt6::QuickControls2 Qt6::Sql)

if(ANDROID)
    # Licence: androiddeployqt bundles Qt's QML debugging plugins (qmltooling), also in Release builds, and one of
    # them (qmldbg_quick3dprofiler) pulls in libQt6Quick3DUtils, which is GPL-3.0-only (no LGPL option). The free
    # Qt licence forbids shipping it (MD files/LICENSING.md 2.5), so Release packages exclude them. Debug packages still contain
    # them (QML debugging in Qt Creator) and must never be distributed.
    if(NOT CMAKE_BUILD_TYPE STREQUAL "Debug")
        qt_import_plugins(pivnicek EXCLUDE_BY_TYPE qmltooling)
    endif()

    set_target_properties(pivnicek PROPERTIES
        # AndroidManifest.xml (splash theme) and res/ (launcher icon, splash colours)
        QT_ANDROID_PACKAGE_SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/android"
        QT_ANDROID_APP_ICON "@mipmap/ic_launcher"
        QT_ANDROID_PACKAGE_NAME "cz.prokopbocek.pivnicek2"
        QT_ANDROID_APP_NAME "Pivníček 2.0"
        QT_ANDROID_VERSION_NAME "${PROJECT_VERSION}"
        QT_ANDROID_VERSION_CODE 1
        QT_ANDROID_MIN_SDK_VERSION 28
        QT_ANDROID_TARGET_SDK_VERSION 37
    )
else()
    # Unit tests run on the desktop toolset (mingw_64), not on Android
    enable_testing()
    add_subdirectory(tests)
endif()
