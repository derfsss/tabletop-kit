# Writes a game's version header. Run at every build (cmake -P), so the
# version follows the commits without re-running CMake.
#
# The version is MAJOR.COUNT, where COUNT is the number of commits in the
# game's repository (git rev-list --count HEAD): 0.10 is newer than 0.2, as
# in AmigaOS version strings. The date is the last commit's, so building the
# same commit twice gives the same program. Uncommitted changes don't count.
#
# Inputs: SRC (the game's source folder), OUT (header to write), PREFIX (macro
# prefix, e.g. CARDTABLE gives CARDTABLE_VERSION), NAME (shown in the build
# log), MAJOR, GIT (git program, may be empty), and FALLBACK_COUNT /
# FALLBACK_DATE for builds where git can't be run (the Docker builds pass
# them in from outside).
#
# Use from a game's CMakeLists.txt:
#   add_custom_target(mygame_version
#     COMMAND ${CMAKE_COMMAND} -DSRC=${CMAKE_SOURCE_DIR} -DOUT=${version_h}
#             -DPREFIX=MYGAME "-DNAME=My Game" -DMAJOR=0 "-DGIT=${GIT_EXECUTABLE}"
#             -DFALLBACK_COUNT=... -DFALLBACK_DATE=...
#             -P ${TABLETOP_KIT_DIR}/cmake/version.cmake
#     BYPRODUCTS ${version_h} VERBATIM)

if(NOT PREFIX)
    set(PREFIX GAME)
endif()
if(NOT NAME)
    set(NAME "${PREFIX}")
endif()

set(count "")
set(date "")
if(GIT)
    execute_process(COMMAND "${GIT}" -C "${SRC}" rev-list --count HEAD
                    OUTPUT_VARIABLE count RESULT_VARIABLE r1 OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET)
    execute_process(COMMAND "${GIT}" -C "${SRC}" log -1 --format=%cd --date=format:%d.%m.%Y
                    OUTPUT_VARIABLE date RESULT_VARIABLE r2 OUTPUT_STRIP_TRAILING_WHITESPACE ERROR_QUIET)
    if(NOT r1 EQUAL 0 OR NOT r2 EQUAL 0 OR NOT count MATCHES "^[1-9][0-9]*$")
        set(count "")
        set(date "")
    endif()
endif()
if(count STREQUAL "" AND FALLBACK_COUNT MATCHES "^[1-9][0-9]*$")
    set(count "${FALLBACK_COUNT}")
    set(date "${FALLBACK_DATE}")
endif()
if(count STREQUAL "")
    set(count 0) # no git and nothing passed in
endif()
if(NOT date MATCHES "^[0-9][0-9]\\.[0-9][0-9]\\.[0-9][0-9][0-9][0-9]$")
    set(date "01.01.2026")
endif()

set(text "// Written by tabletop-kit cmake/version.cmake at build time. Do not edit.\n#pragma once\n#define ${PREFIX}_VERSION \"${MAJOR}.${count}\"\n#define ${PREFIX}_VERSION_DATE \"${date}\"\n")
set(old "")
if(EXISTS "${OUT}")
    file(READ "${OUT}" old)
endif()
if(NOT old STREQUAL text) # only when it changes, so nothing rebuilds needlessly
    file(WRITE "${OUT}" "${text}")
    message(STATUS "${NAME} version ${MAJOR}.${count} (${date})")
endif()
