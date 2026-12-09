# tabletop-kit

Code shared by the board and card games (Card Table first, then Pioneer
Strategy Game and the others), so each game holds only its own rules,
computer players, art and game screen. Builds on Windows, Linux and AmigaOS 4.

## What is in it

| Part | Target | Status |
|---|---|---|
| `include/tabletop/rng.hpp`: seeded random number generator (SplitMix64 seeding, xoshiro256**), identical on every system | `tabletop::core` | done |
| `cmake/version.cmake`: version `MAJOR.<commit count>` header from the game's own git history | (CMake script) | done |
| `cmake/amigaos4.cmake`: AmigaOS 4 cross-compile toolchain file and `os4_import_sdl3()` | (CMake toolchain) | done |
| `include/tabletop/ui/`: SDL 3 front end. `render.hpp` (drawing, bitmap fonts, buttons, input, colour theme), `qoi.hpp` (QOI images), `audio.hpp` (sound effects by name, looping music), `app.hpp` (one copy at a time, the window scaled to a fixed logical size, the 60-frame loop) | `tabletop::ui` | done |
| `assets/`: the DejaVu Sans font atlases the renderer loads (`font14`, `font18`, `font28b`). A game copies them into its own `assets` folder | (files) | done |
| Network play: sockets (Winsock, BSD sockets, AmigaOS bsdsocket.library), host and client, lobby with human, network and computer seats | `tabletop::net` | planned |

## Tests

`tabletoptests` checks the random number generator (including that its
sequence never changes, since every game's saves depend on it) and, with
the UI built, the QOI decoder, the fonts and drawing on SDL's software
renderer with no window. Build the kit on its own to run them:

```sh
cmake -S . -B build -G Ninja && cmake --build build && ./build/tabletoptests
```

## AmigaOS 4 notes

gcc 15 for PowerPC crashes or fails on C++ standard library code that
follows the AmigaOS SDK headers. Keep SDK headers in files of their own
that use plain C types (see `src/ui/os4_app.cpp`), away from `<string>`
and friends.

## Rules for this repository

- **What belongs here:** code that a second game needs as well. A game's
  rules, computer players, art and screen layout stay in the game.
- **No game-specific names:** the kit knows nothing about any one game.
  Network play moves opaque action text and per-player views that the game
  encodes and decodes itself.
- **Determinism:** the core is integer-only, so a seed plus the action list
  replays a game exactly on x86 and PowerPC.

## Using it in a game

```sh
git submodule add https://github.com/derfsss/tabletop-kit.git kit
```

```cmake
add_subdirectory(kit)
target_link_libraries(mygamecore PUBLIC tabletop::core)
target_link_libraries(mygame PRIVATE tabletop::ui)
# The fonts: copy ${TABLETOP_KIT_DIR}/assets next to the program's own assets.
```

After cloning a game, run `git submodule update --init` before building.
The kit is public under the BSD 3-Clause licence, like the games that use it.

To change the kit: commit and push here first, then bump the submodule
pointer in each game that should get the change. A pointer to a commit
that was never pushed breaks every clone.
