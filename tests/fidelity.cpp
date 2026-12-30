#include "app/controls.h"
#include "simulation/game.h"
#include "simulation/target.h"
#include <vortex/core/math/constants.h>
#include <algorithm>
#include <cmath>
#include <iostream>
#include <numeric>
#include <string_view>
#include <stdexcept>
namespace tr {
namespace {
void require(bool condition, const char* text) {
    if (!condition) throw std::runtime_error(text);
}
std::vector<Level> arena() {
    Level level;
    level.width = level.height = 32;
    level.startX = level.startY = 16.5;
    level.number = 1;
    level.cells.resize(1024);
    for (int i = 0; i < 32; ++i)
        for (int j = 0; j < 32; ++j)
            if (!i || !j || i == 31 || j == 31) level.cells[i * 32 + j].wall = 0;
    for (int i = 0; i < 48; ++i)
        level.sounds[i] = std::to_string(i);
    return {level};
}
void keyboardCycles(const std::vector<Level>& maps) {
    Game game(maps);
    auto& pose = game.state.player.pose;
    std::uint32_t checksum = 2166136261u;
    for (bool run : {false, true})
        for (int forward = -1; forward <= 1; ++forward)
            for (int right = -1; right <= 1; ++right) {
                if (!forward && !right) continue;
                Input command{double(forward), double(right), 0, false, false, run};
                const double factor = (run ? 75. : 50.) / std::hypot(forward, right);
                for (int heading = 0; heading < 512; ++heading) {
                    const double angle = (128 - heading) * vortex::math::pi / 256.;
                    for (bool uniform : {false, true}) {
                        command.uniformMovement = uniform;
                        pose = {{16.5, 16.5}, angle};
                        for (int tick = 0; tick < cycleTicks; ++tick) game.tick(command);
                        const double dx = (pose.pos.x - 16.5) * Level::cellUnits;
                        const double dy = (pose.pos.y - 16.5) * Level::cellUnits;
                        if (uniform) {
                            const double c = std::cos(angle), s = std::sin(angle);
                            require(std::abs(dx * c + dy * s - factor * forward) < 1e-8 &&
                                        std::abs(dx * s - dy * c - factor * right) < 1e-8,
                                    "Uniform movement speed or direction");
                        } else {
                            for (double delta : {dx, dy}) {
                                require(std::abs(delta - std::round(delta)) < 1e-8, "Fractional DOS step");
                                checksum = (checksum ^ std::uint8_t(std::lround(delta))) * 16777619u;
                            }
                        }
                    }
                }
            }
    // Signed displacement bytes from tools/motion/keyboard.py at 10138h.
    require(checksum == 0x5f7881fdu, "DOS keyboard displacement");
}
void pendingCommands() {
    const auto levels = arena();
    Game game(levels);
    Settings settings;
    Controls controls;
    controls.key(game, settings.keys[4], SDL_KMOD_NONE, settings);
    controls.key(game, SDL_SCANCODE_3, SDL_KMOD_NONE, settings);
    const auto first = controls.takeStep();
    const auto next = controls.takeStep();
    require(first.use && first.weapon == 2 && !next.use && next.weapon == -1, "One-shot commands");
    controls.key(game, SDL_SCANCODE_RETURN, SDL_KMOD_NONE, settings);
    require(controls.takeStep().fire && controls.takeStep().fire, "Automatic fire during catch-up");
    controls.releaseFire();
    require(!controls.takeStep().fire, "Release trigger after catch-up");
    controls.key(game, SDL_SCANCODE_SPACE, SDL_KMOD_NONE, settings);
    controls.reset();
    require(!controls.takeStep().use, "Invalidate stale input on menu transition");
}
void doorLookup() {
    Floor floor;
    require(!floor.doorAt(0), "Empty door index");
    floor.doors = {{3}, {11}, {42}};
    const Floor& view = floor;
    for (int i : {0, 4, 10, 41, 43})
        require(!floor.doorAt(i) && !view.doorAt(i), "Sparse door index");
    for (auto& door : floor.doors)
        require(floor.doorAt(door.index) == &door && view.doorAt(door.index) == &door,
                "Door lookup must share the live state");
}
void movement() {
    auto maps = arena();
    keyboardCycles(maps);
    for (bool run : {false, true})
        for (double axis : {1., -1., 0.}) {
            Game g(maps);
            const auto& p = g.state.player;
            for (int i = 0; i < cycleTicks; ++i)
                g.tick({axis, 1, 0, false, false, run});
            const int dx = int(axis) * (run ? 75 : 50) - int(axis > 0);
            require(std::abs(p.pose.pos.x - 16.5 - dx / 128.) < 1e-8 &&
                        std::abs(p.pose.pos.y - 16.5 + (run ? 40 : 20) / 128.) < 1e-8,
                    "Independent DOS movement axes");
            const auto previous = p.pose.pos;
            for (int i = 0; i < 17; ++i)
                g.tick({});
            require(p.pose.pos.x == previous.x && p.pose.pos.y == previous.y && p.bob == cycleTicks,
                    "Standing bob or drift");
        }
    for (int kind = 0; kind < 4; ++kind) {
        auto& m = maps[0];
        auto& door = m.cells[16 * 32 + 17];
        door.wall = 0;
        door.door = kind;
        m.cells[15 * 32 + 17].wall = m.cells[17 * 32 + 17].wall = 0;
        Game g(maps);
        g.tick({0, 0, 0, true});
        require(g.sounds.size() == 1 && g.sounds[0] == std::to_string(31 + kind), "Wrong opening cue");
        for (int i = 0; i < 360; ++i)
            g.tick({});
        require(g.clear(17, 16), "Door closed on adjacent player");
        for (int i = 0; i < 2 * walkTicks; ++i)
            g.tick({-1});
        require(g.floor().doors.at(0).motion.closing(), "No close beyond two cells");
        for (int i = 0; i < walkTicks; ++i)
            g.tick({1});
        require(!g.floor().doors[0].motion.closing() && g.floor().doors[0].motion.travel() > 0,
                "Door did not reverse");
        for (int i = 0; i < walkTicks; ++i)
            g.tick({});
        require(g.clear(17, 16), "Door failed to reopen");
        for (int i = 0; i < 6 * walkTicks; ++i)
            g.tick({-1});
        require(!g.floor().doors[0].motion.travel(), "Door stuck open");
    }
}
void masksAndSight(const Data& data) {
    auto maps = arena();
    attachMasks(data, maps);
    for (bool obstructed : {false, true}) {
        if (obstructed) maps[0].cells[16 * 32 + 18].wall = 0;
        Game game(maps);
        auto& actor = game.floor().actors.emplace_back();
        actor.item = 14;
        actor.hp = 100;
        // D1E5h tests bounds, even where an unobstructed column contains
        // background. Side and rear CFA widths are 116 and 102 units.
        actor.pos = {19.5, 16.75};
        require(game.identify() == (obstructed ? nullptr : &actor), "Transparent rear column or wall");
        actor.pos.y = 16.5 + 55. / Level::cellUnits;
        require(!game.identify(), "Outside rear rectangle");
        actor.angle = vortex::math::pi / 2;
        // A142h/D2DBh: depth 398, centre 137, width 46. Equality at
        // the right edge (160) is excluded by D1F4h. One unit inwards
        // truncates to 21 instead of 22, moving the edge to 161.
        require(!game.identify(), "T-800 side at exclusive right edge");
        actor.pos.y = 16.5 + 54. / Level::cellUnits;
        require(game.identify() == (obstructed ? nullptr : &actor), "T-800 side bounds or visibility");
        game.tick({0, 0, 0, false, true});
        require(game.state.player.hits == int(!obstructed), "Aim and fire disagree");
    }
}
void pivotContact(const Data& data) {
    auto maps = arena();
    attachMasks(data, maps);
    for (int heading : {0, 128, 256, 384}) {
        const auto axis = dosDisplacement(heading, 128);
        const int dx = (axis.x > 0) - (axis.x < 0);
        const int dy = (axis.y > 0) - (axis.y < 0);
        const auto cell = [&](int steps) -> Cell& {
            return maps[0].cells[(16 + steps * dy) * 32 + 16 + steps * dx];
        };
        cell(-1).wall = 0;
        const Point eye{16.5 - dx * .5, 16.5 - dy * .5};
        const auto pivot = dosDisplacement(heading + 256, 30);
        for (bool front : {false, true}) {
            if (front) cell(1).wall = 0;
            Game game(maps);
            game.state.player.pose = {{eye.x - pivot.x, eye.y - pivot.y},
                                      (128 - heading) * vortex::math::pi / 256};
            game.state.ticks = cycleTicks;
            auto& target = game.floor().actors.emplace_back();
            target.item = 14;
            target.hp = 100;
            target.pos = {16.5 + 3 * dx, 16.5 + 3 * dy};
            // Hold the previous perception bit high to test only the
            // ray and leave a real wall in front in the second case.
            target.sighted = true;
            require(game.identify() == (front ? nullptr : &target), "Integral pivot wall occlusion");
        }
        cell(-1).wall = cell(1).wall = -1;
    }
}
void navigation() {
    auto maps = arena();
    maps[0].cells[16 * 32 + 19].wall = 0;
    Game game(maps);
    auto& a = game.floor().actors.emplace_back();
    a.item = 14;
    a.hp = 100;
    a.pos = {22.5, 16.5};
    const auto player = game.state.player.pose.pos;
    require(!game.visible(player, a.pos), "Missing obstacle");
    for (int tick = 0; tick < cycleTicks; ++tick)
        game.tick({});
    require(a.alarm && !a.alerted && !a.destination.x && a.pos.x == 22.5,
            "Proximity must precede movement without triggering the voice");
    for (int tick = 0; tick < cycleTicks; ++tick)
        game.tick({});
    require(a.pos.y != player.y && a.destination.y != player.y && a.destination.x &&
                game.visible(player, a.destination) && game.visible(a.pos, a.destination),
            "No visible waypoint around obstacle");
    for (int tick = 0; tick < 120; ++tick)
        game.tick({});
    require(a.alerted && game.visible(player, a.pos), "No detection after detour");
}
// The interrupt handler changes the angle and immediately samples the
// previous selector. Keep that timing separate from the TR-003 comparison.
struct Sweep {
    int floor, x, y, targetX, targetY, bearing, first, end, again, last;
    std::string_view frames;
    bool picked(int j) const { return (j >= first && j < end) || (j >= again && j < last); }
    bool matches(const Actor* a) const {
        return a && a->pos.x * Level::cellUnits == targetX && a->pos.y * Level::cellUnits == targetY;
    }
};
constexpr Sweep traces[] = {
    {13, 6976, 4416, 7488, 4416, 128, 19, 65, 69, 77, "2*222222GHIJJIJJIJIJIJIHG20212021GJJIJIJJJIJJI"},
    {13, 9024, 3264, 9024, 2752, 256, 25, 55, 0, 0, "2*222222GHIJJIJJIJIJIJIHG222222222222222222222"},
    {24, 6848, 5696, 7360, 5696, 128, 24, 58, 0, 0, "2*22222222GJIJJIJJIJIJIJIHG2021222222222222222"},
    {24, 6208, 2880, 6208, 2368, 256, 30, 60, 0, 0, "2*2222222222GHIJIJJIJIJJJJIJIHG202120222222222"},
    {32, 6208, 6976, 6208, 6464, 256, 12, 82, 0, 0, "012345012345012345ABCDEFDEFDEFDEFDEFDEDCBAA123"},
};
// New DS:8B6C captures with both coordinates displaced. Each includes
// 46 projections and 94 reads of DS:1014, just like the originals.
constexpr Sweep independent[] = {
    {13, 7015, 4397, 7488, 4416, 128, 17, 61, 0, 0, "2*222222GJJJJJIJJJIJIHG22222222222222222222222"},
    {13, 9055, 3219, 9024, 2752, 256, 35, 67, 0, 0, "2*222222GHIJIJJJJJIJJJIHG222222222222222222222"},
    {24, 6735, 5677, 7360, 5696, 128, 22, 52, 0, 0, "2*22222222GHIJIJJIJJJIHG2021222222222222222222"},
    {24, 6810, 5677, 7360, 5696, 128, 22, 52, 0, 0, "2*22222222GHIJJIJJJIJIHG2222222222222222222222"},
    {24, 6239, 2900, 6208, 2368, 256, 40, 72, 0, 0, "2*2222222222GHIJJIJJJJJIJJIJJJIHG2222222222222"},
    {32, 6239, 6920, 6208, 6464, 256, 20, 84, 0, 0, "012345012345012345ABCDEFDEFDEFDEFDEDCBAA123450"},
    {32, 6239, 7043, 6208, 6464, 256, 0, 0, 0, 0, "0123450123450123450123450123450123450123450123"},
};
double sweepAngle(int direction) {
    return (128 - direction) * vortex::math::pi / 256;
}
int legacySweep(const std::vector<Level>& maps, const Sweep& t) {
    Game game(maps, t.floor);
    int differences = 0;
    for (int j = 0; j < 94; ++j) {
        auto& pose = game.state.player.pose;
        pose = {{t.x / 128., t.y / 128.}, sweepAngle(t.bearing + j / 2 - 22)};
        game.previous = pose;
        for (int i = 60 * j / 18; i < 60 * (j + 1) / 18; ++i)
            game.tick({});
        differences += t.matches(game.identify()) != t.picked(j);
    }
    return differences;
}
// Isolate the selector from differences in burst length. Digits encode
// idle frames, A..J attack frames 0..9, * the initial directional CFA.
// The pose is restored before the next update, including the RNG path.
const Actor* replayFrame(Game& game, const Sweep& t, char frame) {
    auto& actors = game.floor().actors;
    auto it = std::find_if(actors.begin(), actors.end(), [&](const Actor& a) { return t.matches(&a); });
    require(it != actors.end(), "DOS actor moved during the sweep");
    const auto saved = *it;
    const bool firing = frame >= 'A';
    const bool boss = it->item == 18;
    it->pose = it->burst = firing;
    it->destination = {};
    it->viewDirection = 5;
    it->angle = sweepAngle(frame == '*' ? 256 : t.bearing + 256);
    const int rest = frame == '*' ? 2 : frame - '0';
    it->attackFrame = firing ? frame - 'A' : boss ? rest : (rest + 1) % 3;
    const auto* hit = game.identify();
    *it = saved;
    return hit;
}
void sweepTick(Game& game, const Sweep& t, int j) {
    // B089h draws before B609h updates the pivot for the next
    // cycle. The first cycle on floors 24 and 32 has zero offset.
    const int heading = t.bearing + (j - 1) / 2 - 22;
    auto current = dosDisplacement(heading + 256, 30);
    auto previous = j < 3 ? Point{} : dosDisplacement(heading - 1 + 256, 30);
    auto& pose = game.state.player.pose;
    pose = {{t.x / 128. + previous.x - current.x, t.y / 128. + previous.y - current.y}, sweepAngle(heading)};
    game.previous = pose;
    for (int i = 0; i < cycleTicks; ++i)
        game.tick({});
}
// 354Dh sets A1B1h for enemy movement. The stationary guard, the
// Seeker and the player overlap the path but do not prevent movement.
void movingActors(const std::vector<Level>& maps) {
    for (bool pinSeeker : {false, true}) {
        Game game(maps, 32);
        auto& actors = game.floor().actors;
        auto& guard = actors.at(72);
        auto& other = actors.at(71);
        auto& seeker = actors.at(59);
        require(guard.item == 17 && other.item == 17 && seeker.item == 13, "Floor 32 actor layout");
        const auto lane = [](int x) {
            return Point{x / 128., 6976. / 128};
        };
        game.state.player.pose = {lane(6208), sweepAngle(256)};
        game.state.player.invulnerable = true;
        guard.pos = lane(6592);
        guard.destination = lane(5952);
        other.pos = lane(6464);
        guard.alarm = other.alarm = 1;
        guard.angle = other.angle = sweepAngle(384);
        for (int cycle = 1; cycle <= 36; ++cycle) {
            if (pinSeeker) seeker.pos = lane(6336);
            for (int i = 0; i < cycleTicks; ++i)
                game.tick({});
            require(guard.pos.x * 128 == std::max(5952, 6592 - cycle * 18) && guard.pos.y * 128 == 6976,
                    "Enemy could not cross an occupied DOS cell");
        }
    }
}
// Same player input, different DS:4F90 states observed in real runs.
// The guard can pass the firing line or turn and attack from the side.
// No poses are supplied. Check all contacts, including the two Seekers.
void guardCrossing(const std::vector<Level>& maps) {
    constexpr auto t = independent[5];
    for (unsigned initial : {0x36b8ce7du, 0xba99c7dfu}) {
        Game game(maps, t.floor);
        game.state.random = initial;
        const bool crosses = initial == 0x36b8ce7d;
        int differences = 0;
        for (int j = 2; j < 94; j += 2) {
            sweepTick(game, t, j);
            const auto* actor = game.identify();
            const int expected = j < 16 ? 0 : j < 20 || j >= 92 ? 13 : crosses && j >= 84 ? 17 : 18;
            differences += (actor ? actor->item : 0) != expected;
        }
        std::cout << "Guard crossing (" << crosses << ") " << 46 - differences << "/46\n";
        require(!differences, "Moving occluder diverged from the recorded DOS path");
    }
}
struct SweepResult {
    int live = 0, replay = 0;
};
SweepResult compareFrames(const std::vector<Level>& maps, const Sweep& t) {
    Game game(maps, t.floor);
    SweepResult result;
    bool live = false, replay = false;
    const int first = t.floor == 13 ? 3 : 2;
    require(t.frames.size() == 46, "Missing DOS frames");
    for (int j = 0; j < 94; ++j) {
        if (j >= first && (j - first) % 2 == 0) {
            sweepTick(game, t, j);
            live = t.matches(game.identify());
            replay = t.matches(replayFrame(game, t, t.frames.at((j - first) / 2)));
        }
        result.live += live != t.picked(j);
        result.replay += replay != t.picked(j);
    }
    return result;
}
// Floor 32, DS:16AE crosses between the player and DS:157A. This
// isolates depth from the choice of waypoint that led to the crossing.
void targetOverlap(const std::vector<Level>& maps) {
    Game game(maps, 32);
    auto& actors = game.floor().actors;
    actors.clear();
    actors.resize(2);
    for (int first : {0, 1}) {
        auto& guard = actors[first];
        auto& node = actors[1 - first];
        guard.item = 17;
        guard.hp = 200;
        guard.destination = {1, 1};
        node.item = 18;
        node.hp = 2000;
        node.pos = {6208. / 128, 6464. / 128};
        node.destination = {};
        for (int i = 0; i < 4; ++i) {
            const int direction[] = {315, 316, 316, 317};
            guard.pos = {(6258 - 12 * i) / 128., (6773 - 13 * i) / 128.};
            guard.angle = sweepAngle(direction[i]);
            guard.attackFrame = 4 + i;
            node.attackFrame = 2 + i;
            auto& pose = game.state.player.pose;
            pose.angle = sweepAngle(275 + i);
            auto delta = dosDisplacement(275 + i + 256, 30);
            pose.pos = {6242. / 128 - delta.x, 6934. / 128 - delta.y};
            guard.gone = true;
            require(game.identify() == &node, "Missing unobstructed Meta-Node");
            guard.gone = false;
            require(game.identify() == &guard, "Wrong target in DOS overlap");
        }
    }
}
// The TSR sets only the original start time. Read the resulting RNG
// state and confirm the preserved non-selector fields before playback.
// DS:1014 can point to an actor other than the one the sweep tracked.
struct Launch {
    unsigned origin;
    int primary;
    struct Contact {
        int first = 0, end = 0, pointer = 0;
    };
    std::array<Contact, 3> other{};
    int selected(const Sweep& t, int j) const {
        if (t.picked(j)) return primary;
        for (auto c : other)
            if (j >= c.first && j < c.end) return c.pointer;
        return 0;
    }
};
constexpr Launch originalClock[] = {
    {717959, 0x134a},
    {717959, 0x111a},
    {717959, 0x155e},
    {719015, 0x11c2, {{{80, 94, 0x11a6}}}},
    {719015, 0x157a, {{{88, 92, 0x14ee}}}},
};
constexpr Launch independentClock[] = {
    {1477681, 0x134a},
    {1474259, 0x111a},
    {1471999, 0x155e},
    {1478719, 0x155e},
    {1476333, 0x11c2, {{{86, 94, 0x11a6}}}},
    {1475295, 0x157a, {{{16, 20, 0x1446}, {84, 92, 0x16ae}, {92, 94, 0x14ee}}}},
    {1471125, 0x157a},
};
// Captured only after the integral pivot correction. No emulated timer
// override. The five origins were read from five independent DOS launches.
constexpr Sweep holdout[] = {
    {13, 6962, 4447, 7488, 4416, 128, 23, 75, 81, 85, "2*222222GJJIJIJJIHG20222222222222222222GJJIJJI"},
    {13, 9043, 3256, 9024, 2752, 256, 31, 63, 0, 0, "2*222222GJJJJIJJIHG222222222222222222222222222"},
    {24, 6874, 5664, 7360, 5696, 128, 22, 50, 0, 0, "2*22222222GJIJIJIJIJJIHG222222222222GJJJIJJIJJ"},
    {24, 6225, 2857, 6208, 2368, 256, 36, 68, 0, 0, "2*2222222222GJIJIJJIJJIJJJIJJJJIHG222222222222"},
    {32, 6187, 6947, 6208, 6464, 256, 4, 76, 0, 0, "012345012345012345ABCDEFDEFDEFDEDCBAA123450123"},
};
constexpr Launch holdoutClock[] = {
    {1564707, 0x134a},
    {1564907, 0x111a},
    {1565763, 0x155e},
    {1565963, 0x11c2, {{{86, 94, 0x11a6}}}},
    {1566801, 0x157a, {{{84, 92, 0x14ee}}}},
};
void checkClock(const std::vector<Level>& maps, const Sweep& t, const Launch& launch) {
    Game game(maps, t.floor);
    game.state.startRandom(launch.origin);
    const auto& actors = game.floor().actors;
    const auto pointer = [&](const Actor* a) {
        if (!a) return 0;
        const auto index =
            std::count_if(actors.data(), a, [](const Actor& b) { return b.item >= 12 && b.item <= 18; });
        return 0x101e + 28 * int(index);
    };
    const int first = t.floor == 13 ? 3 : 2;
    int live = 0, aligned = 0;
    for (int j = 0; j < 94; ++j) {
        if (j >= first && (j - first) % 2 == 0) {
            sweepTick(game, t, j);
            live = pointer(game.identify());
            aligned = pointer(replayFrame(game, t, t.frames.at((j - first) / 2)));
        }
        const int expected = launch.selected(t, j);
        if (live != expected || aligned != expected)
            throw std::runtime_error("DS:1014 at " + std::to_string(t.x) + "," + std::to_string(t.y) +
                                     " tick " + std::to_string(j) + " expected " + std::to_string(expected) +
                                     " live " + std::to_string(live) + " replay " + std::to_string(aligned));
    }
}
template <std::size_t N>
void checkClocks(const std::vector<Level>& maps, const Sweep (&sweeps)[N], const Launch (&origins)[N]) {
    for (std::size_t i = 0; i < N; ++i)
        checkClock(maps, sweeps[i], origins[i]);
    std::cout << "BIOS start, DS:1014 (live and aligned) " << N * 94 << "/" << N * 94 << "\n";
}
void targetSweeps(const std::vector<Level>& maps) {
    targetOverlap(maps);
    movingActors(maps);
    guardCrossing(maps);
    checkClocks(maps, traces, originalClock);
    checkClocks(maps, independent, independentClock);
    checkClocks(maps, holdout, holdoutClock);
    // The second observed startup for the inactive room has the same
    // recorded fields and consumes no random words during the sweep.
    checkClock(maps, independent[6], {1471127, 0x157a});
    int legacy = 0;
    SweepResult original, extra;
    for (const auto& t : traces) {
        const auto old = legacySweep(maps, t);
        const auto current = compareFrames(maps, t);
        std::cout << "Sweep " << t.floor << ' ' << t.x << ',' << t.y << " (60/18, 1993, 1993+CFA) "
                  << 94 - old << ' ' << 94 - current.live << ' ' << 94 - current.replay << "/94\n";
        legacy += old;
        original.live += current.live;
        original.replay += current.replay;
    }
    for (const auto& t : independent) {
        const auto current = compareFrames(maps, t);
        std::cout << "Extra " << t.floor << ' ' << t.x << ',' << t.y << " (1993, 1993+CFA) "
                  << 94 - current.live << ' ' << 94 - current.replay << "/94\n";
        extra.live += current.live;
        extra.replay += current.replay;
    }
    std::cout << "Original (60/18, 1993, 1993+CFA) " << 470 - legacy << ' ' << 470 - original.live << ' '
              << 470 - original.replay << "/470. Extra (1993, 1993+CFA) " << 658 - extra.live << ' '
              << 658 - extra.replay << "/658\n";
    require(original.live <= 8, "Live DOS target sweep regression");
    require(!original.replay, "DOS target selection differs at matching CFA frames");
    // The secondary guard can take another waypoint in the live world.
    require(extra.live <= 14, "Independent live DOS regression");
    require(extra.replay <= 8, "Independent DOS target selection regression");
}
// DS:0FA6/0FA8, 4F88 and actor +0Ah before/after the first shot of each
// weapon in the floor 13 trace. Supply one recorded draw per transaction.
// This does not claim that the rest of the simulation consumes identical RNG.
void weaponSelection(const std::vector<Level>& maps) {
    constexpr int damage[] = {0, 0, 21, 24, 34, 30, 8, 55};
    constexpr unsigned word[] = {29069, 19482, 40382, 64228, 30771, 53830, 53451, 44352};
    // Keep an odd low word (1) and subtract its contribution to the
    // high word. This isolated fixture feeds one measured value only.
    constexpr unsigned inverse = 0x4fa5;
    static_assert((inverse * dosRandom::multiplier & 65535) == 1);
    const auto before = [](unsigned draw) {
        return (((draw - (dosRandom::multiplier >> 16)) * inverse) << 16) | 1u;
    };
    for (int gun = 0; gun < 8; ++gun) {
        constexpr auto t = traces[0];
        Game game(maps, t.floor);
        auto& p = game.state.player;
        p.pose = {{t.x / 128., t.y / 128.}, sweepAngle(t.bearing)};
        p.invulnerable = true;
        p.owned = 255;
        p.parts = allParts;
        p.weapon = gun;
        auto& actors = game.floor().actors;
        auto mark =
            std::find_if(actors.begin(), actors.end(), [](const Actor& a) { return traces[0].matches(&a); });
        require(mark != actors.end() && game.identify() == &*mark, "T-800 acquisition before fire");
        mark->hp = 2000;
        game.state.random = before(word[gun]);
        game.tick({0, 0, 0, false, true});
        require(p.fired[gun] == 1 && p.landed[gun] == 1, "T-800 primary shot counters");
        require(mark->hp == 2000 - damage[gun], "T-800 primary shot damage");
        const auto extra = [&](unsigned next, int shots, int hits, int expectedHp) {
            for (int i = 1; i < cycleTicks; ++i)
                game.tick({});
            game.state.random = before(next);
            game.tick({});
            require(p.fired[gun] == shots && p.landed[gun] == hits, "DOS extra shot selection");
            require(mark->hp == expectedHp, "DOS extra shot damage");
        };
        if (gun == 1) extra(29988, 2, 2, 2000);
        if (gun == 5) {
            extra(12042, 2, 1, 1970);
            extra(62226, 3, 1, 1970);
            extra(4479, 4, 2, 1923);
        }
    }
}
void modernCombat(const std::vector<Level>& maps) {
    constexpr auto t = traces[0];
    Game game(maps, t.floor);
    game.modern = true;
    auto& p = game.state.player;
    p.pose = {{t.x / 128., t.y / 128.}, sweepAngle(t.bearing)};
    p.weapon = 5;
    p.invulnerable = true;
    auto& actors = game.floor().actors;
    const auto mark = std::find_if(actors.begin(), actors.end(), [](const Actor& a) {
        return traces[0].matches(&a);
    });
    require(mark != actors.end(), "Missing burst target");
    mark->hp = 2000;
    for (int tick = 0; tick <= 3 * cycleTicks; ++tick) {
        game.tick({0, 0, 0, false, tick == 0});
        require(game.state.target == int(mark - actors.begin()), "Target flickered during burst");
    }
    const int damage = 2000 - mark->hp;
    require(p.fired[5] == 4 && p.landed[5] == 4 && damage >= 20 && damage <= 220,
            "Burst sparks absorbed a shot");
    game.tick({0, 0, vortex::math::pi});
    require(game.state.target != int(mark - actors.begin()), "Target persisted behind player");

    auto room = arena();
    room[0].cells[16 * 32 + 19].wall = 0;
    Game chase(room);
    chase.modern = true;
    auto& guard = chase.floor().actors.emplace_back();
    guard.item = 14;
    guard.hp = 100;
    guard.alarm = 1;
    guard.pos = {20.1875, 16.5};
    guard.destination = {18.5, 16.5};
    for (int tick = 0; tick < cycleTicks; ++tick) chase.tick({});
    require(guard.pos.y != 16.5 && guard.pos.x >= 20., "Guard stuck against wall");
}
void missedShots() {
    // DS:81A6 is 15. The border at x=31 is just beyond the 14 steps.
    // With a wall at x=18 the free position is 16.5 + (-15+31+126)/128.
    for (bool wall : {false, true}) {
        auto maps = arena();
        if (wall) maps[0].cells[16 * 32 + 18].wall = 0;
        for (int weapon : {0, 1, 6})
            for (int grenade = 2; grenade <= (weapon == 6 ? 4 : 2); ++grenade) {
                Game game(maps);
                auto& p = game.state.player;
                p.owned = 255;
                p.weapon = weapon;
                p.grenade = grenade;
                p.autofire = weapon == 1;
                game.tick({0, 0, 0, false, true});
                require(!p.hits && p.shots == 1 && game.state.randomDraws == (wall ? 2u : 1u),
                        "5140h or 5187h draw count");
                require(p.detonation == (wall && weapon == 6 ? cycleTicks : 0), "Grenade wall detonation");
                require(game.state.impacts.size() == unsigned(wall), "Missing or spurious wall impact");
                if (!wall) continue;
                const auto light = game.state.impacts.front();
                constexpr int grenadeLife[] = {12, 7, 6};
                const int cycles = weapon == 6 ? grenadeLife[grenade - 2] : weapon == 1 ? 4 : 2;
                require(light.pos.x == 16.5 + 142. / 128 && light.pos.y == 16.5 &&
                            light.radius == (weapon == 6 ? 1000 : 500) && light.ticks == cycles * cycleTicks,
                        "Wrong wall effect anchor, intensity or lifetime");
            }
    }
}
void difficultyPickup(const Data& data) {
    const auto maps = loadLevels(data);
    missedShots();
    weaponSelection(maps);
    modernCombat(maps);
    targetSweeps(maps);
    std::array<int, 2> baseline{};
    for (int difficulty = 0; difficulty < 3; ++difficulty) {
        Game game(maps, 1, difficulty);
        const auto& p = game.state.player;
        std::array<int, 2> amounts{};
        int count = 0;
        for (int n = 0; n < 55; ++n) {
            const int last = p.ammo[0];
            game.tick({0, -1, 0, false, false, true});
            if (p.ammo[0] == last) continue;
            const int amount = p.ammo[0] - last;
            require(count < 2 && int(p.pose.pos.x) == 16 && int(p.pose.pos.y) == 30 + count && amount >= 10 &&
                        amount <= 30,
                    "FAMMO1 position or quantity");
            amounts.at(count++) = amount;
        }
        require(count == 2, "Two FAMMO1 pickups");
        const int before = p.ammo[0];
        game.tick({0, 0, 0, false, true});
        require(p.ammo[0] == before - 1 && p.shots == 1, "First shot after pickups");
        if (!difficulty) baseline = amounts;
        require(amounts == baseline, "Difficulty changed ammunition");
    }
}
void seekerSteps() {
    // Floor 4 DOS trace: 192 to 591 in 21 advances. The signed high
    // word in the opposite direction yields -20 instead of +19.
    const auto maps = arena();
    for (int side : {-1, 1}) {
        Game game(maps);
        const auto player = game.state.player.pose.pos;
        auto& seeker = game.floor().actors.emplace_back();
        seeker.item = 13;
        seeker.hp = enemies[1].hp;
        seeker.pos = {player.x - side * 4., player.y};
        game.state.player.pose.angle = side == 1 ? vortex::math::pi : 0.;
        const auto start = seeker.pos;
        for (int t = 0; t < cycleTicks; ++t)
            game.tick({});
        require(seeker.alerted && seeker.pos.x == start.x, "Movement on activation cycle");
        const int delta = side == 1 ? 19 : -20;
        const int steps = side == 1 ? 21 : 20;
        for (int n = 1; n <= steps; ++n) {
            for (int t = 0; t < cycleTicks; ++t)
                game.tick({});
            require((seeker.pos.x - start.x) * Level::cellUnits == delta * n && seeker.pos.y == player.y &&
                        seeker.hp == 50,
                    "Seeker signed IMUL step");
        }
        for (int t = 0; t < cycleTicks; ++t)
            game.tick({});
        require(seeker.pose == 3 && game.state.player.armor < 100, "Seeker contact radius");
    }
}
void enemiesAndArmor() {
    auto maps = arena();
    constexpr int armor[] = {20, 15, 45, 40, 60, 75, 145};
    for (int i = 0; i < 7; ++i) {
        Game game(maps);
        auto& p = game.state.player;
        p.owned = 255;
        p.weapon = 7;
        p.power = 4;
        auto& a = game.floor().actors.emplace_back();
        a.pos = {18.5, 16.5};
        a.hp = enemies[i].hp;
        a.item = i + 12;
        game.tick({0, 0, 0, false, true});
        const int expected = enemies[i].hp - 200 + armor[i];
        require(a.hp == expected && p.landed[7] == 1 && p.energy == 800, "V-TEC damage or energy");
        require((p.kills != 0) == (expected < enemies[i].lethal), "Wrong lethal threshold");
        for (int tick = 1; tick < cycleTicks; ++tick)
            game.tick({});
        require(p.energy == 811 && (!a.hostile() || a.alerted), "Regeneration or detection failed");
        Game see(maps);
        auto& b = see.floor().actors.emplace_back();
        b.pos = {18.5, 16.5};
        b.hp = enemies[i].hp;
        b.item = i + 12;
        int alerts = 0;
        for (int n = 0; n < 240; ++n) {
            see.tick({});
            alerts += int(std::count(see.sounds.begin(), see.sounds.end(), std::to_string(41 + i)));
        }
        require(alerts == 1, "Voice must play once per detection");
        if (i == 1) require(b.gone && see.state.player.armor < 100, "Seeker contact");
    }
    for (int difficulty = 0; difficulty < 3; ++difficulty) {
        Game g(maps, 1, difficulty);
        auto& a = g.floor().actors.emplace_back();
        a.pos = {16.95, 16.5};
        a.item = 13;
        a.hp = 50;
        for (int tick = 0; tick < 2 * cycleTicks; ++tick)
            g.tick({});
        const auto& p = g.state.player;
        int modified = 0;
        for (int i = 0; i < 10; ++i)
            if (p.zones[i] != zoneMaximum[i]) {
                constexpr int absorbed[] = {30, 20, 20, 45, 15, 15, 15, 15, 20, 20};
                require(zoneMaximum[i] - p.zones[i] == 50 - absorbed[i], "Per-zone protection");
                ++modified;
            }
        require(modified == 1 && p.health == 100, "Seeker damaged wrong zones");
    }
    Game infiltrator(maps);
    auto& p = infiltrator.state.player;
    p.weapon = 7;
    p.owned = 255;
    auto& a = infiltrator.floor().actors.emplace_back();
    a.item = 15;
    a.hp = 100;
    a.pos = {18.5, 16.5};
    infiltrator.tick({0, 0, 0, false, true});
    require(a.transformed && a.item == 15 && a.hp == 40 && a.pose == 4, "Infiltrator gained a second life");
    for (int i = 0; i < 40; ++i)
        infiltrator.tick({});
    infiltrator.tick({0, 0, 0, false, true});
    // 27FBh lets an Infiltrator complete the transformation before falling.
    require(a.hp == -20 && !a.hostile() && a.targetable() && a.pose == 4 && a.attackFrame == 6,
            "Transformation interrupted by recoverable damage");
    for (int i = 0; i < 2 * cycleTicks; ++i)
        infiltrator.tick({});
    require(a.hp == -20 && !a.hostile() && a.targetable() && a.pose == 5 && a.attackFrame == 1,
            "Recoverable damage");
    for (int i = 0; i < 21 * 20 * cycleTicks; ++i)
        infiltrator.tick({});
    require(a.hostile() && a.hp > 0, "Downed Infiltrator never stood up");
}
void thresholdAndDrops() {
    auto maps = arena();
    Placement prop;
    prop.x = 18.5f;
    prop.y = 16.5f;
    prop.hp = 51;
    maps[0].entities.push_back(prop);
    Game scenery(maps);
    for (int tick = 0; tick < 120; ++tick)
        scenery.tick({0, 0, 0, false, tick % 20 == 0});
    require(scenery.floor().actors[0].hp == 51 && scenery.state.player.hits == 0,
            "Accumulated damage on INF scenery");
    maps[0].entities.clear();
    Placement ammo;
    ammo.item = 8;
    maps[0].flats.push_back(ammo);
    // 20th floor guarantees the 5*level roll succeeds.
    maps.resize(20, maps.front());
    Game g(maps, 20);
    auto& p = g.state.player;
    p.weapon = 7;
    p.owned = 255;
    g.floor().actors.push_back({{18.5, 16.5}, 12, 25});
    g.tick({0, 0, 0, false, true});
    require(g.floor().loot.size() == 1 && g.floor().loot.front().index == 16 * 32 + 18,
            "Missing drop on empty MAP1");
    for (int i = 0; i < 2 * walkTicks; ++i)
        g.tick({1});
    require(g.floor().loot.empty() && p.ammo[0] >= 653 && p.ammo[0] <= 673, "Dropped ammo unavailable");
}
void weaponsAndPickups() {
    const auto maps = arena();
    for (int w = 0; w < 8; ++w) {
        Game g(maps);
        auto& p = g.state.player;
        p.owned = 255;
        p.weapon = w;
        const int period = weapons[w].period;
        for (int tick = 0; tick < period; ++tick)
            g.tick({0, 0, 0, false, true});
        const int shots = w == 1 ? 2 : w == 5 ? 4 : 1;
        require(p.shots == shots && p.fired[w] == shots, "CFA shots per trigger");
        g.tick({0, 0, 0, false, true});
        require(p.shots == shots + int(p.automatic()), "Held trigger");
    }
    Game g(maps);
    auto& p = g.state.player;
    require(p.ammo == std::array<int, 5>{643, 46, 14, 17, 34}, "Initial DOS inventory");
    p.owned = 255;
    auto equip = [&](int id) {
        const int from = p.weapon;
        Input select;
        select.weapon = id;
        g.tick(select);
        require(p.pendingGun == id && p.weapon == from, "Skipped weapon lowering");
        for (int tick = 0; tick < (weapons[from].lift + weapons[id].lift) * cycleTicks; ++tick)
            g.tick({});
        require(p.weapon == id && !p.raise && p.pendingGun < 0, "Incomplete weapon transition");
    };
    equip(2);
    p.toggleMode();
    equip(3);
    require(p.automatic(), "Shared fire mode");
    equip(2);
    require(!p.automatic(), "Lost fire mode");
    p.health = 45;
    g.floor().actors.push_back({{17.01, 16.5}, 19});
    g.tick({});
    require(p.health == 45, "Pickup across cell boundary");
    for (int tick = 0; tick < walkTicks; ++tick)
        g.tick({1});
    require(p.health == 70, "Medpack amount");
    p.zones.fill(25);
    p.readArmor();
    g.floor().actors.push_back({p.pose.pos, 22});
    g.tick({});
    require(std::all_of(p.zones.begin(), p.zones.end(), [](int n) { return n == 35; }), "Repair all zones");
}
}
void testFidelity(const Data& data) {
    masksAndSight(data);
    pivotContact(data);
    navigation();
    difficultyPickup(data);
    thresholdAndDrops();
    pendingCommands();
    doorLookup();
    movement();
    seekerSteps();
    enemiesAndArmor();
    weaponsAndPickups();
}
}
