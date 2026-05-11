file(GLOB SOURCES "*.cpp")

add_library(tables_lib ${SOURCES})

target_include_directories(tables_lib PUBLIC ${CMAKE_SOURCE_DIR}/include)