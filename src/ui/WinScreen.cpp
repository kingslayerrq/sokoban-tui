#include <ncurses.h>
#include <algorithm> // std::max
#include <cstdio>    // std::snprintf
#include <cstring>   // std::strlen
#include "WinScreen.h"

WinScreen::WinScreen(Game& game) : game(game) {}

Transition WinScreen::handleInput(int key) {
    switch (key) {
        case KEY_ENTER:
        case '\n':
        case '\r':
            if (game.nextLevel()) {
                // updates to new level
                // !! save
                game.save(Game::SavePath);
                return Transition::ToPlay;
            }
            Game::deleteSave(Game::SavePath);
            return Transition::ToMenu;
        case 'q':
        case 'Q':
            if (game.nextLevel()) {
                game.save(Game::SavePath);
            }
            else {
                Game::deleteSave(Game::SavePath);
            }
            return Transition::ToMenu;
        default:
            return Transition::Stay;
    }
}


void WinScreen::draw() const {
    bool hasNext = game.hasNextLevel();

    // Title
    const char* title = hasNext ? "Level Complete!" : "You Completed All Levels!";
    int centerRow = LINES / 2;
    int titleX = std::max(0, (COLS - static_cast<int>(std::strlen(title))) / 2);

    attron(A_BOLD);
    mvprintw(centerRow - 2, titleX, "%s", title);
    attroff(A_BOLD);

    // Move count (two rows below title)
    char movesBuf[32];
    std::snprintf(movesBuf, sizeof(movesBuf), "Moves: %d", game.moveCount());
    int movesX = std::max(0, (COLS - static_cast<int>(std::strlen(movesBuf))) / 2);
    mvprintw(centerRow, movesX, "%s", movesBuf);

    // Hint
    const char* prompt = hasNext
        ? "Press Enter for next level or Q for menu"
        : "Press Enter or Q to return to menu";
    int promptX = std::max(0, (COLS - static_cast<int>(std::strlen(prompt))) / 2);
    mvprintw(centerRow + 2, promptX, "%s", prompt);
}
