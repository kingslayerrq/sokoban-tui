cmake_minimum_required(VERSION 3.15)
project(Sokoban CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# --- 1. Core Static Library (No ncurses allowed here) ---
add_library(core STATIC
    src/core/Position.cpp
    src/core/Level.cpp
    src/core/Game.cpp
)

target_include_directories(core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/src
)

target_compile_options(core PRIVATE -Wall -Wextra)

# --- 2. Sokoban Executable ---
add_executable(sokoban
    src/main.cpp
    src/ui/MenuScreen.cpp
    src/ui/PlayScreen.cpp
    src/ui/WinScreen.cpp
    src/platform/Paths.cpp
)

target_compile_options(sokoban PRIVATE -Wall -Wextra)

find_package(PkgConfig QUIET)
if(PkgConfig_FOUND)
    pkg_check_modules(NCURSES QUIET IMPORTED_TARGET ncursesw)
    if(NOT NCURSES_FOUND)
        pkg_check_modules(NCURSES REQUIRED IMPORTED_TARGET ncurses)
    endif()
    target_link_libraries(sokoban PRIVATE core PkgConfig::NCURSES)
else()
    set(CURSES_NEED_NCURSES TRUE)
    find_package(Curses REQUIRED)
    target_include_directories(sokoban PRIVATE ${CURSES_INCLUDE_DIRS})
    target_link_libraries(sokoban PRIVATE core ${CURSES_LIBRARIES})
endif()
