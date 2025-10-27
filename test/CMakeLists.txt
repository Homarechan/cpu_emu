cmake_minimum_required(VERSION 3.10)
project(UnitTests)

include_directories(${CMAKE_CURRENT_SOURCE_DIR})

set(SOURCES test_main.c)

add_executable(UnitTests ${SOURCES})

target_link_libraries(UnitTests cmock unity)