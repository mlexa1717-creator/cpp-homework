cmake_minimum_required(VERSION 3.21)
project(hw02 LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
if(MSVC)
    add_compile_options(/utf-8)
endif()

include(cmake/variant.cmake)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS variant.txt)
file(GLOB_RECURSE student_cpp CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp")
add_executable(program main.cpp ${student_cpp})
target_include_directories(program PRIVATE include src)
add_executable(code_example EXCLUDE_FROM_ALL examples/example.cpp)
add_custom_target(run_code_example
    COMMAND $<TARGET_FILE:code_example> DEPENDS code_example VERBATIM)

enable_testing()
foreach(i IN ITEMS 1 2 3)
    add_test(NAME open.${i} COMMAND "${CMAKE_COMMAND}"
        "-DPROGRAM=$<TARGET_FILE:program>" "-DCASE_NAME=open.${i}"
        "-DINPUT=${CMAKE_CURRENT_SOURCE_DIR}/data/0${i}.in"
        "-DEXPECTED=${CMAKE_CURRENT_SOURCE_DIR}/data/0${i}.out"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/check.cmake")
endforeach()
add_custom_target(example
    COMMAND $<TARGET_FILE:program> data/01.in
    DEPENDS program WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}" VERBATIM)
add_custom_target(check_mine DEPENDS program)
foreach(i IN ITEMS 1 2 3)
    add_custom_command(TARGET check_mine POST_BUILD COMMAND "${CMAKE_COMMAND}"
        "-DPROGRAM=$<TARGET_FILE:program>" "-DCASE_NAME=own.${i}"
        "-DINPUT=${CMAKE_CURRENT_SOURCE_DIR}/my_tests/0${i}.in"
        "-DEXPECTED=${CMAKE_CURRENT_SOURCE_DIR}/my_tests/0${i}.out"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/check.cmake" VERBATIM)
endforeach()
add_custom_target(submission
    COMMAND "${CMAKE_COMMAND}" -E tar cf "${CMAKE_BINARY_DIR}/hw02-${variant_code}.zip"
            --format=zip -- src my_tests variant.txt answer.md
    WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}" VERBATIM)
