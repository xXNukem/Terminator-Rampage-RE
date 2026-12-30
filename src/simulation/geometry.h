#pragma once

#include "simulation/game.h"

#include <vortex/world/mechanism.h>

namespace tr {
namespace geometry {
// Return a pose in tile XY. Vertical units are DOS units times zScale.
// Door materials and contacts share orientation, hinge and leaf travel.
vortex::world::Pose doorPose(const Level&, const Door&, Point viewer, double zScale = 1);
// The target and radar checks in GAME.RAW 2B5Fh and 445Dh
// use a different band from the player's stepping rule.
inline bool blocksAim(int base, int top) { return base < 64 && top > 48; }
inline bool blocksAim(const Cell& cell) { return blocksAim(cell.baseZ, cell.topZ); }

inline bool fullWall(const Cell& c) {
    return c.wall >= 0 && c.cap < 0 && c.door < 0 && c.diagonal < 0 && !c.transparent;
}
} // namespace geometry
} // namespace tr
