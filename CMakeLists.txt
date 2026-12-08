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
    src/Entities/item.h
    src/Entities/item.cpp
    src/database.h
    src/database.cpp
    src/databasemapping.h
    src/databasemapping.cpp
    src/Models/itemcategoryqml.h
    src/Models/variantconversion.h
    src/Models/variantconversion.cpp
    src/Models/menuitemmodel.h
    src/Models/menuitemmodel.cpp
    src/Models/menucategorymodel.h
    src/Models/menucategorymodel.cpp
    src/Models/checkmodel.h
    src/Models/checkmodel.cpp
    src/Models/standardentrymodel.h
    src/Models/standardentrymodel.cpp
    src/Models/checkeditor.h
    src/Models/checkeditor.cpp
    src/Entities/guest.h
    src/Entities/guest.cpp
    src/guesteditor.h
    src/guesteditor.cpp
    src/Entities/check.h
    src/Entities/check.cpp
    src/Entities/entry.h
    src/Entities/entry.cpp
    src/Entities/category.h
    src/Entities/category.cpp
    src/Entities/options.h
    src/Entities/session.h
    src/Entities/session.cpp
    src/sessioncontroller.h
    src/sessioncontroller.cpp
    src/Models/sessionmodel.h
    src/Models/selectablelistmodel.h
    src/Models/selectablelistmodel.cpp
    src/Models/sessionmodel.cpp
    src/Models/locationmodel.h
    src/Models/locationmodel.cpp
    src/Entities/location.h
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
    src/Models/primaryitemmodel.h
    src/Models/primaryitemmodel.cpp
    src/beermarks.h
    src/beermarks.cpp
    src/Services/beerrecord.h
    src/Services/beerrecord.cpp
    src/Models/beerhistorymodel.h
    src/Models/beerhistorymodel.cpp
    src/beerfill.h
    src/beerfill.cpp
    src/Services/alcoholcalculationservice.h
    src/Services/alcoholcalculationservice.cpp
    src/Services/beercheckrulesservice.h
    src/Services/beercheckrulesservice.cpp
    src/Services/checkcalculationservice.h
    src/Services/checkcalculationservice.cpp
    src/Services/reminderschedule.h
    src/Services/reminderschedule.cpp
    src/notifier.h
    src/notifier.cpp
    src/swiperecogniser.h
    src/swiperecogniser.cpp
    src/Repositories/repositorynotifier.h
    src/Repositories/repositorynotifier.cpp
    src/Repositories/irepository.h
    src/Repositories/repositories.h
    src/Repositories/repositories.cpp
    src/Repositories/itemrepository.h
    src/Repositories/itemrepository.cpp
    src/Repositories/categoryrepository.h
    src/Repositories/categoryrepository.cpp
    src/Repositories/optionsrepository.h
    src/Repositories/optionsrepository.cpp
    src/Repositories/guestrepository.h
    src/Repositories/guestrepository.cpp
    src/Repositories/locationrepository.h
    src/Repositories/locationrepository.cpp
    src/Repositories/sessionrepository.h
    src/Repositories/sessionrepository.cpp
    src/Repositories/checkrepository.h
    src/Repositories/checkrepository.cpp
    src/Repositories/entryrepository.h
    src/Repositories/entryrepository.cpp
    src/Repositories/databasewritescope.h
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
        qml/EntryDisplay.qml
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

# The generated QML type registration includes the headers by name; the headers of the sub-folders are found through these directories
set(PIVNICEK_INCLUDE_DIRS ${CMAKE_CURRENT_SOURCE_DIR}/src ${CMAKE_CURRENT_SOURCE_DIR}/src/Entities ${CMAKE_CURRENT_SOURCE_DIR}/src/Repositories
    ${CMAKE_CURRENT_SOURCE_DIR}/src/Models ${CMAKE_CURRENT_SOURCE_DIR}/src/Services)
target_include_directories(pivnicek PRIVATE ${PIVNICEK_INCLUDE_DIRS})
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
