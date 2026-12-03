#pragma once
#include "Screen.h"
#include <string>
#include "core/Game.h"
#include "core/Position.h"

class PlayScreen : public Screen
{
private:
    Game& game;
    std::string message;
public:
    explicit PlayScreen(Game& game);

    Transition handleInput(int key) override;
    void draw() const override;
private:
    /// @brief return char given a position
    /// @param pos 
    /// @return char
    char posToChar(const Position& pos) const;
};

