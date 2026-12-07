#!/usr/bin/env bash
# Plays the game through a pseudo-terminal, so it also runs in CI where there
# is no real terminal: New Game, a few moves, undo, restart, save and return
# to the menu, then Quit.
#
# The game is played twice, both times started from an unrelated directory, so
# it has to find levels/ from its own location:
#   1. repository layout: build/sokoban with levels/ one folder up
#   2. release-zip layout: sokoban and levels/ side by side, with blank lines
#      appended to a level file, which the loader has to accept
#
# Fails if the game exits with an error (including a sanitizer report), does
# not quit within the time limit, or leaves no save file in the per-user data
# folder (redirected to a temporary directory through XDG_DATA_HOME).
#
# Linux only: uses util-linux `script`. Run from the repository root after
# building (ideally with -DSANITIZE=ON). The argument is the game to play,
# build/sokoban if left out; it must sit one folder below the repository root.

set -euo pipefail

GAME=$(realpath "${1:-./build/sokoban}")
LEVELS=$(realpath levels)

WORK=$(mktemp -d)
trap 'rm -rf "$WORK"' EXIT

# xterm sends these for the arrow keys once ncurses enables keypad mode.
UP=$'\033OA'
DOWN=$'\033OB'
RIGHT=$'\033OC'
LEFT=$'\033OD'

export TERM=xterm
export XDG_DATA_HOME="$WORK/data"
SAVE="$XDG_DATA_HOME/sokoban-tui/gamesave.txt"
LOG="$WORK/smoke-test.log"

send_keys() {
  sleep 1                       # let ncurses take over the terminal first
  printf '\n'                   # menu: New Game
  sleep 0.3
  printf '%s' "$RIGHT" "$UP" u  # two moves, undo one
  printf 'r'                    # restart the level
  printf '%s' "$LEFT"           # one move, so the save has history
  printf 'q'                    # save and return to the menu
  sleep 0.3
  printf '%s' "$DOWN" "$DOWN"   # menu: New Game -> Continue -> Quit
  printf '\n'
  sleep 1
}

# play <label> <path to game>
play() {
  local label=$1 game=$2 status=0
  rm -f "$SAVE" "$LOG"

  send_keys | timeout 30 script -qec "$(printf '%q' "$game")" /dev/null > "$LOG" 2>&1 || status=$?

  if [ "$status" -ne 0 ]; then
    echo "FAIL ($label): game exited with status $status (124 means it never quit)"
    echo "----- terminal output -----"
    cat -v "$LOG"
    exit 1
  fi

  if [ ! -f "$SAVE" ]; then
    echo "FAIL ($label): quitting to the menu did not write $SAVE"
    exit 1
  fi

  if [ "$(head -n 1 "$SAVE" | tr -d '\r')" != "0" ]; then
    echo "FAIL ($label): expected the save to be on level index 0, got:"
    cat "$SAVE"
    exit 1
  fi

  echo "PASS ($label): played, saved and quit cleanly"
  echo "----- gamesave.txt -----"
  cat "$SAVE"
}

# Release-zip layout, with trailing blank lines on the first level.
mkdir "$WORK/zip"
cp "$GAME" "$WORK/zip/sokoban"
cp -r "$LEVELS" "$WORK/zip/levels"
printf '\n\n' >> "$WORK/zip/levels/level0.txt"

# Not the repository root: nothing here is called levels/.
mkdir "$WORK/elsewhere"
cd "$WORK/elsewhere"

play "repository layout" "$GAME"
play "release-zip layout" "$WORK/zip/sokoban"
