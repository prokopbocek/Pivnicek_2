# Copyright (c) 2026 Prokop Bocek. All rights reserved.
# This file was created by Prokop Bocek.

find_package(Qt6 6.9 REQUIRED COMPONENTS Test Sql)

# One executable per test class (tests/<name>.cpp); run them with ctest.
# Besides stdout, each test writes <build dir>/<name>.log with the details of the failures.
function(pivnicek_add_test name)
    add_executable(${name} ${name}.cpp ${PIVNICEK_CORE_SOURCES})
    target_include_directories(${name} PRIVATE ${CMAKE_SOURCE_DIR}/src)
    target_link_libraries(${name} PRIVATE Qt6::Test Qt6::Sql Qt6::QmlIntegration)
    add_test(NAME ${name} COMMAND ${name} -o -,txt -o ${CMAKE_BINARY_DIR}/${name}.log,txt)
endfunction()

pivnicek_add_test(tst_item)
pivnicek_add_test(tst_database)
pivnicek_add_test(tst_menuitemmodel)
pivnicek_add_test(tst_checkmodel)
