# SPDX-License-Identifier: MIT
cmake_minimum_required(VERSION 3.16)

project(ember_scar
  VERSION 1.0.0
  DESCRIPTION "A 2D tactical extraction shooter built on raylib"
  LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release CACHE STRING "" FORCE)
endif()

option(EMBER_SCAR_WERROR "Treat compiler warnings as errors" OFF)

# --- raylib -----------------------------------------------------------------
# Use an installed raylib when one is available, otherwise fetch and build it.
# NOTE: raylib's installed config uses SameMajorVersion compatibility, so a
# request for an older major version is rejected even though the target is
# perfectly usable. Ask for no specific version and check the target instead.
find_package(raylib QUIET)
if(NOT TARGET raylib)
  include(FetchContent)
  set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
  set(BUILD_GAMES    OFF CACHE BOOL "" FORCE)
  FetchContent_Declare(raylib
    GIT_REPOSITORY https://github.com/raysan5/raylib.git
    GIT_TAG        5.5
    GIT_SHALLOW    TRUE)
  FetchContent_MakeAvailable(raylib)
endif()

# --- assets -----------------------------------------------------------------
# The sprite atlas is not part of the repository; see THIRD_PARTY_NOTICES.md.
# Fail loudly at configure time rather than with a confusing compile error.
if(NOT EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/assets/spritesheet.h")
  message(FATAL_ERROR
    "assets/spritesheet.h is missing.\n"
    "  See assets/README.md for how to supply it, or run\n"
    "    python3 tools/make_placeholder_atlas.py assets/spritesheet.h\n"
    "  to generate a blank placeholder that compiles but does not render.")
endif()

# --- game -------------------------------------------------------------------
file(GLOB_RECURSE EMBER_SCAR_SOURCES CONFIGURE_DEPENDS src/*.cpp)
add_executable(ember_scar ${EMBER_SCAR_SOURCES})

# `src` on the include path is what lets every file use project-root-relative
# includes such as "game/game_engine.h" instead of fragile "../../" chains.
target_include_directories(ember_scar PRIVATE src assets)
target_link_libraries(ember_scar PRIVATE raylib)

if(MSVC)
  target_compile_options(ember_scar PRIVATE /W4 /utf-8)
  if(EMBER_SCAR_WERROR)
    target_compile_options(ember_scar PRIVATE /WX)
  endif()
  # Console-less release build on Windows.
  set_target_properties(ember_scar PROPERTIES WIN32_EXECUTABLE $<CONFIG:Release>)
else()
  target_compile_options(ember_scar PRIVATE -Wall -Wextra -Wshadow)
  if(EMBER_SCAR_WERROR)
    target_compile_options(ember_scar PRIVATE -Werror)
  endif()
endif()

if(APPLE)
  target_link_libraries(ember_scar PRIVATE
    "-framework IOKit" "-framework Cocoa" "-framework OpenGL")
endif()

install(TARGETS ember_scar RUNTIME DESTINATION bin)
