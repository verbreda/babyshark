# AI-assisted: portions of this file were generated or modified with AI
# assistance (OpenCode / Big Pickle) and reviewed by the maintainer.
# Licensed under the MIT License; see LICENSE and AI_USAGE.md.

cmake_minimum_required(VERSION 3.13)
project(babyshark VERSION 3.0 LANGUAGES CXX)

find_program(XXD_BIN NAMES xxd)
if(NOT XXD_BIN)
  message(FATAL_ERROR "xxd is required to generate help.cpp")
endif()

message("${CMAKE_PROJECT_NAME} version ${CMAKE_PROJECT_VERSION}")

FILE(GLOB CPP_SOURCES_NO_MAIN CONFIGURE_DEPENDS src/*.cpp)
LIST(REMOVE_ITEM CPP_SOURCES_NO_MAIN
  ${CMAKE_SOURCE_DIR}/src/main.cpp)

SET(CMAKE_CXX_STANDARD 17)
SET(CMAKE_CXX_STANDARD_REQUIRED ON)
# Do not overwrite CMAKE_CXX_FLAGS: user/tool-provided flags (sanitizers, etc.)
# must survive configuration. Warnings are applied per-target below.
add_compile_options(-Wall)
option(BABYSHARK_WEXTRA "Enable extra compiler warnings" OFF)
if(BABYSHARK_WEXTRA)
  add_compile_options(-Wextra)
endif()
SET(CMAKE_EXPORT_COMPILE_COMMANDS ON)
SET(CMAKE_COLOR_DIAGNOSTICS ON)

option(BABYSHARK_WERROR "Treat compiler warnings as errors" OFF)
if(BABYSHARK_WERROR)
  add_compile_options(-Werror)
endif()

option(BABYSHARK_SANITIZE "Build with AddressSanitizer and UBSan" OFF)
if(BABYSHARK_SANITIZE)
  add_compile_options(-fsanitize=address,undefined -fno-omit-frame-pointer)
  add_link_options(-fsanitize=address,undefined)
endif()

# The Debian package grants cap_net_raw/cap_net_admin in its postinst so the
# installed binary can capture without root. Disable this when a package
# should not modify capabilities on the target system.
option(BABYSHARK_DEB_SETCAP
  "Grant capture capabilities to the installed binary in the DEB postinst"
  ON)

add_compile_definitions(VERSION=\"${CMAKE_PROJECT_VERSION}\")

if (CMAKE_BUILD_TYPE MATCHES "tests")
	# googletest is optional; see parsers/CMakeLists.txt for the test setup.
  # Enable testing at the top level so `ctest` finds the parser_tests entry
  # registered by the parsers subdirectory.
  enable_testing()
  add_compile_options(-fprofile-arcs -ftest-coverage)
  add_link_options(--coverage)
endif()

# "PRIVATE" is not valid for include_directories(); it used to be added as a
# literal, non-existent include directory on every compile command.
include_directories(src pages/src parsers/src)
add_subdirectory(pages)
add_subdirectory(parsers)
add_library(commonlib STATIC ${CPP_SOURCES_NO_MAIN})

# Build main executable
add_executable(${CMAKE_PROJECT_NAME} src/main.cpp help.cpp)
target_link_libraries(${CMAKE_PROJECT_NAME} PRIVATE commonlib parserslib pageslib pcap ncurses pthread)

add_custom_command(
    OUTPUT ${CMAKE_CURRENT_BINARY_DIR}/help.cpp
    DEPENDS ${CMAKE_SOURCE_DIR}/help.txt
    COMMAND ${CMAKE_COMMAND} -E env XXD_BIN=${XXD_BIN}
            ${CMAKE_SOURCE_DIR}/scripts/gen_help_cpp.sh
            ${CMAKE_SOURCE_DIR}/help.txt ${CMAKE_CURRENT_BINARY_DIR}/help.cpp)

#Install instructions for main executable
install(TARGETS ${CMAKE_PROJECT_NAME}
COMPONENT linapp
DESTINATION "/usr/sbin"
CONFIGURATIONS Release Debug)

# Build the Debian package. Metadata is shared by CPack generators.
SET(CPACK_GENERATOR "DEB")
SET(CPACK_PACKAGE_NAME "babyshark")
SET(CPACK_PACKAGE_DIRECTORY "${CMAKE_BINARY_DIR}")
SET(CPACK_PACKAGE_VENDOR "David Verbree")
SET(CPACK_PACKAGE_CONTACT "David Verbree <david@verbree.org>")
SET(CPACK_PACKAGE_DESCRIPTION_SUMMARY
  "Text-based network monitoring and packet debug tool")
SET(CPACK_PACKAGE_DESCRIPTION
  "BabyShark is a text-based GUI network monitoring and debug tool for embedded Linux systems and terminals without a display manager. It monitors Ethernet streams, IPv4, ARP, IGMP and PTP traffic, provides a raw hex view, and can generate and transmit test packets.")
SET(CPACK_PACKAGE_HOMEPAGE_URL
  "https://gitlab.vihq.net/verbreda/netviewconsole")
SET(CPACK_RESOURCE_FILE_LICENSE "${CMAKE_SOURCE_DIR}/LICENSE")
SET(CPACK_DEBIAN_PACKAGE_MAINTAINER "David Verbree <david@verbree.org>")
SET(CPACK_DEBIAN_PACKAGE_SECTION "net")
SET(CPACK_DEBIAN_PACKAGE_PRIORITY "optional")
SET(CPACK_DEBIAN_FILE_NAME "DEB-DEFAULT")
SET(CPACK_DEBIAN_PACKAGE_DEPENDS "libpcap-dev (>=1.0), libncurses-dev (>=6.0), libc6-dev (>=2.0), libcap2-bin")
if(BABYSHARK_DEB_SETCAP)
  # Debian runs this control file as root after unpacking, so capability
  # changes happen on the target system rather than on the install host.
  SET(CPACK_DEBIAN_PACKAGE_CONTROL_EXTRA "${CMAKE_SOURCE_DIR}/scripts/postinst;")
endif()
INCLUDE(CPack)

