#include "simulation/sight.h"
#include <algorithm>
#include <cmath>

namespace tr {
namespace {
// The 8x8 visibility mask is stored in two 32-bit words in TRSV.
constexpr std::uint32_t slotMask(unsigned slot) {
    return std::uint32_t{1} << (slot % 32);
}

// 2944h samples an 8x8 window around the player in two-cell steps.
// Cache the 64 one-bit answers, including failed samples. A door can
// change immediate sight without invalidating the destination list.
void prepare(Game& game, Point player) {
    auto& grid = game.state.pursuit;
    const auto& map = game.level();
    const int firstX = int(player.x) - 8, firstY = int(player.y) - 8;
    // 29A6h zeroes the clipped Y origin. 29CBh leaves AX equal to
    // the number of skipped columns. DI is adjusted once, then the
    // shortened rows are packed consecutively. 35FEh still reads
    // eight columns at a time from the original, unclipped origin.
    const int skipY = std::max(0, -firstY / 2);
    const int skipX = std::max(0, -firstX / 2);
    const int originX = firstX < 0 ? skipX : firstX;
    const int originY = std::max(0, firstY);
    unsigned slot = unsigned(skipY) * 8 + unsigned(skipX);
    for (int row = 0; row < 8 - skipY; ++row)
        for (int col = 0; col < 8 - skipX; ++col, ++slot) {
            const int x = originX + col * 2, y = originY + row * 2;
            if (x >= map.width || y >= map.height) continue;
            if (actorSight(game, {x + .5, y + .5}, player))
                (slot < 32 ? grid.low : grid.high) |= slotMask(slot);
        }
}

} // namespace

void Game::updatePursuit(Point player) {
    auto& grid = state.pursuit;
    const int x = int(player.x), y = int(player.y);
    const auto& map = level();
    // 2944h observes bit 0800h of the tracked door. Without the DOS
    // rendering callback, track the nearest door in the search window.
    int index = -1, nearest = 0;
    bool wide = false;
    for (const auto& door : floor().doors) {
        const int dx = door.index % map.width - x, dy = door.index / map.width - y;
        if (std::abs(dx) > 8 || std::abs(dy) > 8) continue;
        const int distance = dx * dx + dy * dy;
        if (index >= 0 && distance >= nearest) continue;
        index = door.index;
        nearest = distance;
        wide = door.motion.travel() >= 4 * cycleTicks;
    }
    if (grid.floor == state.number && grid.x == x && grid.y == y && grid.door == index && grid.wide == wide)
        return;
    grid = {state.number, x, y, index, wide};
    prepare(*this, player);
}

Point Game::destination(Point from, Point player, bool seen, bool evade) {
    const auto& grid = state.pursuit;
    // 35FEh retains the last two improving choices. A visible player
    // supplies the initial fallback. The metric here uses whole cells.
    Point best{}, previous{};
    if (seen && !evade) best = {int(player.x) + .5, int(player.y) + .5};
    int distance = 65535;
    for (int i = 0; i < 64; ++i) {
        if (!((i < 32 ? grid.low : grid.high) & slotMask(i))) continue;
        const int row = i / 8;
        const Point candidate{grid.x - 8 + 2 * (i % 8) + .5, grid.y - 8 + 2 * row + .5};
        if (candidate.x < 0 || candidate.y < 0) continue;
        const int dx = std::abs(int(from.x) - int(candidate.x));
        const int dy = std::abs(int(from.y) - int(candidate.y));
        const int d = std::max(dx, dy) + std::min(dx, dy) / 4;
        // A cell already occupied by the pursuer cannot advance a chase.
        if (modern && !evade && !d) continue;
        if ((evade ? d < 2 : d > distance) || !actorSight(*this, from, candidate)) continue;
        // 36D5h lets a Skimmer escape to a visible cell after shooting.
        if (evade && best.x && !random(2)) continue;
        distance = d;
        previous = best;
        best = candidate;
    }
    if (!evade && previous.x && random(4)) return previous;
    return best;
}
} // namespace tr
