#include "ui/radar.h"
#include "simulation/geometry.h"
#include "simulation/dos_angles.h"
#include <vortex/core/graphics/grid_map.h>
#include <vortex/core/graphics/pixel_canvas.h>
#include <algorithm>
#include <cmath>
#include <optional>
#include <stdexcept>

namespace tr {
// One retained Vortex map for the 32-cell radar and one for the full floor.
void Radar::update(SDL_Renderer* renderer, const Game& game, const Palette& palette, bool large) {
    const auto& level = game.level();
    const auto& floor = game.floor();
    const auto pose = game.state.player.pose;
    // The DOS map advances X to the left and Y down. The first radar
    // covers world X 31..0 and Y 12..43 with the player at (16,28).
    // The DOS radar remains centered at the edge, with wall-colored padding.
    const int pad = large ? 0 : 16;
    const auto origin = large ? pose.pos : dosPivot(pose);
    const vortex::MapCell focus{level.width - 1 - int(origin.x) + pad, int(origin.y) + pad};
    // 44B8h adds 16/512 turn before
    // indexing DS:0E9Eh. A nearest-octant rotation is 16 units early.
    constexpr int markers[][2] = {{0, 2}, {-2, 2}, {-2, 0}, {-2, -2}, {0, -2}, {2, -2}, {2, 0}, {2, 2}};
    const auto& marker = markers[((dosDirection(pose.angle) + 16) & 511) >> 6];
    const int dx = large ? -int(std::lround(6 * std::cos(pose.angle))) : marker[0];
    const int dy = large ? int(std::lround(6 * std::sin(pose.angle))) : marker[1];
    const std::array<int, 6> signature{level.number, focus[0], focus[1], dx, dy, int(floor.card)};
    // Two loaded sessions can have the same local geometry revision.
    // Never reuse the previous save's door colours across that boundary.
    const auto phase = [](const Door& d) {
        return d.motion.open() ? 2 : int(d.motion.travel() != 0);
    };
    if (texture && prior == signature && geometry == game.revision && seen == floor.seen &&
        std::equal(doors.begin(), doors.end(), floor.doors.begin(), floor.doors.end(),
                   [&](auto previous, const Door& d) { return previous == phase(d); }))
        return;

    const vortex::MapCell extent{level.width + 2 * pad, level.height + 2 * pad};
    const auto visible = large ? extent : vortex::MapCell{32, 32};
    const int border = large ? 0 : 1;
    const vortex::IndexedRect box{0, 0, visible[0] * 2 + border * 2, visible[1] * 2 + border * 2};
    const vortex::GridMap map(extent, visible, {visible[0] / 2 - 1, visible[1] / 2}, 2, false);
    const vortex::GridMapLayers style{{0, box}, {1, box}, {2, box}, 3, 255, 14};
    const auto tile = [&](int x, int y) -> vortex::MapTile {
        x = level.width - 1 - x + pad;
        y -= pad;
        if (x < 0 || y < 0 || x >= level.width || y >= level.height) return {70};
        if (large && !floor.seen.at(y * level.width + x)) return {0};
        const auto& cell = level.at(x, y);
        if (cell.exit < 0) return {27};
        if (cell.exit > 0) return {248};
        if (!large) {
            // 43E2h..4489h. The radar reads the door phase nibble
            // directly. One disguised lift-side door stays wall colour.
            if (cell.door >= 0) {
                const auto* door = floor.doorAt(y * level.width + x);
                if (door && door->motion.travel()) return {0};
                if (level.number == 21 && 2 * x + 256 * y == 0x5c20) return {70};
            }
            if (cell.cap >= 0) return {std::uint8_t(geometry::blocksAim(cell) ? 70 : 0)};
        }
        if (cell.door >= 0) return {std::uint8_t(large && game.clear(x, y) ? 3 : 64)};
        return {std::uint8_t(cell.wall < 0 ? 0 : 70)};
    };
    const auto labels = [&](vortex::IndexedCanvas canvas, const auto& project) {
        if (const auto p = project(focus)) {
            if (large)
                canvas.stroke({p->x, p->y}, {p->x + dx, p->y + dy}, 6);
            else
                canvas.fill(p->x + dx, p->y + dy, 2, 2, 6);
        }
    };
    map.compose(
        layers, style, {border, border}, focus, {}, ++generation,
        std::array<std::optional<vortex::MapCell>, 0>{},
        [=](vortex::IndexedCanvas panel) { panel.fill(0, 0, box.width, box.height, 65); }, tile,
        [](auto, auto, auto) {}, labels);
    const auto& pixels = layers.publish(box.width, box.height, palette);
    if (!vortex::presentation::upload(texture, renderer, box.width, box.height, pixels))
        throw std::runtime_error(SDL_GetError());
    prior = signature;
    geometry = game.revision;
    seen = floor.seen;
    doors.resize(floor.doors.size());
    std::transform(floor.doors.begin(), floor.doors.end(), doors.begin(), phase);
}
} // namespace tr
