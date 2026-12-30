#include "simulation/game.h"
#include "simulation/sight.h"
#include "simulation/dos_angles.h"
#include "simulation/target.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <string>
#include <string_view>
#include <vector>

namespace tr {
namespace {
// INT 1Ch, six substeps per DOS cycle. A single actor retained in its own
// map. The seed includes the one word already consumed at the elevator.
struct Encounter {
    int floor, x, y, ax, ay;
    std::uint32_t initialRandom, finalRandom;
    std::string_view frames;
    int firstAttack;
    std::array<int, 10> zones;
};

constexpr Encounter traces[] = {
    {4,
     7872,
     448,
     7360,
     448,
     0x147b9acb,
     0xcd15bf53,
     "0211110000005000000000000011134444444444444444",
     13,
     {60, 85, 85, 120, 60, 60, 75, 75, 90, 90}},
    {4,
     704,
     448,
     192,
     448,
     0xce725141,
     0xb316bb29,
     "0123456789A0123456789AAAAAAAAAAAAAAAAAAAAAAAAA",
     23,
     {60, 85, 85, 120, 60, 25, 75, 75, 90, 90}},
    {13,
     6976,
     4416,
     7488,
     4416,
     0xce725141,
     0x54d42205,
     "2222222267898989989998762222222222678989899989",
     11,
     {48, 58, 85, 120, 26, 60, 75, 75, 90, 90}},
    {13,
     9024,
     3264,
     9024,
     2752,
     0x886907b7,
     0x4bf07c4f,
     "2222222267898989876202222222222222222222222222",
     11,
     {60, 85, 58, 120, 60, 60, 75, 75, 90, 90}},
    {24,
     6848,
     5696,
     7360,
     5696,
     0x886907b7,
     0x24fb4f3f,
     "22222222226789899898987622222222222222222222222",
     13,
     {60, 85, 58, 120, 60, 60, 43, 75, 90, 90}},
    {24,
     6208,
     2880,
     6208,
     2368,
     0x4185bdd3,
     0x1220f23b,
     "22222222222267899898999898762022222222226998989",
     15,
     {60, 85, 56, 113, 60, 60, 75, 13, 90, 90}},
    {32,
     6208,
     6976,
     6208,
     6464,
     0x147b9acb,
     0x452e5127,
     "01234501234501234501234534534534543210012345012",
     25,
     {60, 85, 85, 93, 60, 60, 75, 75, 90, 90}},
};

void check(bool passed, const char* field, int kind, int cycle) {
    if (!passed)
        throw std::runtime_error(std::string(enemies[kind].name) + " cycle " + std::to_string(cycle) + " " +
                                 field);
}

void checkFlight(const Actor& actor, int cycle) {
    constexpr int heading[] = {0,   31,  55,  73,  86,  96,  103, 109, 113, 116, 118, 120, 120, 120, 120, 120,
                               120, 120, 122, 122, 122, 122, 122, 122, 122, 122, 124, 124, 124, 124, 124, 126,
                               126, 126, 126, 128, 128, 128, 130, 130, 132, 132, 134, 136, 136, 138};
    check(dosDirection(actor.angle) == heading[cycle - 1], "steering", 0, cycle);
    if (cycle >= 13)
        check(actor.destination.x * 128 == 8384 && actor.destination.y * 128 == 448, "evasion", 0, cycle);
    if (cycle == 26)
        check(actor.pos.x * 128 == 7828 && actor.pos.y * 128 == 477, "player crossing", 0, cycle);
    if (cycle == 45) check(actor.pos.x * 128 == 8296 && actor.pos.y * 128 == 474, "end of flight", 0, cycle);
    if (cycle == 13 || cycle == 28 || cycle == 29)
        check(actor.cooldown == (cycle == 29 ? 3 : 4) * cycleTicks, "flight cooldown", 0, cycle);
    if (cycle >= 22) check(flightHeight(actor) == 48, "flight height", 0, cycle);
}

Actor& isolate(Game& game, int kind) {
    const auto& trace = traces[kind];
    auto& p = game.state.player;
    p.pose = {{trace.x / 128., trace.y / 128.},
              std::atan2(double(trace.ay - trace.y), double(trace.ax - trace.x))};
    game.previous = p.pose;
    game.state.random = trace.initialRandom;
    auto& actors = game.floor().actors;
    const auto it = std::find_if(actors.begin(), actors.end(), [&](const Actor& a) {
        return a.item == kind + 12 && a.pos.x * 128 == trace.ax && a.pos.y * 128 == trace.ay;
    });
    check(it != actors.end(), "missing placement", kind, 0);
    for (auto& other : actors)
        if (&other != &*it && other.hostile()) other.gone = true;
    return *it;
}

void deathLight(const std::vector<Level>& levels, int kind) {
    // Controlled fatal update, independent of the spark created by the weapon.
    constexpr int limits[] = {146, 140, 138, 138, 135, 135, 134};
    Game game(levels, traces[kind].floor);
    auto& actor = isolate(game, kind);
    actor.pose = 3;
    actor.hp = -300;
    const int duration = (limits[kind] & 127) * cycleTicks;
    const auto& lights = game.state.impacts;
    for (int step = 1; step <= cycleTicks + duration; ++step) {
        game.tick({});
        const int remaining = duration + cycleTicks - step;
        if (step < cycleTicks || !remaining)
            check(lights.empty(), "death light phase", kind, step);
        else
            check(lights.size() == 1 && lights[0].radius == 300 && lights[0].ticks == remaining &&
                      lights[0].pos.x == actor.pos.x && lights[0].pos.y == actor.pos.y,
                  "death light anchor or duration", kind, step);
    }
}

void run(const std::vector<Level>& levels, int kind, int difficulty) {
    const auto& trace = traces[kind];
    const auto& spec = enemies[kind];
    Game game(levels, trace.floor, difficulty);
    const auto& actor = isolate(game, kind);
    const auto& p = game.state.player;
    const auto& cue = game.level().sounds.at(kind == 1 ? spec.death : spec.attack);
    int firstAttack = 0;
    for (std::size_t i = 0; i < trace.frames.size(); ++i) {
        const int cycle = int(i) + 1;
        for (int tick = 0; tick < cycleTicks; ++tick)
            game.tick({});
        if (!firstAttack && std::find(game.sounds.begin(), game.sounds.end(), cue) != game.sounds.end())
            firstAttack = cycle;
        check(actor.alerted && actor.alarm && p.health == 100, "activation or health", kind, cycle);
        // After contacting the player, the Seeker record retains frame 10
        // while the independent explosion is already being drawn.
        const int frame =
            kind == 1 ? actor.seekerFrame() : monster(actor, dosPivot(p.pose), game.state.ticks).frame;
        check(frame == (trace.frames[i] == 'A' ? 10 : trace.frames[i] - '0'), "animation", kind, cycle);
        if (!kind) checkFlight(actor, cycle);
        if (kind == 1 && cycle >= 23) {
            constexpr int after[] = {2, 1, 0, 0,  0,  0,  0,  0,  0,  0,  0,  1,
                                     3, 5, 8, 11, 13, 14, 14, 14, 13, 12, 10, 9};
            check(actor.seekerPhase() == cycle - 1 && seekerHeight(actor.seekerPhase()) == after[cycle - 23],
                  "spent record", kind, cycle);
            check(flightHeight(actor) == 2 && actor.gone == (cycle >= 30) &&
                      actor.age == std::min(cycle - 23, 12) * cycleTicks,
                  "explosion height or light age", kind, cycle);
        }
        if (kind >= 2) {
            check(actor.pos.x * 128 == trace.ax && actor.pos.y * 128 == trace.ay && !actor.destination.x,
                  "stationary attack", kind, cycle);
            const int heading = trace.ay == trace.y ? 384 : 0;
            check(dosDirection(actor.angle) == (cycle == 1 ? 280 : heading), "orientation", kind, cycle);
            check(actor.recovery == int(i % spec.recovery) * cycleTicks, "recovery phase", kind, cycle);
        }
    }
    const int count = int(trace.frames.size());
    check(firstAttack == trace.firstAttack, "first shot or contact", kind, count);
    check(p.zones == trace.zones && game.state.random == trace.finalRandom, "armor or random stream", kind,
          count);
}

void arrival(const std::vector<Level>& levels) {
    // Two full-table captures at pulses 952/954 on floor 24. Actor 16
    // lands on a waypoint with no cooldown but is still in frame 8.
    Game game(levels, 24);
    auto& p = game.state.player;
    p.pose = {{6208. / 128, 2880. / 128}, -vortex::math::pi / 2};
    game.previous = p.pose;
    game.state.random = 0x6eca5b13;
    const auto& actors = game.floor().actors;
    const auto mark = std::find_if(actors.begin(), actors.end(), [](const auto& a) {
        return a.item == 16 && a.pos.x * 128 == 6848 && a.pos.y * 128 == 2496;
    });
    check(mark != actors.end(), "missing waypoint actor", 4, 0);
    for (int step = 1; step <= 44; ++step) {
        for (int t = 0; t < cycleTicks; ++t)
            game.tick({});
        if (step < 43) continue;
        check(mark->pos.x * 128 == (step == 43 ? 6221 : 6208) &&
                  mark->pos.y * 128 == (step == 43 ? 2614 : 2624),
              "waypoint approach", 4, step);
        check(monster(*mark, dosPivot(p.pose), game.state.ticks).frame == step - 36 && !mark->burst &&
                  !mark->cooldown && game.state.random == 0x8d0e8927 &&
                  dosDirection(mark->angle) == (step == 43 ? 421 : 509),
              "attack before the stride ends", 4, step);
    }
}

void corner(const std::vector<Level>& levels) {
    // Independent capture of both floor 24 actors. The Seeker clears the
    // 1313h corner along X and can advance along Y at X = 6040.
    Game game(levels, 24);
    auto& p = game.state.player;
    p.pose = {{6208. / 128, 2880. / 128}, -vortex::math::pi / 2};
    game.previous = p.pose;
    game.state.random = 0xde3344f1;
    const auto& actors = game.floor().actors;
    const auto seeker = std::find_if(actors.begin(), actors.end(), [](const auto& a) {
        return a.item == 13 && a.pos.x * 128 == 5696 && a.pos.y * 128 == 2112;
    });
    check(seeker != actors.end(), "missing corner actor", 1, 0);
    for (int step = 1; step <= 46; ++step) {
        for (int t = 0; t < cycleTicks; ++t)
            game.tick({});
        const int x =
            5696 + 19 * std::min(step - 1, 17) + 3 * std::max(0, step - 18) + std::max(0, step - 38);
        const int y = 2112 + 19 * (std::clamp(step - 18, 0, 2) + std::max(0, step - 24));
        check(seeker->pos.x * 128 == x && seeker->pos.y * 128 == y && seeker->alerted == (step >= 19),
              "corner approach", 1, step);
    }
}

void simultaneous(const std::vector<Level>& levels) {
    // At draw nine the value 193 interrupts actor 43's walking cycle.
    // The following alternating poses change the RNG cursor for the boss.
    Game game(levels, 32);
    auto& p = game.state.player;
    p.pose = {{6208. / 128, 6976. / 128}, -vortex::math::pi / 2};
    game.previous = p.pose;
    game.state.random = 0x28c11189;
    const auto& actors = game.floor().actors;
    const auto guard = std::find_if(actors.begin(), actors.end(), [](const auto& a) {
        return a.item == 17 && a.pos.x * 128 == 4928 && a.pos.y * 128 == 5952;
    });
    check(guard != actors.end(), "missing interrupted guard", 5, 0);
    for (int step = 1; step <= 47; ++step) {
        for (int t = 0; t < cycleTicks; ++t)
            game.tick({});
        if (step != 22 && step != 23) continue;
        check(guard->pos.x * 128 == (step == 22 ? 5115 : 5132) && guard->pos.y * 128 == 5952 &&
                  !guard->alerted && dosDirection(guard->angle) == 127 &&
                  monster(*guard, dosPivot(p.pose), game.state.ticks).frame == step - 19,
              "interrupted stride", 5, step);
        check(game.state.random == (step == 22 ? 0xe9e14d9du : 0x2873a499u), "shared RNG", 6, step);
    }
    constexpr std::array<int, 10> zones{38, 85, 85, 107, 60, 60, 0, 75, 90, 51};
    check(game.state.random == 0xe8a48901u && p.health == 30 && p.zones == zones, "shared damage and armor",
          6, 47);
}

// Independent seeds and complete, populated encounters. hash.py folds
// the DOS side of pairs.py, stopping after the first lethal player tick.
// A spent slot has no living actor sprite, just a separate explosion.
void populated(const std::vector<Level>& levels) {
    constexpr std::uint32_t expected[] = {0x0498530fu, 0x92e2dad3u, 0x52174eceu, 0xab01f9aau,
                                          0xa17b0fabu, 0xfcd0f5c3u, 0xd7c833adu};
    for (int kind = 0; kind < 7; ++kind) {
        const auto& t = traces[kind];
        Game game(levels, t.floor);
        auto& p = game.state.player;
        p.pose = {{t.x / 128., t.y / 128.}, std::atan2(double(t.ay - t.y), double(t.ax - t.x))};
        game.state.startRandom(0x51417u + 0x1081u * kind);
        std::uint32_t hash = 2166136261u;
        auto fold = [&](std::uint32_t value) {
            hash = (hash ^ value) * 16777619u;
        };
        const int length = kind == 6 ? 112 : 160;
        for (int cycle = 1; cycle <= length; ++cycle) {
            for (int sub = 0; sub < cycleTicks; ++sub)
                game.tick({});
            int index = 0;
            for (const auto& a : game.floor().actors) {
                if (a.item < 12 || a.item > 18) continue;
                const int number = index++;
                if (!a.alarm) continue;
                const bool dead = a.pose == 3;
                fold(number);
                fold(a.item - 12);
                fold(dead);
                if (dead) continue;
                fold(int(a.pos.x * 128));
                fold(int(a.pos.y * 128));
                fold(a.item < 14 ? flightHeight(a) : 0);
                fold(int(a.destination.x * 128));
                fold(int(a.destination.y * 128));
                fold(dosDirection(a.angle));
                fold(a.hp);
                fold(a.alerted);
                fold(a.sighted);
                fold(monster(a, dosPivot(p.pose), game.state.ticks).frame);
                fold(a.item == 13                  ? a.seekerPhase()
                     : a.item >= 14 && a.pose == 1 ? a.burst
                                                   : a.cooldown / cycleTicks);
                fold(a.item == 12   ? 16 * a.attackFrame
                     : a.item == 13 ? 0
                                    : enemies[a.item - 12].recovery - a.recovery / cycleTicks);
            }
            fold(game.state.randomDraws);
            fold(game.state.random);
            fold(p.health);
            fold(p.score);
            for (int zone : p.zones)
                fold(zone);
        }
        check(hash == expected[kind], "populated actor and damage history", kind, length);
    }
}

void sightChanges(const std::vector<Level>& levels) {
    // At 2B41h the effective base changes with the original box scale.
    for (int floor : {4, 32}) {
        // Repeat the same B001h panel at both scales, even on the
        // final map, where no sliding door is placed in the campaign.
        std::vector<Level> copy{levels.at(floor - 1)};
        auto& map = copy.front();
        constexpr int x = 47, y = 40;
        const int index = y * map.width + x;
        auto& cell = map.cells.at(index);
        cell = {};
        cell.wall = 1;
        cell.door = 0;
        cell.map1 = 0xb001;
        Game game(copy);
        auto& doors = game.floor().doors;
        auto& door =
            *std::find_if(doors.begin(), doors.end(), [&](const Door& d) { return d.index == index; });
        for (int phase = 0; phase <= 7; ++phase) {
            door.motion = {doorTicks, unsigned(phase) * cycleTicks, true};
            check(blocksShot(game, x, y) == (phase < (floor == 4 ? 3 : 2)), "door phase", 0, phase);
        }
    }
    Game game(levels, 4);
    int slots = 0;
    for (auto& a : game.floor().actors) {
        const int x = int(a.pos.x), y = int(a.pos.y);
        if (game.level().at(x, y).map1 != 0x800b) continue;
        check(a.item == 7 && blocksShot(game, x, y), "flat register", 0, slots);
        a.gone = true;
        check(!blocksShot(game, x, y), "collected flat", 0, slots);
        ++slots;
    }
    check(slots == 5, "unexpected dropped-ammunition placement count", 0, slots);
    auto& flight = isolate(game, 0);
    flight.alarm = 1;
    flight.pose = 2;
    flight.age = 0;
    for (int i = 0; i < 2 * cycleTicks; ++i)
        game.tick({});
    check(flight.pose == 2 && flight.age == 2 * cycleTicks, "Skimmer spark age", 0, 2);
    game.tick({});
    check(flight.pose == 0, "Skimmer spark expiry", 0, 3);
}

void recovery(const std::vector<Level>& levels) {
    // Same 2,830 signed HP inputs as 3763h in tools/tr004/ai/rules.py.
    // The test before the two increments permits maximum + 1.
    for (int kind = 2; kind < 7; ++kind) {
        const auto& spec = enemies[kind];
        Game game(levels, traces[kind].floor);
        auto& actor = isolate(game, kind);
        const auto initial = actor;
        for (int hp = spec.lethal; hp <= spec.hp; ++hp) {
            actor = initial;
            actor.hp = hp;
            actor.pose = hp < 0 ? 5 : 0;
            actor.alarm = 1;
            actor.cooldown = 20 * cycleTicks;
            actor.recovery = (spec.recovery - 1) * cycleTicks;
            for (int i = 0; i < cycleTicks; ++i)
                game.tick({});
            const int pose = hp < -2 ? 5 : hp < 0 ? 6 : 0;
            check(actor.hp == (hp < spec.hp ? hp + 2 : hp) && actor.pose == pose && !actor.recovery &&
                      actor.cooldown == 19 * cycleTicks,
                  "recovery above the lethal threshold", kind, hp - spec.lethal);
        }
    }
}
} // namespace

void testEncounters(const Data& data) {
    std::uint32_t tableHash = 2166136261u;
    for (const int value : dosSine)
        tableHash = (tableHash ^ std::uint16_t(value)) * 16777619u;
    if (tableHash != 0x347f0b57u) throw std::runtime_error("DOS 6DD0h sine/cosine table");
    const auto levels = loadLevels(data);
    arrival(levels);
    corner(levels);
    simultaneous(levels);
    recovery(levels);
    populated(levels);
    sightChanges(levels);
    for (int kind = 0; kind < 7; ++kind)
        deathLight(levels, kind);
    for (int difficulty = 0; difficulty < 3; ++difficulty)
        for (int kind = 0; kind < 7; ++kind)
            run(levels, kind, difficulty);
}
} // namespace tr
