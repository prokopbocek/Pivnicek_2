# Copyright (c) 2026 Prokop Bocek. All rights reserved.
# This file was created by Prokop Bocek.

cmake_minimum_required(VERSION 3.21)

project(Pivnicek VERSION 2.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 6.8 REQUIRED COMPONENTS Quick)

qt_standard_project_setup(REQUIRES 6.8)

qt_add_executable(pivnicek
    src/main.cpp
)

qt_add_qml_module(pivnicek
    URI Pivnicek
    VERSION 1.0
    QML_FILES
        qml/Main.qml
)

target_link_libraries(pivnicek PRIVATE Qt6::Quick)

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
