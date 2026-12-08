# Copyright (c) 2026 Prokop Bocek. All rights reserved.
# This file was created by Prokop Bocek.

find_package(Qt6 6.9 REQUIRED COMPONENTS Test Sql)

# One executable per test class (tests/<name>.cpp); run them with ctest.
# Besides stdout, each test writes <build dir>/<name>.log with the details of the failures.
function(pivnicek_add_test name)
    add_executable(${name} ${name}.cpp ${PIVNICEK_CORE_SOURCES})
    target_include_directories(${name} PRIVATE ${PIVNICEK_INCLUDE_DIRS})
    target_link_libraries(${name} PRIVATE Qt6::Test Qt6::Sql Qt6::QmlIntegration)
    add_test(NAME ${name} COMMAND ${name} -o -,txt -o ${CMAKE_BINARY_DIR}/${name}.log,txt)
endfunction()

pivnicek_add_test(tst_item)
pivnicek_add_test(tst_entities)
pivnicek_add_test(tst_numberformat)
pivnicek_add_test(tst_database)
pivnicek_add_test(tst_menuitemmodel)
pivnicek_add_test(tst_checkmodel)
pivnicek_add_test(tst_standardentrymodel)
pivnicek_add_test(tst_menuseeder)
pivnicek_add_test(tst_settings)
pivnicek_add_test(tst_aboutinfo)
pivnicek_add_test(tst_session)
pivnicek_add_test(tst_guest)
pivnicek_add_test(tst_sessionmodel)
pivnicek_add_test(tst_location)
pivnicek_add_test(tst_swiperecogniser)
pivnicek_add_test(tst_beermarks)
pivnicek_add_test(tst_beerrecord)
pivnicek_add_test(tst_beerfill)
pivnicek_add_test(tst_alcohol)
pivnicek_add_test(tst_checkcalculation)
pivnicek_add_test(tst_beercheckrules)
pivnicek_add_test(tst_reminders)
pivnicek_add_test(tst_checkeditor)
pivnicek_add_test(tst_repositories)
pivnicek_add_test(tst_configrepositories)
pivnicek_add_test(tst_runtimerepositories)

# Checks the .ts files (it reads the sources, so it does not need the data layer)
add_executable(tst_translations tst_translations.cpp)
target_link_libraries(tst_translations PRIVATE Qt6::Test)
add_test(NAME tst_translations COMMAND tst_translations -o -,txt -o ${CMAKE_BINARY_DIR}/tst_translations.log,txt)

# Licence compliance: reads the CMakeLists.txt, QML and C++ files, tools/qt-module-allowlist.txt and LICENSES/
add_executable(tst_licensing tst_licensing.cpp)
target_link_libraries(tst_licensing PRIVATE Qt6::Test)
add_test(NAME tst_licensing COMMAND tst_licensing -o -,txt -o ${CMAKE_BINARY_DIR}/tst_licensing.log,txt)
