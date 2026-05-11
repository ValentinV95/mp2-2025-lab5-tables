file(GLOB SOURCES "*.cpp")

add_executable(tables_test ${SOURCES})

target_link_libraries(tables_test PRIVATE tables_lib gtest gtest_main)

include(GoogleTest)
gtest_discover_tests(tables_test)