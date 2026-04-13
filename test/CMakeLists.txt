file(GLOB SOURCES "*.cpp")

add_executable(tables_tests ${SOURCES})


target_link_libraries(tables_tests PRIVATE tables_lib gtest gtest_main)

include(GoogleTest)
gtest_discover_tests(tables_tests)