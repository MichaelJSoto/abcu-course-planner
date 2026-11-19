# ============================================================================
# CMakeLists.txt
# Programmer: Michael Soto
# Date: November 18, 2026
# Version: 2.4.0
# Course: CS 499 Computer Science Capstone, Enhancement Two (algorithms and data structures)
#
# Intent:
#   Build the course planner library, the abcu_planner program and the unit tests with one
#   command on Windows (MSVC) and Linux (GCC).
#
# Decision:
#   The planner code lives in a static library, planner_core, that the program and the tests
#   both link, so the tests exercise exactly the code the advisors run. Warnings are errors
#   on both compilers, and PLANNER_SANITIZE adds AddressSanitizer (and UBSan on GCC and
#   Clang), which turns memory and undefined-behavior mistakes into failing tests. CS 300 was
#   one file built by hand with no tests (code review finding A12).
# ============================================================================
cmake_minimum_required(VERSION 3.22)

project(abcu_course_planner
    VERSION 2.4.0
    DESCRIPTION "ABCU course planner: prerequisite graph, semester plans and a data structure benchmark"
    LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(PLANNER_BUILD_TESTS "Build the doctest unit tests" ON)
option(PLANNER_WARNINGS_AS_ERRORS "Treat compiler warnings as errors" ON)
option(PLANNER_BUILD_BENCHMARKS "Build the benchmark and measurement programs" ON)
option(PLANNER_SANITIZE "Build with AddressSanitizer (and UBSan on GCC and Clang)" OFF)

# ---- Compiler settings shared by every target ------------------------------
add_library(planner_settings INTERFACE)
if(MSVC)
    target_compile_options(planner_settings INTERFACE /W4 /permissive- /utf-8 /EHsc)
    if(PLANNER_WARNINGS_AS_ERRORS)
        target_compile_options(planner_settings INTERFACE /WX)
    endif()
else()
    target_compile_options(planner_settings INTERFACE -Wall -Wextra -Wpedantic -Wshadow)
    if(PLANNER_WARNINGS_AS_ERRORS)
        target_compile_options(planner_settings INTERFACE -Werror)
    endif()
endif()

if(PLANNER_SANITIZE)
    if(MSVC)
        # MSVC offers AddressSanitizer only, and it cannot be combined with /RTC1.
        string(REPLACE "/RTC1" "" CMAKE_CXX_FLAGS_DEBUG "${CMAKE_CXX_FLAGS_DEBUG}")
        target_compile_options(planner_settings INTERFACE /fsanitize=address /Zi)
    else()
        set(PLANNER_SANITIZER_FLAGS
            -fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer)
        target_compile_options(planner_settings INTERFACE ${PLANNER_SANITIZER_FLAGS})
        target_link_options(planner_settings INTERFACE ${PLANNER_SANITIZER_FLAGS})
    endif()
endif()

# ---- The planner library ----------------------------------------------------
add_library(planner_core STATIC
    src/catalog.cpp
    src/course_tree.cpp
    src/csv.cpp
    src/graph.cpp
    src/menu.cpp
    src/semester_plan.cpp
    src/text.cpp)
target_include_directories(planner_core PUBLIC ${PROJECT_SOURCE_DIR}/include)
target_compile_definitions(planner_core PUBLIC PLANNER_VERSION="${PROJECT_VERSION}")
target_link_libraries(planner_core PUBLIC planner_settings)

# ---- The advisor's program --------------------------------------------------
add_executable(abcu_planner src/main.cpp)
target_link_libraries(abcu_planner PRIVATE planner_core)
# A copy of the ABCU catalog next to the program, so option 1 works with a plain Enter.
configure_file(${PROJECT_SOURCE_DIR}/data/abcu_catalog.csv
    ${PROJECT_BINARY_DIR}/abcu_catalog.csv COPYONLY)

# ---- Measurement programs (run on the Release preset) ---------------------------
if(PLANNER_BUILD_BENCHMARKS)
    foreach(program structures graph_scaling plan_quality)
        add_executable(${program} bench/${program}.cpp)
        target_link_libraries(${program} PRIVATE planner_core)
    endforeach()
    # The rejected recursive design, kept only to measure where it fails.
    add_executable(recursion_probe bench/recursion_probe.cpp)
    target_link_libraries(recursion_probe PRIVATE planner_settings)
endif()

# ---- Unit tests -------------------------------------------------------------
if(PLANNER_BUILD_TESTS)
    enable_testing()
    add_executable(planner_tests
        tests/test_main.cpp
        tests/test_catalog.cpp
        tests/test_course_tree.cpp
        tests/test_csv.cpp
        tests/test_graph.cpp
        tests/test_headers.cpp
        tests/test_menu.cpp
        tests/test_semester_plan.cpp
        tests/test_text.cpp)
    # doctest is third-party code, so its own warnings are not ours to fail on.
    target_include_directories(planner_tests SYSTEM PRIVATE ${PROJECT_SOURCE_DIR}/third_party/doctest)
    target_compile_definitions(planner_tests PRIVATE PLANNER_SOURCE_DIR="${PROJECT_SOURCE_DIR}")
    target_link_libraries(planner_tests PRIVATE planner_core)
    add_test(NAME planner_tests COMMAND planner_tests)
endif()
