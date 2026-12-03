#pragma once
#include <string>
#include <iterator>
// lightweight readonly
#include <string_view>
#include "Screen.h"
#include "core/Game.h"

enum class MenuOptions
{
    NewGame = 0,
    Continue = 1,
    Quit = 2,
    Count
};

class MenuScreen : public Screen
{
private:
    static constexpr std::string_view MenuOptionStrV[] = {"New Game", "Continue", "Quit"};
    // !! checks at compile time to ensure 1:1 enum:display_string
    static_assert(std::size(MenuOptionStrV) == static_cast<std::size_t>(MenuOptions::Count),
                  "Every MenuOptions value needs a label in MenuOptionStrV");
    Game &game;
    int highlightedOptIdx;
    std::string message;

public:
    explicit MenuScreen(Game &game);

    Transition handleInput(int key) override;
    void draw() const override;
};
