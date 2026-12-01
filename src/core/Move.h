#pragma once
#include "Position.h"

struct Move {
    Direction direction {Direction::None};
    bool boxPushed {false};
};