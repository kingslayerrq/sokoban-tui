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

/// @brief char to Direction
/// @param c 
/// @return Direction
constexpr Direction toDirection(char c) {
    switch (c) {
        case 'u': case 'U':
            return Direction::Up;
        case 'd': case 'D':
            return Direction::Down;
        case 'l': case 'L':
            return Direction::Left;
        case 'r': case 'R':
            return Direction::Right;
        default:
            return Direction::None;
    }
}

/// @brief Direction to char
/// @param dir 
/// @return char
constexpr char toChar(Direction dir) {
    switch (dir) {
        case Direction::Up:
            return 'u';
        case Direction::Down:
            return 'd';
        case Direction::Left:
            return 'l';
        case Direction::Right:
            return 'r';
        default:
            return ' ';
    }
}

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