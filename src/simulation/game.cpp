#include "simulation/game.h"
#include "simulation/notices.h"
#include "simulation/dos_angles.h"
#include "simulation/random.h"
#include <vortex/core/geometry/grid_contact.h>
#include <vortex/core/math/constants.h>
#include <vortex/core/geometry/neighborhood.h>

#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace tr {
namespace {
// DOS 10A40h rounds yaw toward the nearest cardinal, starting with +Y.
constexpr int directions[][2] = {{0, 1}, {1, 0}, {0, -1}, {-1, 0}};
constexpr double playerRadius = 40. / Level::cellUnits;
int elevator(const Level& map, const Pose& pose, bool requireContact) {
    const auto& d = directions[((dosDirection(pose.angle) + 64) & 511) >> 7];
    const int x = int(pose.pos.x) + d[0], y = int(pose.pos.y) + d[1];
    if (x < 0 || y < 0 || x >= map.width || y >= map.height || !map.at(x, y).exit) return -1;
    const double gap = d[0] * (x + .5 - pose.pos.x) + d[1] * (y + .5 - pose.pos.y) - .5;
    return requireContact && gap > playerRadius + .0002 ? -1 : y * map.width + x;
}
Actor spawn(const Placement& e) {
    Actor actor{{e.x, e.y}, e.item, e.hp};
    if (e.item >= 12 && e.item <= 18) {
        actor.hp = enemies.at(e.item - 12).hp;
        // Initial DOS heading is zero for flyers and 118h on the ground.
        actor.angle = (128 - (e.item < 14 ? 0 : 280)) * vortex::math::pi / 256.;
    }
    return actor;
}

bool visited(const Floor& floor) {
    return std::any_of(floor.seen.begin(), floor.seen.end(), [](auto cell) { return cell != 0; });
}

// F8A5h loads MAP1 anew. 3C37h / 3C75h carry one death bit per enemy,
// not its position, damage or timers. Keep the port's exploration history.
void revisit(const Level& map, Floor& floor) {
    floor.loot.clear();
    for (auto& door : floor.doors)
        door = Door{door.index};
    for (std::size_t i = 0; i < map.entities.size(); ++i) {
        auto& current = floor.actors.at(i);
        auto initial = spawn(map.entities[i]);
        if (initial.targetable() && (current.gone || current.pose == 3)) initial.gone = true;
        if (initial.item == 25 && floor.card) initial.gone = true;
        current = initial;
    }
}
}
Game::Game(const std::vector<Level>& maps, int number, int difficulty) : levels(maps) {
    state.number = number;
    state.difficulty = difficulty;
    for (const auto& map : levels) {
        auto& world = state.floors.emplace_back();
        world.seen.resize(map.cells.size());
        for (std::size_t i = 0; i < map.cells.size(); ++i)
            if (map.cells[i].door >= 0) world.doors.push_back({int(i)});
        for (const auto& e : map.entities)
            world.actors.push_back(spawn(e));
    }
    const auto& map = level();
    state.player.pose = {{map.startX, map.startY}, map.startAngle};
    rebuild();
    visit();
}
void Game::say(std::string text) {
    notice = std::move(text);
    const auto* original = notices::find(notice);
    noticeTicks = original ? original->cycles * cycleTicks : 145;
}
void Game::sound(int id) {
    if (auto it = level().sounds.find(id); it != level().sounds.end()) sounds.push_back(it->second);
}
int Game::random(int n) {
    return int(dosRandom::advance(state.random, state.randomDraws, state.randomSeed) % unsigned(n));
}
void Game::updateDoors() {
    bool changed = false;
    const auto p = state.player.pose.pos;
    const auto& map = level();
    for (auto& d : floor().doors) {
        auto& motion = d.motion;
        const auto before = motion.travel();
        const int x = d.index % map.width, y = d.index / map.width;
        const bool near = std::abs(int(p.x) - x) <= 2 && std::abs(int(p.y) - y) <= 2;
        if (d.hold > 0) --d.hold;
        if (before && (near || d.hold))
            motion.aim(true);
        else if (motion.open() && !motion.closing()) {
            const bool occupied =
                std::any_of(floor().actors.begin(), floor().actors.end(), [&](const auto& a) {
                    return a.hostile() && int(a.pos.x) == x && int(a.pos.y) == y;
                });
            if (!occupied) {
                motion.aim(false);
                // DS:81DA maps closing onset to FF,36,37,38. The swing
                // latch instead uses DS:81CE when travel reaches zero.
                const int kind = map.cells[d.index].door;
                if (kind != 0) sound(35 + kind);
            }
        }
        motion.advance(1);
        if (before && !motion.travel() && map.cells[d.index].door == 0) sound(35);
        changed |= before != motion.travel();
    }
    if (changed) publishDoors();
}
void Game::visit() {
    const auto p = state.player.pose.pos;
    const int x = int(p.x), y = int(p.y);
    vortex::anyNeighbor(level().width, level().height, x, y, 4, true, [&](int u, int v) {
        auto& seen = floor().seen[v * level().width + u];
        if (!seen && vortex::traceGridCells(x, y, u, v, vortex::AxisSample::after,
                                            [&](int a, int b) { return (a == u && b == v) || clear(a, b); }))
            seen = 1;
        return false;
    });
}
int Game::interaction() const {
    const auto& map = level();
    const auto pose = state.player.pose;
    const auto p = pose.pos;
    if (const int lift = elevator(map, pose, false); lift >= 0) return lift;
    int target = -1;
    double best = 1.65;
    vortex::anyNeighbor(map.width, map.height, int(p.x), int(p.y), 2, true, [&](int x, int y) {
        const auto& cell = map.at(x, y);
        if (cell.door < 0) return false;
        const double dx = x + .5 - p.x, dy = y + .5 - p.y, d = std::hypot(dx, dy);
        if (d < best && dx * std::cos(pose.angle) + dy * std::sin(pose.angle) > .68 * d &&
            vortex::traceGridCells(int(p.x), int(p.y), x, y, vortex::AxisSample::after,
                                   [&](int a, int b) { return (a == x && b == y) || clear(a, b); })) {
            best = d;
            target = y * map.width + x;
        }
        return false;
    });
    return target;
}
namespace {
template <class Doors> auto findDoor(Doors& doors, int index) -> decltype(&doors.front()) {
    const auto it = std::lower_bound(doors.begin(), doors.end(), index, [](const Door& d, int n) { return d.index < n; });
    return it != doors.end() && it->index == index ? &*it : nullptr;
}
}
const Door* Floor::doorAt(int index) const { return findDoor(doors, index); }
Door* Floor::doorAt(int index) { return findDoor(doors, index); }

bool Game::openDoor(int index, int hold) {
    auto* door = floor().doorAt(index);
    if (!door) return false;
    auto& motion = door->motion;
    if (!motion.travel() || motion.closing()) sound(31 + level().cells[index].door);
    door->hold = hold;
    motion.aim(true);
    if (!motion.travel()) {
        motion.advance(cycleTicks);
        publishDoors();
    }
    return true;
}
bool Game::facingDoor() const {
    const int target = interaction();
    if (target < 0) return false;
    if (level().cells[target].exit) return true;
    const auto* door = floor().doorAt(target);
    return door && !door->motion.travel();
}
void Game::use() {
    const int target = interaction();
    const auto& map = level();
    if (target < 0) return;
    const auto& cell = map.cells[target];
    if (cell.door >= 0 && openDoor(target, 0)) return;
    const bool locked =
        cell.exit > 0 && !floor().card &&
        std::any_of(map.entities.begin(), map.entities.end(), [](const auto& e) { return e.item == 25; });
    if (locked) {
        say("ACCESS CARD REQUIRED");
        return;
    }
    const auto& next = levels.at(state.number - 1 + cell.exit);
    // Both sides of all 36 connections share the approach cell.
    // F8A5h loads the new floor. Only the angle changes at 10487h/1051Bh.
    auto& pose = state.player.pose;
    const auto& arrival = next.at(int(pose.pos.x), int(pose.pos.y));
    if (arrival.wall >= 0 || arrival.cap >= 0) throw std::runtime_error("Blocked arrival next to elevator");
    state.number += cell.exit;
    // 1756h compares the destination with the deepest floor reached.
    // The visit masks already carry this information in TRSV1 through 3.
    scoreOnArrival =
        cell.exit > 0 && std::none_of(state.floors.begin() + state.number - 1, state.floors.end(), visited);
    if (visited(floor())) revisit(next, floor());
    pose.angle = std::remainder(pose.angle + vortex::math::pi, 2 * vortex::math::pi);
    state.rounds.clear();
    state.impacts.clear();
    state.pursuit = {};
    state.combat = 0;
    state.target = -1;

    rebuild();
    visit();
    notices::scan(*this);
}

void Game::cheat(int code) {
    auto& p = state.player;
    switch (code) {
    case 1:
        std::fill(floor().seen.begin(), floor().seen.end(), 1);
        break;
    case 2:
        p.owned = 255;
        p.ammo.fill(999);
        break;
    case 3:
        p.unlimited = !p.unlimited;
        break;
    case 4:
        p.invulnerable = !p.invulnerable;
        break;
    case 5:
        floor().card = true;
        break;
    default:
        return;
    }

    say("CHEAT " + std::to_string(code));
}
Pose Game::camera(double fraction) const {
    const auto& p = state.player.pose;
    return {vortex::segmentPoint(previous.pos, p.pos, fraction),
            previous.angle + fraction * std::remainder(p.angle - previous.angle, 2 * vortex::math::pi)};
}
void Game::impactLight(Point pos, int radius, int cycles) {
    if (cycles > 0 && state.impacts.size() < 32) state.impacts.push_back({pos, radius, cycles * cycleTicks});
}
void Game::tick(Input input) {
    scoreOnArrival = false;
    sounds.clear();
    shotIndex = -1;
    auto& p = state.player;
    if (state.won || p.health <= 0) return;
    ++state.ticks;
    auto& impacts = state.impacts;
    for (auto& impact : impacts)
        --impact.ticks;
    impacts.erase(std::remove_if(impacts.begin(), impacts.end(),
                                 [](const ImpactLight& impact) { return impact.ticks == 0; }),
                  impacts.end());
    if (noticeTicks > 0) --noticeTicks;
    if (state.combat > 0) --state.combat;
    if (p.cooldown > 0) --p.cooldown;
    if (p.flash > 0) --p.flash;
    if (p.hurt > 0) --p.hurt;
    // 3D67h runs down to frame zero. Only then does 4F24h change
    // the equipped weapon and start playing the new UP film forwards.
    if (p.raise > 0 && !--p.raise && p.pendingGun >= 0) {
        p.weapon = p.pendingGun;
        p.pendingGun = -1;
        p.autofire = (p.modes & (1 << p.weapon)) != 0;
        p.raise = weapons[p.weapon].lift * cycleTicks;
    }
    if (p.detonation && !--p.detonation) sound(9);
    if (p.energy < 1000 && !(state.ticks % cycleTicks)) {
        p.energy = std::min(1000, p.energy + 11);
        p.heat = (1000 - p.energy) / 10;
    }
    previous = p.pose;
    p.pose.angle = std::remainder(p.pose.angle + input.turn, 2 * vortex::math::pi);
    if (input.uniformMovement && (input.right || input.forward)) {
        // Rotate a single capped vector. Applying the axes separately
        // would also bias collision response toward the first axis.
        const double magnitude = std::max(1., std::hypot(input.forward, input.right));
        const double step = (input.run ? 75. : 50.) / (cycleTicks * Level::cellUnits * magnitude);
        const double c = std::cos(p.pose.angle), s = std::sin(p.pose.angle);
        const Point delta{step * (c * input.forward + s * input.right),
                          step * (s * input.forward - c * input.right)};
        p.pose.pos = move(p.pose.pos, delta, playerRadius);
    } else if (input.right || input.forward) {
        // 19D4h handles lateral motion before 19CCh handles forward motion.
        // 10577h doubles the signed magnitude before IMUL. Subdivide only
        // after rounding, otherwise +49 becomes +48 over a complete cycle.
        const int direction = dosDirection(p.pose.angle);
        const auto axis = [&](double amount, int heading, int speed) {
            if (!amount) return;
            const auto delta = dosDisplacement(heading, int(std::clamp(amount, -1., 1.) * speed) * 2);
            p.pose.pos = move(p.pose.pos, {delta.x / cycleTicks, delta.y / cycleTicks}, playerRadius);
        };
        axis(input.right, direction + 128, input.run ? 40 : 20);
        axis(input.forward, direction, input.run ? 75 : 50);
    }
    advanceHeight();
    if (p.pose.pos.x != previous.pos.x || p.pose.pos.y != previous.pos.y)
        p.bob = (p.bob + 1) % (16 * cycleTicks);
    updateDoors();
    // DOS 102DEh..102F8h also activates the lift through forward contact.
    if (input.use || (input.forward > 0 && elevator(level(), p.pose, true) >= 0)) use();
    if (int(previous.pos.x) != int(p.pose.pos.x) || int(previous.pos.y) != int(p.pose.pos.y)) visit();
    collect();
    if (modern || state.ticks % cycleTicks == 0 || input.fire) {
        const auto* actor = identify();
        const int id = actor ? int(actor - floor().actors.data()) : -1;
        if (id >= 0 && id != state.target) sound(23);
        state.target = id;
    }
    // The F-key path at 14D1h ignores input while any animation is busy.
    if (input.weapon >= 0 && !p.raise && !p.cooldown) select(input.weapon);
    if (!p.raise) {
        if (p.flash > 0 && !(p.flash % cycleTicks) && (p.weapon == 1 || p.weapon == 5)) attack(true);
        if (input.fire && (!p.trigger || p.automatic()) && !p.cooldown) attack();
        if ((p.weapon == 4 && p.cooldown == 5 * cycleTicks) ||
            (p.weapon == 6 && p.cooldown == 4 * cycleTicks))
            sound(p.weapon == 4 ? 25 : 26);
    }
    lampOrigin = updateLampOrigin(lampOrigin, dosPivot(p.pose));
    p.trigger = input.fire;
    think();
}
}
