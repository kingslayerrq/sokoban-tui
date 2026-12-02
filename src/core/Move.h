#pragma once
#include <ostream>
#include "Position.h"

struct Move {
    Direction direction {Direction::None};
    bool boxPushed {false};
};

inline std::ostream& operator<<(std::ostream& os, const Move& move) {
    os << toChar(move.direction);
    return os;
}