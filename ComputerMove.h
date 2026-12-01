#ifndef COMPUTER_MOVE_H
#define COMPUTER_MOVE_H

#include "Validate.h"
#include <random>

namespace chess {

// Throws if the level is invalid or the side has no legal moves.
LegalMove chooseComputerMove(const Validate &validate, bool white, int level,
                             std::mt19937 &random);

}

#endif
