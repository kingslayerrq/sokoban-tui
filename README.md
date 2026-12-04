# Sokoban TUI

[![CI](https://github.com/kingslayerrq/sokoban-tui/actions/workflows/ci.yml/badge.svg)](https://github.com/kingslayerrq/sokoban-tui/actions/workflows/ci.yml)

A terminal version of the classic box-pushing puzzle, written in C++17 with
ncurses. Runs on Windows, Linux and macOS.

```
#########
#   #   #
# b # G #
#   p   #
# G # b #
#   #   #
#########
```

"Sokoban" is Japanese for "warehouse keeper". You are the night-shift keeper of a
cramped warehouse where the day crew has left crates scattered across the floor.
Every crate has a marked storage spot, and the aisles are barely wide enough to
walk through. There is no forklift: you can only push a crate, never pull it, so
one careless shove into a corner can leave it stuck for good. Your shift ends
when every crate is on its mark.

## Features

- Levels are plain text files in `levels/`, so new ones can be added without
  recompiling.
- Unlimited undo, one move at a time, back to the start of the level.
- Restart the current level at any time.
- Save and continue: progress is written to a save file in your user data folder
  and restored from the menu, including the moves made so far in the current
  level.
- Menu, play and win screens drawn with ncurses, with a move counter.

## How to play

Push every box onto a goal tile. A level is solved when all boxes are on goals;
finish every level to complete the game.

### Controls

| Screen | Key | Action |
|---|---|---|
| Menu | Up / Down | Choose an option |
| Menu | Enter | Select: New Game, Continue or Quit |
| Play | Arrow keys | Move, pushing a box if one is in the way |
| Play | U | Undo the last move |
| Play | R | Restart the level |
| Play | S | Save |
| Play | Q | Save and return to the menu |
| Win | Enter | Next level (or back to the menu after the last one) |
| Win | Q | Return to the menu |

### Symbols

| Symbol | Meaning |
|---|---|
| `#` | Wall |
| `p` | Player |
| `P` | Player standing on a goal |
| `b` | Box |
| `*` | Box on a goal |
| `G` | Goal |

### Rules

- You can push one box at a time. A box will not move into a wall or another box.
- Boxes cannot be pulled.
- "Continue" on the menu loads the last save. The save is removed once the final
  level is completed.

### Adding levels

Levels are named `levels/level0.txt`, `levels/level1.txt`, and so on, with no gaps
in the numbering. The first line holds the number of rows and columns; the rows
follow, using the symbols above:

```
3 6
######
#pbG #
######
```

A level needs exactly one player, at least one box, and as many goals as boxes.
Blank lines after the last row are ignored.

## Download

Tagged versions are built for Windows, Linux and macOS and attached to the
[Releases](https://github.com/kingslayerrq/sokoban-tui/releases) page. Unzip
and keep `levels/` next to the executable; the game finds it there whichever
directory it is started from:

- Windows: double-click `sokoban.exe`, or run it from Windows Terminal,
  PowerShell or cmd.
- Linux and macOS: run `./sokoban` in a terminal.

The save file is kept per user, outside the game folder:

| Platform | Save file |
|---|---|
| Windows | `%APPDATA%\sokoban-tui\gamesave.txt` |
| macOS | `~/Library/Application Support/sokoban-tui/gamesave.txt` |
| Linux | `$XDG_DATA_HOME/sokoban-tui/gamesave.txt`, or `~/.local/share/sokoban-tui/gamesave.txt` |

## Building from source

Requirements: a C++17 compiler (`g++` or `clang++`), GNU `make`, and the ncurses
development library.

| Platform | Setup |
|---|---|
| macOS | Xcode command line tools (`xcode-select --install`); ncurses ships with the system |
| Linux (Debian/Ubuntu) | `sudo apt install build-essential libncurses-dev` |
| Windows | [MSYS2](https://www.msys2.org), then in the UCRT64 shell: `pacman -S make mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-ncurses mingw-w64-ucrt-x86_64-pkgconf` |

Then, from the repository root:

```
make          # build bin/sokoban (bin\sokoban.exe on Windows)
make run      # build and start the game
make clean    # remove obj/ and bin/
```

The game looks for `levels/` next to the executable, then one folder above it
(which is where `bin/sokoban` finds the repository's `levels/`), then in the
current directory.

Windows notes:

- Build from the MSYS2 UCRT64 shell, or from PowerShell/cmd with
  `C:\msys64\ucrt64\bin` on `PATH` (use `mingw32-make` there if `make` is not
  installed). Git Bash is not supported: it puts its own, older runtime DLLs
  ahead of the compiler's.
- Play in Windows Terminal, PowerShell or cmd.
- `make STATIC=1` links everything statically, giving an `.exe` that runs on a
  machine without MSYS2.

A `CMakeLists.txt` is also provided as an alternative to the Makefile.

### Checking for memory leaks

- Linux: `make clean && make SANITIZE=1 && make run` builds with AddressSanitizer
  (which includes leak detection) and UndefinedBehaviorSanitizer.
- macOS: `make && leaks --atExit -- ./bin/sokoban`.

## Project layout

```
src/core/   game rules, no ncurses: Position, Level, Move, LinkedStack, Game
src/ui/     ncurses screens: Screen (abstract), MenuScreen, PlayScreen, WinScreen
src/platform/  where the levels folder and the save file live on each OS
src/main.cpp
levels/     level files
.github/    CI and release workflows, and the scripts they run
```

## Technical highlights

- **Rules separated from rendering.** Everything in `src/core` is free of
  ncurses and is compiled into a static library, `libcore.a`, which the
  executable links. The UI only reads game state through const accessors.
- **Hand-written undo stack.** `LinkedStack<T>` (`src/core/LinkedStack.h`) is a
  singly linked list class template with its own destructor, copy constructor
  and copy assignment. The game uses it as `LinkedStack<Move>`.
- **Screens as a small state machine.** `MenuScreen`, `PlayScreen` and
  `WinScreen` derive from the abstract `Screen`. The main loop only holds a
  `Screen*`, calls `draw` and `handleInput` through it, and swaps screens based
  on the `Transition` each one returns.
- **Saves are replays.** A save stores the level index and the move history.
  Loading replays the moves on a fresh copy of the level, so a save whose moves
  are not legal on that level is rejected as corrupt instead of loaded.
- **Checked invariants.** Level files are validated on load (one player, at
  least one box, as many goals as boxes). `assert` guards bounds and internal
  invariants, and a `static_assert` keeps the menu labels in step with the
  `MenuOptions` enum.
- **Value type with operators.** `Position` overloads `+=`, `-=`, `+`, `==`,
  `!=` and `<<`, which keeps the movement code short.

## Continuous integration

Every push and pull request is built on Linux, macOS and Windows (MSYS2 UCRT64),
and with CMake. On Linux the game is also built with AddressSanitizer and
UndefinedBehaviorSanitizer and played through a pseudo-terminal by
`.github/scripts/smoke-test.sh`: new game, a few moves, undo, restart, save and
quit, started from an unrelated directory in both the repository layout and the
release-zip layout. Pushing a `v*` tag builds all three platforms and publishes them as a
release.

## About

This started as the final project for a C++ programming course at Duke
University.

## License

[MIT](LICENSE)
