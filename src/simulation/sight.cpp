#include "simulation/sight.h"
#include "simulation/geometry.h"
#include <vortex/core/geometry/grid_contact.h>
#include <algorithm>
#include <cmath>

namespace tr {
// 2AFAh is shared by the perception ray and by the miss effect at 4BA0h.
bool blocksShot(const Game& game, int x, int y) {
    const auto& map = game.level();
    if (x < 0 || y < 0 || x >= map.width || y >= map.height) return true;
    const auto& cell = map.at(x, y);
    if (cell.cap >= 0) return geometry::blocksAim(cell);
    if (cell.door >= 0) {
        // 2B41h tests the opening bits before passing the Bx byte
        // through 1094Fh. Phases 1..3 reuse the scaled box heights.
        const int index = y * map.width + x;
        const auto* door = game.floor().doorAt(index);
        if (!door) return true;
        const auto phase = int(door->motion.travel()) / cycleTicks;
        if (phase == 0 || phase >= 4) return phase == 0;
        const int high = 0xb0 | (2 * phase);
        const int base = map.boxBase(high);
        return geometry::blocksAim(base, base + map.boxHeight(high));
    }
    // 2B2Fh overwrites AL with the flat slot. 2B41h then compares it
    // with the door nibble, so that slot blocks with 80h in the high
    // byte even if flag 1 is clear. Only occupants still in MAP1 count.
    constexpr int doorNibble = 0xb;
    if ((cell.map1 >> 8) == 0x80) {
        const int slot = cell.map1 & 255;
        const auto& flat = map.flats.at(slot);
        if ((flat.flags & 1 || slot == doorNibble) && (flat.item < 12 || flat.item > 18)) {
            if (!flat.hp && !flat.item) return true;
            for (const auto& a : game.floor().actors)
                if (a.item == flat.item && !a.gone && a.pose != 3 && int(a.pos.x) == x && int(a.pos.y) == y)
                    return true;
        }
    }
    for (const auto& drop : game.floor().loot)
        if (drop.flat == doorNibble && drop.index == y * map.width + x) return true;
    return !game.clear(x, y);
}

// 2A0Fh visits whole map cells, always in order of increasing Y.
// The first minor-axis crossing is at one full unit, before the next
// major step. Phase the Vortex line so its midpoint bias cancels.
bool actorSight(const Game& game, Point from, Point to) {
    if (int(from.y) >= int(to.y)) std::swap(from, to);
    const int dx = int(to.x) - int(from.x), dy = int(to.y) - int(from.y);
    const bool vertical = dy > std::abs(dx);
    const int major = std::max(std::abs(dx), dy);
    const int minor = std::min(std::abs(dx), dy);
    if (!major) return true;
    if (major > 15) return false; // 2B83h rejects before visiting the initial cell.
    int phase = 0, residue = major / 2;
    for (int i = 1; i < major && residue; ++i) {
        const int candidate = (i * minor + major / 2) % major;
        if (candidate < residue) {
            phase = i;
            residue = candidate;
        }
    }
    const int start = (phase * minor + major / 2) / major;
    const auto& map = game.level();
    return vortex::traceGridCells(0, 0, 2 * major, 2 * minor, vortex::AxisSample::after, [&](int u, int v) {
        u -= phase + 1;
        v -= start;
        if (u < 0 || u > major) return true;
        const int x = int(from.x) + (dx < 0 ? -1 : 1) * (vertical ? v : u);
        const int y = int(from.y) + (vertical ? u : v);
        if (x < 0 || y < 0 || x >= map.width || y >= map.height) return false;
        const auto& cell = map.at(x, y);
        if (!u && !v && (cell.diagonal >= 0 || (cell.map1 >> 12) == 8)) return true;
        return !blocksShot(game, x, y);
    });
}
}
