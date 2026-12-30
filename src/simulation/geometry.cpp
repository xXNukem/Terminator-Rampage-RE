#include "geometry.h"
#include "dos_angles.h"

#include <vortex/core/geometry/grid_contact.h>
#include <vortex/core/geometry/neighborhood.h>
#include <vortex/world/walk_space.h>

#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace tr {
namespace {
constexpr int directions[][2] = {{1, 0}, {0, 1}, {-1, 0}, {0, -1}};
bool inside(const Level& map, int x, int y) {
    return x >= 0 && y >= 0 && x < map.width && y < map.height;
}

// The diagonal templates DS:A3B2 and DS:A4B2 have a four-cell corner
// footprint in the 16x16 DOS collision grid. Use the same axis for rays.
vortex::Segment diagonal(double x, double y, int type) {
    if (type == 0) return {{x, y}, {x + 1, y + 1}};
    return {{x + 1, y}, {x, y + 1}};
}

bool blocksAim(const Cell& c) {
    // The target and radar checks in GAME.RAW 2B5Fh and 445Dh
    // use a different band from the player's stepping rule.
    return c.baseZ < 64 && c.topZ > 48;
}

const Door* doorAt(const Game& game, int index) {
    const auto& doors = game.floor().doors;
    const auto it =
        std::lower_bound(doors.begin(), doors.end(), index, [](const Door& d, int n) { return d.index < n; });
    return it != doors.end() && it->index == index ? &*it : nullptr;
}

// 107D0h composites nine 16 x 16 masks into DS:5038h. For one
// destination we need only the bit at the candidate's subcell.
using Contact = vortex::GridContact<16, 8>;
bool actorBlocked(const Game& game, int x, int y, int& panelIndex) {
    const auto& map = game.level();
    if (x < 0 || y < 0 || !inside(map, x / Level::cellUnits, y / Level::cellUnits)) return true;
    const int cx = x / Level::cellUnits, cy = y / Level::cellUnits;
    return vortex::anyNeighbor(map.width, map.height, cx, cy, 1, true, [&](int i, int j) {
        // DS:A5FEh shifts each neighbouring mask by 13 samples, leaving
        // a three-sample overlap at each boundary, including the corners.
        const int u = Contact::sample(x) - 13 * (i - cx);
        const int v = Contact::sample(y) - 13 * (j - cy);
        if (u < 0 || u >= 16 || v < 0 || v >= 16) return false;
        const auto& cell = map.at(i, j);
        if (cell.diagonal >= 0) return std::abs(u - (cell.diagonal ? 15 - v : v)) <= 3;
        if (cell.door >= 0) {
            const int index = j * map.width + i;
            const auto* panel = doorAt(game, index);
            if (panel && panel->motion.travel()) return false;
            panelIndex = index;
            return true;
        }
        if (cell.cap >= 0) {
            const auto& p = game.state.player;
            const int eye =
                Level::eyeUnits + p.fallOffset + map.supportZ(map.at(int(p.pose.pos.x), int(p.pose.pos.y)));
            return cell.baseZ <= eye &&
                   (cell.topZ + Level::eyeUnits >= map.ceilingZ || cell.topZ - eye > Level::stepUnits);
        }
        if ((cell.map1 >> 8) == 0x80) {
            // DS:A2B2h is the small diamond for solid flats. Moving
            // actors have already been removed from MAP1 at 2538h.
            if (std::abs(2 * u - 15) + std::abs(2 * v - 15) > 8) return false;
            const auto& flat = map.flats.at(cell.map1 & 255);
            if (flat.item || !(flat.flags & 1)) return false;
            if (!flat.hp) return true;
            return std::any_of(game.floor().actors.begin(), game.floor().actors.end(), [&](const Actor& a) {
                return a.destructible() && int(a.pos.x) == i && int(a.pos.y) == j;
            });
        }
        return cell.wall >= 0;
    });
}

} // namespace

Point Game::moveActor(Point p, Point delta, bool opensDoors) {
    // 354Dh sets A1B1h for actors. 102CAh bypasses the player query.
    const auto units = [](double value) {
        return int(std::lround(value * Level::cellUnits));
    };
    // 10138h checks XY, X, Y, origin. Margins are already in the masks.
    const auto dest =
        Contact::resolveAxes(units(p.x), units(p.y), units(p.x + delta.x), units(p.y + delta.y), 0,
                             Contact::Priority::horizontal, [&](std::int64_t x, std::int64_t y) {
                                 int index = -1;
                                 if (!actorBlocked(*this, int(x), int(y), index)) return false;
                                 if (index < 0 || !opensDoors) return true;
                                 // 103A4h only opens on a B0 contact. 103D5h sets phase one
                                 // and accepts this very step before checking the other axis.
                                 for (auto& door : floor().doors) {
                                     if (door.index != index) continue;
                                     door.hold = cycleTicks;
                                     door.motion.aim(true);
                                     door.motion.advance(cycleTicks);
                                     sound(31 + level().cells[index].door);
                                     publishDoors();
                                     return false;
                                 }
                                 return true;
                             });
    return {double(dest.x) / Level::cellUnits, double(dest.y) / Level::cellUnits};
}

vortex::world::Pose geometry::doorPose(const Level& level, const Door& door, Point viewer, double zScale) {
    using vortex::world::Motion;
    const auto& cell = level.cells.at(door.index);
    if (cell.door < 0 || cell.door > 3) throw std::invalid_argument("Invalid door pose");
    const int x = door.index % level.width, y = door.index / level.width;
    const auto jamb = [&](int u, int v) {
        const auto& c = level.at(u, v);
        return c.wall >= 0 && c.door < 0;
    };
    // DOS uses the approaching side of the door tile (D82Fh, D85Dh,
    // DF95h), not its center. Both jambs matter in a blind alcove.
    const bool vertical = jamb(x, y - 1) && jamb(x, y + 1);
    const double u = x, v = y;
    vortex::world::Door panel;
    if (vertical)
        panel.frame = viewer.x < u + .5 ? vortex::Segment{{u, v + 1}, {u, v}}
                                        : vortex::Segment{{u + 1, v}, {u + 1, v + 1}};
    else
        panel.frame = viewer.y < v + .5 ? vortex::Segment{{u, v}, {u + 1, v}}
                                        : vortex::Segment{{u + 1, v + 1}, {u, v + 1}};
    panel.top = level.ceilingZ * zScale;
    constexpr Motion modes[] = {Motion::hinge, Motion::horizontal, Motion::vertical, Motion::splitHorizontal};
    panel.motion = modes[cell.door];
    // C7E7h..C8A1h move the source by eight of 64 texels per
    // phase, or four per split leaf. E034h gives the active hinge an
    // extra sixteenth of a half turn. Keep the final reveal at phase 7.
    panel.reverse = panel.motion == Motion::horizontal;
    const auto phase = 7. * door.motion.travel() / doorTicks;
    const double lead = panel.motion == Motion::hinge && phase > 0 ? 1. : 0.;
    return vortex::world::pose(panel, (phase + lead) / 8);
}

void Game::rebuild() {
    previous = state.player.pose;
    lampOrigin = dosPivot(previous);
    const auto& map = level();
    faces.clear();
    barriers.clear();
    for (int y = 0; y < map.height; ++y)
        for (int x = 0; x < map.width; ++x) {
            const auto& c = map.at(x, y);
            if (c.diagonal >= 0) {
                faces.push_back({diagonal(x, y, c.diagonal), c.wall});
                continue;
            }
            const bool box = c.cap >= 0;
            if (box ? !blocksAim(c) : c.wall < 0 || c.door >= 0) continue;
            const double u = x, v = y;
            const Point corners[] = {{u + 1, v}, {u + 1, v + 1}, {u, v + 1}, {u, v}};
            for (int i = 0; i < 4; ++i) {
                const int nx = x + directions[i][0], ny = y + directions[i][1];
                if (!inside(map, nx, ny)) continue;
                const auto& next = map.at(nx, ny);
                if (geometry::fullWall(next) || (box && blocksAim(next))) continue;
                faces.push_back(
                    {{corners[i], corners[(i + 1) % 4]}, box ? c.side : c.wall, c.transparent, box});
            }
        }
    for (const auto& f : faces)
        barriers.push_back(f.line);
    fixedFaces = faces.size();
    publishDoors();
}

void Game::publishDoors() {
    faces.resize(fixedFaces);
    barriers.resize(fixedFaces);
    for (const auto& door : floor().doors) {
        const auto& cell = level().cells[door.index];
        for (const auto& leaf : geometry::doorPose(level(), door, state.player.pose.pos)) {
            if (leaf.bottom >= Level::eyeUnits) continue;
            faces.push_back({leaf.line, cell.wall});
            barriers.push_back(leaf.line);
        }
    }
    ++revision;
}

bool Game::clear(int x, int y) const {
    if (!inside(level(), x, y)) return false;
    const auto& cell = level().at(x, y);
    if (cell.door < 0) return cell.wall < 0;
    const auto* d = doorAt(*this, y * level().width + x);
    return d && d->motion.open();
}

bool Game::visible(Point a, Point b) const {
    const auto& map = level();
    const Point ray{b.x - a.x, b.y - a.y};
    const auto crossed = [&](vortex::Segment s) {
        return vortex::raySegmentDistance(s.a, s.b, a, ray, 1.).has_value();
    };
    int last = -1;
    return vortex::traceGridCells(
        int(a.x * 8), int(a.y * 8), int(b.x * 8), int(b.y * 8), vortex::AxisSample::after, [&](int u, int v) {
            const int x = u / 8, y = v / 8;
            if (u < 0 || v < 0 || !inside(map, x, y)) return false;
            const int index = y * map.width + x;
            if (index == last) return true;
            last = index;
            const auto& cell = map.cells[index];
            if (cell.diagonal >= 0) return !crossed(diagonal(x, y, cell.diagonal));
            if (cell.cap >= 0) return !blocksAim(cell);
            if (cell.door < 0) return cell.wall < 0;
            const auto* d = doorAt(*this, index);
            if (!d) return false;
            for (const auto& leaf : geometry::doorPose(map, *d, state.player.pose.pos))
                if (leaf.bottom < Level::eyeUnits && crossed(leaf.line)) return false;
            return true;
        });
}

void Game::advanceHeight() {
    auto& player = state.player;
    const auto& map = level();
    const auto support = [&](Point p) {
        return map.supportZ(map.at(int(p.x), int(p.y)));
    };
    // Keep absolute height when stepping off a platform. DOS 106F8h..10781h
    // snaps rising supports, then subtracts the speed before doubling it
    // on odd gameplay cycles. The offset is measured above the new floor.
    player.fallOffset += support(previous.pos) - support(player.pose.pos);
    if (player.fallOffset > 0) {
        if (state.ticks % cycleTicks) return;
        player.fallOffset -= player.fallSpeed;
        if (player.fallOffset > 0) {
            if ((state.ticks / cycleTicks) & 1) player.fallSpeed = std::min(128, 2 * player.fallSpeed);
            return;
        }
    }
    player.fallOffset = 0;
    player.fallSpeed = 4;
}

Point Game::move(Point p, Point delta, double radius) {
    if (!delta.x && !delta.y) return p;
    const auto& map = level();
    const int x0 = int(p.x), y0 = int(p.y);
    const auto& start = map.at(x0, y0);
    local.clear();
    vortex::anyNeighbor(map.width + 2, map.height + 2, x0 + 1, y0 + 1, 1, true, [&](int u, int v) {
        int x = u - 1, y = v - 1;
        if (inside(map, x, y)) {
            const auto& cell = map.at(x, y);
            if (cell.diagonal >= 0) {
                local.push_back(diagonal(x, y, cell.diagonal));
                return false;
            }
            if (cell.door >= 0) {
                const auto* d = doorAt(*this, y * map.width + x);
                // 108E7h and the first-door BIOS trace admit movement
                // immediately. Sight and shots still test the moving leaf.
                if (d && d->motion.travel()) return false;
            } else if (map.canStep(start, cell))
                return false;
        }
        const double a = x, b = y;
        local.push_back({{a, b}, {a + 1, b}});
        local.push_back({{a + 1, b}, {a + 1, b + 1}});
        local.push_back({{a + 1, b + 1}, {a, b + 1}});
        local.push_back({{a, b + 1}, {a, b}});
        return false;
    });
    for (std::size_t i = 0; i < map.entities.size(); ++i) {
        const auto& prop = map.entities[i];
        if (prop.item || !(prop.flags & 1) || std::abs(prop.x - p.x) > 1 || std::abs(prop.y - p.y) > 1)
            continue;
        if (prop.hp > 0 && !floor().actors[i].destructible()) continue;
        const double x = prop.x, y = prop.y;
        local.push_back({{x - .2, y}, {x + .2, y}});
        local.push_back({{x, y - .2}, {x, y + .2}});
    }
    const auto next = vortex::slideCircle(local, p, delta, {radius, .0001, 4});
    for (const auto& a : floor().actors) {
        if (!a.hostile() || std::abs(a.pos.x - p.x) > 1 || std::abs(a.pos.y - p.y) > 1) continue;
        if (vortex::world::blocksPath(p, next, radius, {a.pos, .1875, 0, 1})) return p;
    }
    return next;
}
}
