#ifndef MOVEMENT_STEP_H
#define MOVEMENT_STEP_H

#include "Position.h"
#include <cmath>

Position getNextMovementPosition(const Position& currentPosition, const Position& targetPosition);


#endif