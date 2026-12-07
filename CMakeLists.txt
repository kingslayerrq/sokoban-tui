# Sokoban TUI
#
#   cmake -B build                     configure, once
#   cmake --build build                build build/sokoban (sokoban.exe on Windows)
#   cmake --build build --target run   build, then start the game
#   ctest --test-dir build             run the unit tests
#
# Options, added to the first command as -DNAME=ON:
#   SANITIZE       macOS/Linux: build with AddressSanitizer and UBSan
#   STATIC         Windows: link statically so the .exe runs without MSYS2
#                  Linux: link the C++ runtime statically
#   WERROR         treat compiler warnings as errors
#   BUILD_TESTING  on by default: build the unit tests in tests/
#
# -DCMAKE_BUILD_TYPE=Release builds optimised and without asserts; the default
# is Debug. CMakePresets.json names the common combinations.
#
# Keep the build folder directly inside the repository (build, build-release,
# ...): the game looks for levels/ one folder above its executable.

cmake_minimum_required(VERSION 3.16)
project(Sokoban CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Writes build/compile_commands.json, which editors read to find the include
# paths and flags of every file.
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(BUILD_TESTING "Build the unit tests in tests/" ON)
option(SANITIZE "Build with AddressSanitizer and UBSan (macOS/Linux only)" OFF)
option(STATIC "Link statically (Windows: fully, Linux: the C++ runtime)" OFF)
option(WERROR "Treat compiler warnings as errors" OFF)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    message(STATUS "No build type given: using Debug")
    set(CMAKE_BUILD_TYPE Debug CACHE STRING "Debug, Release, RelWithDebInfo or MinSizeRel" FORCE)
endif()

# ------------------------------------------------------------ build flags --
# Set before any target is defined, so the game, the tests and GoogleTest are
# all built the same way.

if(SANITIZE)
    add_compile_options(-fsanitize=address,undefined -fno-omit-frame-pointer)
    add_link_options(-fsanitize=address,undefined)
endif()

if(STATIC)
    if(MINGW)
        add_link_options(-static)
    elseif(UNIX AND NOT APPLE)
        # ncurses and libc stay shared; only the compiler's own runtime is
        # linked in, so the binary does not need a matching libstdc++.
        add_link_options(-static-libstdc++ -static-libgcc)
    endif()
endif()

# Debug builds with libstdc++ (g++ on Linux and MinGW): an out-of-range [] on a
# std::string or std::vector aborts with a message instead of reading garbage.
# MinGW has no sanitizers, so this is its only bounds check.
add_compile_definitions($<$<CONFIG:Debug>:_GLIBCXX_ASSERTIONS>)

# Warnings for this project's own code, not for GoogleTest.
set(WARNING_FLAGS -Wall -Wextra)
if(WERROR)
    list(APPEND WARNING_FLAGS -Werror)
endif()

# ----------------------------------------------------------- core library --
# The game rules. No ncurses here: only the executable gets the ncurses flags,
# so src/core cannot depend on it.

add_library(core STATIC
    src/core/Position.cpp
    src/core/Level.cpp
    src/core/Game.cpp
)

target_include_directories(core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_compile_options(core PRIVATE ${WARNING_FLAGS})

# --------------------------------------------------------------- the game --

add_executable(sokoban
    src/main.cpp
    src/ui/MenuScreen.cpp
    src/ui/PlayScreen.cpp
    src/ui/WinScreen.cpp
    src/platform/Paths.cpp
)

target_compile_options(sokoban PRIVATE ${WARNING_FLAGS})
target_link_libraries(sokoban PRIVATE core)

# Ask pkg-config for the wide-character ncurses first, then the plain one.
find_package(PkgConfig QUIET)
if(PkgConfig_FOUND)
    pkg_check_modules(NCURSES QUIET ncursesw)
    if(NOT NCURSES_FOUND)
        pkg_check_modules(NCURSES QUIET ncurses)
    endif()
endif()

if(NCURSES_FOUND)
    # pkg-config reports a second set of results for static linking.
    set(NC NCURSES)
    if(STATIC AND MINGW)
        set(NC NCURSES_STATIC)
        target_compile_definitions(sokoban PRIVATE NCURSES_STATIC)
    endif()
    # SYSTEM: no warnings from the ncurses headers.
    target_include_directories(sokoban SYSTEM PRIVATE ${${NC}_INCLUDE_DIRS})
    target_compile_options(sokoban PRIVATE ${${NC}_CFLAGS_OTHER})
    target_link_directories(sokoban PRIVATE ${${NC}_LIBRARY_DIRS})
    target_link_libraries(sokoban PRIVATE ${${NC}_LIBRARIES})
else()
    # No pkg-config, or it does not know ncurses (stock macOS): use CMake's
    # own search, which finds the system library.
    set(CURSES_NEED_NCURSES TRUE)
    find_package(Curses REQUIRED)
    target_include_directories(sokoban SYSTEM PRIVATE ${CURSES_INCLUDE_DIRS})
    target_link_libraries(sokoban PRIVATE ${CURSES_LIBRARIES})
endif()

# cmake --build build --target run
# USES_TERMINAL hands the real terminal to the game, which ncurses needs.
add_custom_target(run
    COMMAND sokoban
    USES_TERMINAL
    COMMENT "Starting the game"
)

# ------------------------------------------------------------- unit tests --
# GoogleTest, run through CTest. Every tests/*.cpp is compiled into one
# executable, sokoban_tests, which links the core library and GoogleTest's own
# main(). No ncurses, so it runs anywhere.
#
# -DBUILD_TESTING=OFF leaves all of this out.

if(BUILD_TESTING)
    enable_testing()

    # CONFIGURE_DEPENDS: a new file in tests/ is picked up by the next build.
    file(GLOB TEST_SOURCES CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/tests/*.cpp)

    if(TEST_SOURCES)
        # Use the time of extraction for downloaded files, so they rebuild when
        # the pinned version changes.
        if(POLICY CMP0135)
            cmake_policy(SET CMP0135 NEW)
        endif()

        # Downloaded once into the build folder, pinned to a release. The hash
        # makes the configure step fail if the download is not that release.
        include(FetchContent)
        FetchContent_Declare(googletest
            URL https://github.com/google/googletest/archive/refs/tags/v1.18.0.tar.gz
            URL_HASH SHA256=6e3191c1455468b3fc35a417fb565c1c5071aee1b7e7f85e30cf48a98d37d8b5
        )
        set(BUILD_GMOCK OFF CACHE BOOL "" FORCE)
        set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
        FetchContent_MakeAvailable(googletest)

        add_executable(sokoban_tests ${TEST_SOURCES})
        target_compile_options(sokoban_tests PRIVATE ${WARNING_FLAGS})
        target_link_libraries(sokoban_tests PRIVATE core GTest::gtest_main)

        # Absolute path of the shipped levels, so a test can load them whatever
        # directory it is started from.
        target_compile_definitions(sokoban_tests PRIVATE
            SOKOBAN_LEVELS_DIR="${CMAKE_CURRENT_SOURCE_DIR}/levels"
        )

        # Windows: link statically, so the tests also start from an editor or a
        # shell that does not have the MSYS2 runtime DLLs on PATH.
        if(MINGW)
            target_link_options(sokoban_tests PRIVATE -static)
        endif()

        # Registers each TEST() with CTest by asking the built executable.
        include(GoogleTest)
        gtest_discover_tests(sokoban_tests DISCOVERY_TIMEOUT 60)
    else()
        message(STATUS "No tests/*.cpp found: skipping the unit tests")
    endif()
endif()
