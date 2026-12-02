#include <cassert>
#include "Position.h"

Position& Position::operator+=(const Position& rhs) {
    this->col += rhs.col;
    this->row += rhs.row;
    return *this;
}

Position& Position::operator-=(const Position& rhs) {
    this->col -= rhs.col;
    this->row -= rhs.row;
    return *this;
}

Position operator+(const Position& lhs, const Position& rhs) {
    return Position(lhs.getRow() + rhs.getRow(), lhs.getCol() + rhs.getCol());
}

bool operator==(const Position& lhs, const Position& rhs) {
    return lhs.getCol() == rhs.getCol() && lhs.getRow() == rhs.getRow();
}

bool operator!=(const Position& lhs, const Position& rhs) {
    return !(lhs == rhs);
}

std::ostream& operator<<(std::ostream& os, const Position& pos) {
    os << "(" << pos.getRow() << ", " << pos.getCol() << ")";
    return os;
}

Position toDelta(Direction dir) {
    switch (dir)
    {
    case Direction::Up:
        return Position(-1, 0);
    case Direction::Down:
        return Position(1, 0);
    case Direction::Left:
        return Position(0, -1);
    case Direction::Right:
        return Position(0, 1);
    case Direction::None:
        return Position(0, 0);
    }
    assert(false);
    return Position();
}