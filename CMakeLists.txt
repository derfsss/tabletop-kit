# tabletop-kit: code shared by the board and card games. Added to a game as a
# git submodule and pulled in with add_subdirectory(); it is built as part of
# the game's own build, once per build folder.
cmake_minimum_required(VERSION 3.20)
project(TabletopKit LANGUAGES CXX)

# For games: the kit's folder, e.g. for ${TABLETOP_KIT_DIR}/cmake/version.cmake.
set(TABLETOP_KIT_DIR ${CMAKE_CURRENT_SOURCE_DIR} CACHE INTERNAL "tabletop-kit source folder")

# ---- Core: no SDL, deterministic --------------------------------------------
# Header-only for now (the random number generator).
add_library(tabletop_core INTERFACE)
add_library(tabletop::core ALIAS tabletop_core)
target_include_directories(tabletop_core INTERFACE include)
target_compile_features(tabletop_core INTERFACE cxx_std_20)

# Still to come: the SDL 3 front end (window, scaling, rendering, fonts,
# QOI images, audio, menus) as tabletop::ui, and network play (sockets on
# Windows, Linux and AmigaOS 4; host, client and lobby) as tabletop::net.
