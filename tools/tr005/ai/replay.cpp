// Diagnostic binary only. Drive the production AI directly, one DOS
// update per six substeps, without letting the player renderer advance.
#include "assets/data.h"
#include "simulation/game.h"
#include "simulation/sight.h"
#include "simulation/target.h"

#include <iostream>

namespace {
int units(double coord) {
    return int(std::lround(128 * coord));
}

int cfa(const tr::Actor& a, const tr::SpritePose& pic) {
    if (a.item < 14) return 0;
    const auto& file = pic.file;
    return (file[file.size() - 5] - '1') + ((a.item == 15 && file.find('X') != std::string::npos) ? 6 : 0);
}

void sample(const tr::Game& game, const tr::Actor& a, int index) {
    const auto& state = game.state;
    const int kind = a.item - 12;
    const auto pic = tr::monster(a, tr::dosPivot(state.player.pose), state.ticks);
    const auto& spec = tr::enemies.at(kind);
    const int height = kind == 1 ? tr::seekerHeight(a.seekerPhase()) : kind == 0 ? tr::flightHeight(a) : 0;
    const int timer = kind == 1                  ? a.seekerPhase()
                      : kind >= 2 && a.pose == 1 ? a.burst
                                                 : a.cooldown / tr::cycleTicks;
    const int recovery = kind == 0   ? 16 * a.attackFrame
                         : kind == 1 ? 0
                                     : spec.recovery - a.recovery / tr::cycleTicks;
    const int frame = kind == 1 ? a.seekerFrame() : pic.frame;
    const int mode = a.pose == 3                ? 1
                     : a.pose == 4              ? (frame == 6 ? 0 : 0x4000)
                     : a.pose == 5              ? (frame == 2 ? 0x1000 : 0x800)
                     : a.pose == 6              ? (frame == 4 ? 0 : 0x2000)
                     : kind >= 2 && a.pose == 1 ? 0x400
                     : kind >= 2 && kind < 6 && !a.walking()
                         ? (a.attackFrame == 1 || a.attackFrame == 3   ? 0x200
                            : a.attackFrame == 2 || a.attackFrame == 4 ? 0x100
                                                                       : 0)
                         : 0;
    std::cout << index << ' ' << kind << ' ' << units(a.pos.x) << ' ' << units(a.pos.y) << ' ' << height
              << ' ' << units(a.destination.x) << ' ' << units(a.destination.y) << ' '
              << tr::dosDirection(a.angle) << ' ' << a.hp << ' ' << bool(a.alarm) << ' ' << a.alerted << ' '
              << a.sighted << ' ' << (a.transformed && (a.pose != 4 || frame == 6)) << ' ' << mode << ' '
              << cfa(a, pic) << ' ' << frame << ' ' << pic.mirror << ' ' << timer << ' ' << recovery << ' '
              << (kind == 0 ? a.burst : 0) << ' ' << (kind == 0 ? a.flightHeading : 0) << ' '
              << (a.age == 0 && (a.pose == 1 || (a.item == 13 && a.pose == 3 && a.hp == 0))) << '\n';
}
}
int main(int argc, char** argv) {
    if (argc < 2) return 2;
    const auto levels = tr::loadLevels(tr::Data(argv[1]));
    if (argc == 3 && std::string(argv[2]) == "--cells") {
        for (int floor : {4, 13, 24, 32}) {
            tr::Game game(levels, floor);
            for (int y = 0; y < game.level().height; ++y)
                for (int x = 0; x < game.level().width; ++x) {
                    const auto& c = game.level().at(x, y);
                    std::cout << floor << ' ' << x << ' ' << y << ' ' << c.map1 << ' ' << c.flor << ' '
                              << tr::blocksShot(game, x, y) << '\n';
                }
        }
        return 0;
    }
    int floor, count, cycles, cells;
    unsigned seed;
    while (std::cin >> floor >> seed >> cycles >> cells >> count) {
        std::vector<tr::Level> copy{levels.at(floor - 1)};
        auto& map = copy.front();
        for (int i = 0; i < cells; ++i) {
            int x, y, raw, base, top;
            std::cin >> x >> y >> raw >> base >> top;
            auto& cell = map.cells.at(y * map.width + x);
            cell = {};
            cell.map1 = raw;
            if (raw && raw < 0x8000) {
                if ((raw >> 8) == (raw & 255))
                    cell.wall = 1;
                else {
                    cell.baseZ = base;
                    cell.topZ = top;
                    cell.cap = 1;
                    cell.side = 1;
                }
            }
            if (raw == 0x8003) {
                auto& flat = map.flats.at(3);
                flat.hp = 45;
                flat.flags = 1;
                flat.item = 0;
                flat.next = -1;
                auto object = flat;
                object.x = x + .5f;
                object.y = y + .5f;
                map.entities.push_back(object);
            }
            if ((raw >> 12) == 11) {
                cell.door = 1;
                cell.wall = 1;
            }
            if ((raw >> 12) == 13) {
                cell.diagonal = (raw >> 8) & 1;
                cell.wall = 1;
            }
        }
        tr::Game game(copy, 1);
        auto& everything = game.floor().actors;
        std::vector<tr::Actor*> actors;
        for (auto& actor : everything)
            if (actor.hostile()) {
                actor.gone = true;
                actors.push_back(&actor);
            }
        if (!count)
            for (auto a : actors)
                a->gone = false;
        else {
            actors.clear();
            const auto occupied = everything.size();
            everything.resize(occupied + count);
            for (int i = 0; i < count; ++i) {
                int k, x, y, az;
                std::cin >> k >> x >> y >> az;
                auto& actor = everything[occupied + i];
                actor.item = k + 12;
                actor.hp = tr::enemies.at(k).hp;
                actor.pos = {x / 128., y / 128.};
                actor.angle = (128 - az) * vortex::math::pi / 256.;
                actors.push_back(&actor);
            }
        }
        game.state.startRandom(seed);
        auto& p = game.state.player;
        for (int cycle = 0; cycle < cycles; ++cycle) {
            int x, y, angle, z, shot, target, doorX, doorY, phase;
            std::cin >> x >> y >> angle >> z >> shot >> target >> doorX >> doorY >> phase;
            const auto d = tr::dosDisplacement(angle + 256, 30);
            p.pose = {{x / 128. - d.x, y / 128. - d.y}, (128 - angle) * vortex::math::pi / 256.};
            p.fallOffset = z - 60 - map.supportZ(map.at(int(p.pose.pos.x), int(p.pose.pos.y)));
            if (shot == -2) {
                for (auto& actor : everything)
                    if (actor.destructible() && actor.pos.x == 47.5 && actor.pos.y == 40.5)
                        game.wound(actor, 45);
            }
            if (shot == -1) game.attack();
            if (doorX >= 0) {
                for (auto& panel : game.floor().doors)
                    if (panel.index == doorY * map.width + doorX)
                        panel.motion = {tr::doorTicks, unsigned(std::abs(phase)) * tr::cycleTicks, phase > 0};
            }
            game.sounds.clear();
            if (shot > 0) game.wound(*actors.at(target), shot);
            const auto contacts = [&] {
                return std::count_if(actors.begin(), actors.end(),
                                     [](const auto* a) { return a->item == 13 && a->pose == 3 && !a->hp; });
            };
            const int prior = contacts();
            for (int t = 0; t < tr::cycleTicks; ++t) {
                ++game.state.ticks;
                game.think();
            }
            std::cout << game.state.randomDraws << ' ' << game.state.random << ' ' << p.health << ' '
                      << p.score;
            for (int n : p.zones)
                std::cout << ' ' << n;
            for (int i = 0; i < 7; ++i) {
                if (i == 1) {
                    std::cout << ' ' << (contacts() - prior);
                    continue;
                }
                const int cue = tr::enemies[i].attack;
                auto sound = map.sounds.find(cue);
                std::cout << ' '
                          << (sound == map.sounds.end()
                                  ? -1
                                  : std::count(game.sounds.begin(), game.sounds.end(), sound->second));
            }
            std::cout << '\n';
            for (std::size_t i = 0; i < actors.size(); ++i)
                if (count || actors[i]->alarm) sample(game, *actors[i], int(i));
            std::cout << "-1\n";
        }
    }
}
