cmake_minimum_required(VERSION 3.25)

file(READ "${CMAKE_SOURCE_DIR}/VERSION" VER_RAW)
string(STRIP ${VER_RAW} HYPRUTILS_VERSION)
add_compile_definitions(HYPRUTILS_VERSION="${HYPRUTILS_VERSION}")

project(
  hyprutils
  VERSION ${HYPRUTILS_VERSION}
  DESCRIPTION "Small C++ library for utilities used across the Hypr* ecosystem")

option(BUILD_SHARED_LIBS "Build shared libraries" ON)

include(CTest)
include(GNUInstallDirs)

set(PREFIX ${CMAKE_INSTALL_PREFIX})
set(INCLUDE ${CMAKE_INSTALL_FULL_INCLUDEDIR})
set(LIBDIR ${CMAKE_INSTALL_FULL_LIBDIR})

configure_file(hyprutils.pc.in hyprutils.pc @ONLY)

set(CMAKE_CXX_STANDARD 26)
add_compile_options(
  -Wall
  -Wextra
  -Wpedantic
  -Wno-unused-parameter
  -Wno-unused-value
  -Wno-missing-field-initializers
  -Wno-narrowing
  -Wno-pointer-arith)
set(CMAKE_EXPORT_COMPILE_COMMANDS TRUE)

add_compile_definitions($<$<CONFIG:Debug>:HYPRLAND_DEBUG>)
add_compile_options($<$<NOT:$<CONFIG:Debug>>:-O3>)

if(NOT CMAKE_CONFIGURATION_TYPES)
  if(CMAKE_BUILD_TYPE MATCHES Debug OR CMAKE_BUILD_TYPE MATCHES DEBUG)
    message(STATUS "Configuring hyprutils in Debug")
    set(BUILD_TESTING ON)
  else()
    message(STATUS "Configuring hyprutils in Release")
    set(BUILD_TESTING OFF)
  endif()
endif()

file(GLOB_RECURSE SRCFILES CONFIGURE_DEPENDS "src/*.cpp" "include/*.hpp")
file(GLOB_RECURSE PUBLIC_HEADERS CONFIGURE_DEPENDS "include/*.hpp")
list(FILTER SRCFILES EXCLUDE REGEX "eventLoop/backend/(Epoll|Kqueue)\\.cpp$")

if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
  list(APPEND SRCFILES "${CMAKE_CURRENT_SOURCE_DIR}/src/eventLoop/backend/Epoll.cpp")
elseif(CMAKE_SYSTEM_NAME MATCHES "FreeBSD|OpenBSD|NetBSD|DragonFly")
  find_package(Threads REQUIRED)
  set(EVENT_LOOP_LIBRARIES Threads::Threads)
  list(APPEND SRCFILES "${CMAKE_CURRENT_SOURCE_DIR}/src/eventLoop/backend/Kqueue.cpp")
else()
  message(FATAL_ERROR "Unsupported event-loop platform: ${CMAKE_SYSTEM_NAME}")
endif()

find_package(PkgConfig REQUIRED)
pkg_check_modules(deps REQUIRED IMPORTED_TARGET pixman-1)

add_library(hyprutils ${SRCFILES})
target_include_directories(
  hyprutils
  PUBLIC "./include"
  PRIVATE "./src")
set_target_properties(hyprutils PROPERTIES VERSION ${hyprutils_VERSION}
                                           SOVERSION 13)
target_link_libraries(hyprutils PkgConfig::deps ${EVENT_LOOP_LIBRARIES})

# Bind our own calls to our own functions. Otherwise a host exporting a symbol
# with the same name would interpose it.
target_link_options(hyprutils PRIVATE -Wl,-Bsymbolic-functions)

if(BUILD_TESTING)
  # GTest
  find_package(GTest CONFIG REQUIRED)
  include(GoogleTest)
  file(GLOB_RECURSE TESTFILES CONFIGURE_DEPENDS "tests/*.cpp")
  add_executable(hyprutils_tests ${TESTFILES})

  target_compile_options(hyprutils_tests PRIVATE --coverage -fsanitize=address)
  target_link_options(hyprutils_tests PRIVATE --coverage)

  target_include_directories(
    hyprutils_tests
    PUBLIC "./include"
    PRIVATE "./src" "./src/include" "./protocols" "${CMAKE_BINARY_DIR}")
  target_link_libraries(hyprutils_tests PRIVATE asan hyprutils GTest::gtest_main
                                                       PkgConfig::deps)
  gtest_discover_tests(hyprutils_tests
    PROPERTIES ENVIRONMENT "ASAN_OPTIONS=detect_leaks=0"
  )

  # Add coverage to hyprutils for test builds
  target_compile_options(hyprutils PRIVATE --coverage)
  target_link_options(hyprutils PRIVATE --coverage)
endif()

# Installation
install(TARGETS hyprutils)
install(DIRECTORY "include/hyprutils" DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})
install(FILES ${CMAKE_BINARY_DIR}/hyprutils.pc
        DESTINATION ${CMAKE_INSTALL_LIBDIR}/pkgconfig)
