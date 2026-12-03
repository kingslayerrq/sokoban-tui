#include <ncurses.h>
#include <algorithm>
#include <cassert>
#include "MenuScreen.h"

MenuScreen::MenuScreen(Game &game) : game(game), highlightedOptIdx(0) {}

Transition MenuScreen::handleInput(int key)
{
    // update message
    message.clear();

    int optCount = static_cast<int>(MenuOptions::Count);
    MenuOptions opt = static_cast<MenuOptions>(highlightedOptIdx);
    if (key == KEY_UP)
    {
        /**
         * !! in C++ -1 % 3 is −1, not 2.
         * !! So add the count first, then subtract 1,
         * !! then take the remainder: (0 + 3 − 1) % 3 = 2.
         */
        highlightedOptIdx = (highlightedOptIdx + optCount - 1) % optCount;
    }
    else if (key == KEY_DOWN)
    {
        highlightedOptIdx = (highlightedOptIdx + 1) % optCount;
    }
    else if (key == KEY_ENTER || key == '\n' || key == '\r')
    {
        switch (opt)
        {
        case MenuOptions::NewGame:
        {
            bool loadedGame = game.loadLevel(0);
            if (loadedGame)
                return Transition::ToPlay;
            message = "New Game failed to start";
            return Transition::Stay;
        }
        case MenuOptions::Continue:
        {
            bool saveAvailable = game.hasSave();
            if (saveAvailable)
            {
                bool loadedGame = game.load(Game::SavePath);
                if (loadedGame)
                    return Transition::ToPlay;
                message = "Game Save corrupted";
            }
            else
            {
                message = "No Save File found";
            }
            return Transition::Stay;
        }
        case MenuOptions::Quit:
        {
            return Transition::Quit;
        }
        default:
            break;
        }
    }
    return Transition::Stay;
}

void MenuScreen::draw() const
{
    int optCount = static_cast<int>(MenuOptions::Count);
    int totalHeight = optCount + (message.empty() ? 2 : 4);
    int startRow = std::max(0, (LINES - totalHeight) / 2);

    // Title
    int titleX = std::max(0, (COLS - static_cast<int>(Game::GameTitle.size())) / 2);
    attron(A_BOLD);
    mvprintw(startRow, titleX, "%s", Game::GameTitle.c_str());
    attroff(A_BOLD);

    for (int i = 0; i < optCount; ++i)
    {
        int row = startRow + 2 + i;

        // extract length and pointer from string_view
        int len = static_cast<int>(MenuOptionStrV[i].size());
        const char *str = MenuOptionStrV[i].data();
        int col = std::max(0, (COLS - len) / 2);

        if (i == highlightedOptIdx)
        {
            attron(A_REVERSE);
            mvprintw(row, col, "%.*s", len, str);
            attroff(A_REVERSE);
        }
        else
        {
            mvprintw(row, col, "%.*s", len, str);
        }
    }

    // Message
    if (!message.empty())
    {
        int msgRow = startRow + 2 + optCount + 1;
        int msgX = std::max(0, (COLS - static_cast<int>(message.size())) / 2);
        mvprintw(msgRow, msgX, "%s", message.c_str());
    }
}
