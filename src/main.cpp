#include <iostream>
#include <cstdlib>
#include <ncurses.h>
#include "core/Game.h"
#include "ui/Screen.h"
#include "ui/MenuScreen.h"
#include "ui/PlayScreen.h"
#include "ui/WinScreen.h"

Screen* nextScreen(Transition t, Game& game) {
    switch (t) {
        case Transition::ToPlay:
            return new PlayScreen(game);
        case Transition::ToMenu:
            return new MenuScreen(game);
        case Transition::ToWin:
            return new WinScreen(game);
        case Transition::Stay:
        case Transition::Quit:
            return nullptr;
    }
    return nullptr;
}

int main() {
    Game game;
    bool loadedLvl0 = game.loadLevel(0);
    if (!loadedLvl0){
        std::cerr << "Game Init failed \n";
        return EXIT_FAILURE;
    }
    
    // start ncurse
    initscr();
    // removes line buffering
    cbreak();
    noecho();
    // enables arrowkeys,etc
    keypad(stdscr, true);
    // hides cursor
    curs_set(0);

    Screen* current = new MenuScreen(game);
    while (true) {
        erase();
        current->draw();
        refresh();

        // blocks until a key is pressed
        int inputKey = getch();
        Transition t = current->handleInput(inputKey);
        if (t == Transition::Quit) {
            break;
        }
        Screen* next = nextScreen(t, game);
        if (next != nullptr) {
            delete current;
            current = next;
        }
    }

    delete current;
    endwin();
    return EXIT_SUCCESS;
}