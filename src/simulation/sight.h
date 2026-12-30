#pragma once
#include "simulation/game.h"

namespace tr {
bool actorSight(const Game&, Point from, Point to);
bool blocksShot(const Game&, int x, int y);
} // namespace tr
