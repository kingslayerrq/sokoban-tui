# SOKOBAN

A terminal version of the classic box-pushing puzzle, written in C++17 with ncurses.

## Backstory

"Sokoban" is Japanese for "warehouse keeper". You are the night-shift keeper of a
cramped warehouse where the day crew has left crates scattered across the floor.
Every crate has a marked storage spot, and the aisles are barely wide enough to
walk through. There is no forklift: you can only push a crate, never pull it, so
one careless shove into a corner can leave it stuck for good. Your shift ends
when every crate is on its mark.

## Goal

Push every box onto a goal tile. A level is solved when all boxes are on goals;
finish every level to complete the game.

## Features

- Levels are loaded from plain text files in `levels/`, so new ones can be added
  without recompiling.
- Unlimited undo, one move at a time, back to the start of the level.
- Restart the current level at any time.
- Save and continue: progress is written to `gamesave.txt` and restored from the
  menu, including the moves made so far in the current level.
- Menu, play and win screens drawn with ncurses, with a move counter.

## How to play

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
!!! There should not be an empty line at the end of the file.

## Building and running

Requirements: a C++17 compiler (`g++` or `clang++`), GNU `make`, and the ncurses
development library.

| Platform | Setup |
|---|---|
| macOS | Xcode command line tools (`xcode-select --install`); ncurses ships with the system |
| Linux (Debian/Ubuntu) | `sudo apt install build-essential libncurses-dev` |
| Windows | [MSYS2](https://www.msys2.org), then in the UCRT64 shell: `pacman -S make mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-ncurses mingw-w64-ucrt-x86_64-pkgconf` |

Then, from this directory:

```
make          # build bin/sokoban (bin\sokoban.exe on Windows)
make run      # build and start the game
make clean    # remove obj/ and bin/
```

The game looks for `levels/` and writes `gamesave.txt` in the current directory,
so start it from this directory (`make run` does).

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
src/main.cpp
levels/     level files
```

`src/core` is compiled into a static library, `libcore.a`, which is linked into
the game executable.

## Required C++ features

| Feature | Where |
|---|---|
| Constructor overloading | `Position()` and `Position(int, int)`; `Level()` and `Level(lines)` |
| Operator overloading | `Position`: `+=`, `-=`, `+`, `==`, `!=`, `<<`; `LinkedStack`: `=`, `<<`; `Move` and `Tile`: `<<` |
| Inheritance | `MenuScreen`, `PlayScreen` and `WinScreen` derive from `Screen` |
| Encapsulation | Private state behind const getters in `Position`, `Level`, `Game`, `LinkedStack` |
| Polymorphism (dynamic) | `main.cpp` drives every screen through a `Screen*` |
| `new` and `delete` | `LinkedStack` nodes; screens created and destroyed in `main.cpp` |
| `assert` | Level invariants and bounds in `Level.cpp`; unreachable case in `Position.cpp` |
| `static_assert` | Menu labels match the `MenuOptions` enum in `MenuScreen.h` |
| Load and save a file | Levels read in `Level::loadFromFile`; `Game::save` and `Game::load` |

## Additional C++ features

1. **Linked list**: `LinkedStack` (`src/core/LinkedStack.h`) is a singly linked
   list used as the undo history, with its own destructor, copy constructor and
   copy assignment.
2. **Templates**: `LinkedStack<T>` is a class template; the game uses
   `LinkedStack<Move>`.
3. **Abstract class**: `Screen` (`src/ui/Screen.h`) has only pure virtual
   functions and a virtual destructor.
4. **Dynamic polymorphism with virtual functions**: `handleInput` and `draw` are
   overridden by each screen and called through the base pointer.
5. **ASCII graphics**: the board, menu and win screens are drawn as text with
   ncurses.
6. **Load and save game**: the save file stores the level index and the move
   history; loading replays the moves on a fresh copy of the level.
7. **Own game library**: the core game logic is built as `libcore.a` and linked
   into the executable.
