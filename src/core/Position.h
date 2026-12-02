#pragma once
#include <iostream>

enum class Direction
{
    Up,
    Down,
    Left,
    Right,
    None
};

class Position
{
private:
    int row;
    int col;

public:
    Position() : row(0), col(0) {};
    Position(int r, int c) : row(r), col(c) {};

    int getRow() const
    {
        return row;
    };
    int getCol() const
    {
        return col;
    };
    Position &operator+=(const Position &rhs);
    Position &operator-=(const Position &rhs);
};
Position operator+(const Position &lhs, const Position &rhs);
bool operator==(const Position &lhs, const Position &rhs);
bool operator!=(const Position &lhs, const Position &rhs);
std::ostream &operator<<(std::ostream &os, const Position &pos);
Position toDelta(Direction dir);