#!/usr/bin/env bash
# Plays the game through a pseudo-terminal, so it also runs in CI where there
# is no real terminal: New Game, a few moves, undo, restart, save and return
# to the menu, then Quit.
#
# Fails if the game exits with an error (including a sanitizer report), does
# not quit within the time limit, or leaves no save file behind.
#
# Linux only: uses util-linux `script`. Run from the repository root after
# `make` (ideally `make SANITIZE=1`).

set -euo pipefail

GAME=${1:-./bin/sokoban}
LOG=smoke-test.log

# xterm sends these for the arrow keys once ncurses enables keypad mode.
UP=$'\033OA'
DOWN=$'\033OB'
RIGHT=$'\033OC'
LEFT=$'\033OD'

export TERM=xterm
rm -f gamesave.txt "$LOG"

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

status=0
send_keys | timeout 30 script -qec "$GAME" /dev/null > "$LOG" 2>&1 || status=$?

if [ "$status" -ne 0 ]; then
  echo "FAIL: game exited with status $status (124 means it never quit)"
  echo "----- terminal output -----"
  cat -v "$LOG"
  exit 1
fi

if [ ! -f gamesave.txt ]; then
  echo "FAIL: quitting to the menu did not write gamesave.txt"
  exit 1
fi

if [ "$(head -n 1 gamesave.txt | tr -d '\r')" != "0" ]; then
  echo "FAIL: expected the save to be on level index 0, got:"
  cat gamesave.txt
  exit 1
fi

echo "PASS: played, saved and quit cleanly"
echo "----- gamesave.txt -----"
cat gamesave.txt
rm -f gamesave.txt "$LOG"
