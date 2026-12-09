# tabletop-kit: code shared by the board and card games. Added to a game as a
# git submodule and pulled in with add_subdirectory(); it is built as part of
# the game's own build, once per build folder.
cmake_minimum_required(VERSION 3.20)
project(TabletopKit LANGUAGES CXX)

# For games: the kit's folder, e.g. for ${TABLETOP_KIT_DIR}/cmake/version.cmake
# and the shared assets in ${TABLETOP_KIT_DIR}/assets.
set(TABLETOP_KIT_DIR ${CMAKE_CURRENT_SOURCE_DIR} CACHE INTERNAL "tabletop-kit source folder")

# Strict C++20 (-std=c++20), as the games build.
set(CMAKE_CXX_EXTENSIONS OFF)

option(TABLETOP_HEADLESS "Build only tabletop::core (no SDL)" OFF)
option(TABLETOP_KIT_TESTS "Build the kit's own tests" ${PROJECT_IS_TOP_LEVEL})

# ---- Core: no SDL, deterministic --------------------------------------------
add_library(tabletop_core INTERFACE)
add_library(tabletop::core ALIAS tabletop_core)
target_include_directories(tabletop_core INTERFACE include)
target_compile_features(tabletop_core INTERFACE cxx_std_20)

# ---- UI: the SDL 3 front end -----------------------------------------------
if(NOT TABLETOP_HEADLESS)
  if(NOT TARGET SDL3::SDL3)
    if(AMIGAOS4)
      os4_import_sdl3()          # defined in cmake/amigaos4.cmake
    else()
      find_package(SDL3 REQUIRED CONFIG)
    endif()
  endif()
  add_library(tabletop_ui STATIC
    src/ui/app.cpp
    src/ui/single_copy.cpp
    src/ui/audio.cpp
    src/ui/qoi.cpp
    src/ui/render.cpp
  )
  if(AMIGAOS4)
    target_sources(tabletop_ui PRIVATE src/ui/os4_app.cpp)
  endif()
  add_library(tabletop::ui ALIAS tabletop_ui)
  target_include_directories(tabletop_ui PUBLIC include)
  target_compile_features(tabletop_ui PUBLIC cxx_std_20)
  target_link_libraries(tabletop_ui PUBLIC tabletop_core SDL3::SDL3)
  target_compile_options(tabletop_ui PRIVATE -Wall -Wextra)
endif()

# Still to come: network play (sockets on Windows, Linux and AmigaOS 4; host,
# client and lobby) as tabletop::net.

# ---- The kit's own tests ----------------------------------------------------
if(TABLETOP_KIT_TESTS)
  add_executable(tabletoptests tests/kit_tests.cpp)
  target_link_libraries(tabletoptests PRIVATE tabletop_core)
  if(NOT TABLETOP_HEADLESS)
    target_link_libraries(tabletoptests PRIVATE tabletop_ui)
    target_compile_definitions(tabletoptests PRIVATE TABLETOP_TEST_UI=1
                               "TABLETOP_TEST_ASSETS=\"${CMAKE_CURRENT_SOURCE_DIR}/assets/\"")
  endif()
  target_compile_options(tabletoptests PRIVATE -Wall -Wextra)
  if(NOT CMAKE_CROSSCOMPILING)
    enable_testing()
    add_test(NAME kit COMMAND tabletoptests)
  endif()
endif()
