# Copyright (c) 2026 Prokop Bocek. All rights reserved.
# This file was created by Prokop Bocek.

cmake_minimum_required(VERSION 3.21)

project(Pivnicek VERSION 2.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 6.9 REQUIRED COMPONENTS Quick QuickControls2 LinguistTools)

# Source strings (qsTr / tr) are English; Czech and English translation files are kept in translations/.
qt_standard_project_setup(
    REQUIRES 6.9
    I18N_SOURCE_LANGUAGE en
    I18N_TRANSLATED_LANGUAGES cs en
)

qt_add_executable(pivnicek
    src/main.cpp
    src/localization.cpp
    src/localization.h
)

qt_add_qml_module(pivnicek
    URI Pivnicek
    VERSION 1.0
    QML_FILES
        qml/Main.qml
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
)

target_link_libraries(pivnicek PRIVATE Qt6::Quick Qt6::QuickControls2)

if(ANDROID)
    set_target_properties(pivnicek PROPERTIES
        QT_ANDROID_PACKAGE_NAME "cz.prokopbocek.pivnicek2"
        QT_ANDROID_APP_NAME "Pivníček 2.0"
        QT_ANDROID_VERSION_NAME "${PROJECT_VERSION}"
        QT_ANDROID_VERSION_CODE 1
        QT_ANDROID_MIN_SDK_VERSION 28
        QT_ANDROID_TARGET_SDK_VERSION 37
    )
endif()
