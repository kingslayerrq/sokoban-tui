#pragma once
#include "Screen.h"
#include "core/Game.h"

class WinScreen : public Screen
{
private:
    Game& game;
public:
    explicit WinScreen(Game& game);

    Transition handleInput(int key) override;
    void draw() const override;
};

