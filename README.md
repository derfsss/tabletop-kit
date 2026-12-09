# tabletop-kit

Code shared by the board and card games (Deep Seam, and later the others),
so each game holds only its own rules, computer players, art and game
screen. Builds on Windows, Linux and AmigaOS 4.

## What is in it

| Part | Target | Status |
|---|---|---|
| `include/tabletop/rng.hpp`: seeded random number generator (SplitMix64 seeding, xoshiro256**), identical on every system | `tabletop::core` | done |
| `cmake/version.cmake`: version `MAJOR.<commit count>` header from the game's own git history | (CMake script) | done |
| `cmake/amigaos4.cmake`: AmigaOS 4 cross-compile toolchain file and `os4_import_sdl3()` | (CMake toolchain) | done |
| SDL 3 front end: window, scaling, rendering, font atlases, QOI images, audio, menus and dialogs, single-instance handling | `tabletop::ui` | planned |
| Network play: sockets (Winsock, BSD sockets, AmigaOS bsdsocket.library), host and client, lobby with human, network and computer seats | `tabletop::net` | planned |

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
```

After cloning a game, run `git submodule update --init` before building.
The kit is private, so a CI job in a game's repository needs a token that
can read it.

To change the kit: commit and push here first, then bump the submodule
pointer in each game that should get the change. A pointer to a commit
that was never pushed breaks every clone.
