# AI-assisted: portions of this file were generated or modified with AI
# assistance (OpenCode / Big Pickle) and reviewed by the maintainer.
# Licensed under the MIT License; see LICENSE and AI_USAGE.md.

cmake_minimum_required(VERSION 3.13)

FILE(GLOB CPP_SOURCES CONFIGURE_DEPENDS src/*.cpp)

add_library(parserslib STATIC ${CPP_SOURCES})

FILE(GLOB CPP_TEST_SOURCES CONFIGURE_DEPENDS tests/*.cpp)

if (CMAKE_BUILD_TYPE MATCHES "tests")
    enable_testing()

    # Prefer the vendored submodule when it has been initialized; otherwise
    # fall back to a system GTest. Tests are skipped (with a warning) when
    # neither is available so configuration still succeeds.
    if (EXISTS "${PROJECT_SOURCE_DIR}/googletest-src/CMakeLists.txt")
        add_subdirectory(${PROJECT_SOURCE_DIR}/googletest-src ${CMAKE_BINARY_DIR}/googletest-build EXCLUDE_FROM_ALL)
        set(GTEST_TARGET gtest_main)
    else()
        find_package(GTest QUIET)
        if (GTest_FOUND)
            set(GTEST_TARGET GTest::gtest_main)
        endif()
    endif()

    if (GTEST_TARGET)
        add_executable(parser_tests ${CPP_TEST_SOURCES})
        target_link_libraries(parser_tests commonlib parserslib pcap ncurses pthread ${GTEST_TARGET})

        # Register each GoogleTest case as its own CTest test so failures and
        # timings are reported per case and `ctest -R` can select them. The
        # tests load ./pcaps, so keep the build directory as the working
        # directory (the pcaps are copied there below).
        include(GoogleTest)
        gtest_discover_tests(parser_tests
            WORKING_DIRECTORY ${CMAKE_BINARY_DIR})

        set(CMAKE_MODULE_PATH ${PROJECT_SOURCE_DIR})
        include(CodeCoverage)
        append_coverage_compiler_flags_to_target(parser_tests)

        set(COVERAGE_EXCLUDES "/usr/*"
            "${PROJECT_SOURCE_DIR}/googletest-src/*"
            "${PROJECT_SOURCE_DIR}/src/*"
            "${PROJECT_SOURCE_DIR}/pages/*"
            "${CMAKE_CURRENT_SOURCE_DIR}/tests/*")

        find_program(GCOVR_BIN NAMES gcovr)
        find_program(LCOV_BIN NAMES lcov)
        if (GCOVR_BIN)
            setup_target_for_coverage_gcovr_html(
                NAME parser_tests_coverage_html
                EXECUTABLE parser_tests
                BASE_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/src"
                DEPENDENCIES commonlib parserslib
                EXCLUDE ${COVERAGE_EXCLUDES})
            setup_target_for_coverage_gcovr_xml(
                NAME parser_tests_coverage_xml
                EXECUTABLE parser_tests
                BASE_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/src"
                DEPENDENCIES commonlib parserslib
                EXCLUDE ${COVERAGE_EXCLUDES})
        else()
            message(STATUS "gcovr not found: coverage html/xml targets disabled")
        endif()
        if (LCOV_BIN)
            setup_target_for_coverage_lcov(
                NAME parser_tests_coverage_lcov
                EXECUTABLE parser_tests
                BASE_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/src"
                DEPENDENCIES commonlib parserslib
                EXCLUDE ${COVERAGE_EXCLUDES})
        else()
            message(STATUS "lcov not found: coverage lcov target disabled")
        endif()

        file(COPY ${CMAKE_CURRENT_SOURCE_DIR}/tests/pcaps DESTINATION ${CMAKE_BINARY_DIR}/)
    else()
        message(WARNING "GTest not available: parser_tests target disabled (initialize googletest-src or install GTest)")
    endif()
endif()
