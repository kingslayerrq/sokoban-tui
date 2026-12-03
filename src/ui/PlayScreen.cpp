#include <ncurses.h>
#include <algorithm> // std::max
#include <cstdio>    // std::snprintf
#include <cstring>   // std::strlen
#include "PlayScreen.h"
#include "core/Level.h"

PlayScreen::PlayScreen(Game& game) : game(game) {}

Transition PlayScreen::handleInput(int key) {
    // update message
    message.clear();

    switch (key) {
        case KEY_UP:
            game.move(Direction::Up);
            break;
        case KEY_DOWN:
            game.move(Direction::Down);
            break;
        case KEY_LEFT:
            game.move(Direction::Left);
            break;
        case KEY_RIGHT:
            game.move(Direction::Right);
            break;
        case 'u':
        case 'U': 
            if (!game.undo()) {
                message = "Nothing to undo.";
            }
            break;
        case 'r':
        case 'R':
            game.restart();
            break;
        case 's':
        case 'S': {
            bool isSaved = game.save(Game::SavePath);
            if (isSaved)
                message = "Game saved.";
            else
                message = "Game save failed.";
            break;
        }
        case 'q':
        case 'Q': {
            game.save(Game::SavePath);
            return Transition::ToMenu;
        }
        default:
            break;
    }

    if (game.isWon()) {
        return Transition::ToWin;
    }

    return Transition::Stay;
}

char PlayScreen::posToChar(const Position& pos) const {
    const Level& level = game.getLevel();
    bool isPlayer = false;
    bool isBox = false;
    if (level.getPlayerPos() == pos) isPlayer = true;
    if (level.hasBoxAt(pos)) isBox = true;
    Tile tile = level.getTileAt(pos);
    if (isPlayer) {
        if (tile == Tile::Goal) {
            return 'P';
        }
        return 'p';
    }
    else if (isBox) {
        if (tile == Tile::Goal) {
            return '*';
        }
        return 'b';
    }
    else {
        if (tile == Tile::Goal) {
            return 'G';
        }
        else if (tile == Tile::Floor)
        {
            return ' ';
        }
        else {
            return '#';
        }
    }
}

void PlayScreen::draw() const {
    const Level& level = game.getLevel();

    // 1. Header on row 0
    attron(A_BOLD);
    mvprintw(0, 1, "SOKOBAN");

    char levelBuf[32];
    std::snprintf(levelBuf, sizeof(levelBuf), "Level %d", game.getLevelIdx() + 1);
    int levelX = std::max(0, (COLS - static_cast<int>(std::strlen(levelBuf))) / 2);
    mvprintw(0, levelX, "%s", levelBuf);

    char movesBuf[32];
    std::snprintf(movesBuf, sizeof(movesBuf), "Moves: %d", game.moveCount());
    int movesX = std::max(0, COLS - static_cast<int>(std::strlen(movesBuf)) - 1);
    mvprintw(0, movesX, "%s", movesBuf);
    attroff(A_BOLD);

    // 2. Board origin
    const int originRow = 2;
    const int originCol = std::max(0, (COLS - level.getCols()) / 2);

    // 3. Draw board
    for (int r = 0; r < level.getRows(); ++r) {
        for (int c = 0; c < level.getCols(); ++c) {
            Position pos{r, c};
            mvaddch(originRow + r, originCol + c, posToChar(pos));
        }
    }

    // 4. Hint line
    const int hintRow = originRow + level.getRows() + 1;
    const char* hints = "Arrows: move   U: undo   R: restart   S: save   Q: menu";
    int hintX = std::max(0, (COLS - static_cast<int>(std::strlen(hints))) / 2);
    mvprintw(hintRow, hintX, "%s", hints);

    // 5. Message line
    const int msgRow = hintRow + 1;
    if (!message.empty()) {
        int msgX = std::max(0, (COLS - static_cast<int>(message.size())) / 2);
        mvprintw(msgRow, msgX, "%s", message.c_str());
    }
}
