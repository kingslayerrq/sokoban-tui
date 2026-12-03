#pragma once

enum class Transition {
    Stay,
    ToMenu,
    ToPlay, 
    ToWin, 
    Quit
};

class Screen
{
public:
    virtual Transition handleInput(int key) = 0;
    virtual void draw() const = 0;
    virtual ~Screen() = default;
};
