#include "assets/data.h"
#include "simulation/game.h"
#include "simulation/dos_angles.h"
#include "simulation/target.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <iostream>
#include <stdexcept>

namespace {
int timer(const tr::Actor& a) {
    if (a.item == 13) return a.seekerPhase();
    return a.item >= 14 && a.pose == 1 ? a.burst : a.cooldown / tr::cycleTicks;
}

void group(const tr::Game& game) {
    int number = 0;
    for (const auto& actor : game.floor().actors) {
        if (actor.item < 12 || actor.item > 18) continue;
        if (actor.alarm) {
            const auto eye = tr::dosPivot(game.state.player.pose);
            const auto pose = tr::monster(actor, eye, game.state.ticks);
            std::cout << number << ' ' << actor.item - 12 << ' ' << std::lround(128 * actor.pos.x) << ' '
                      << std::lround(128 * actor.pos.y) << ' ' << std::lround(128 * actor.destination.x)
                      << ' ' << std::lround(128 * actor.destination.y) << ' ' << actor.alerted << ' '
                      << tr::dosDirection(actor.angle) << ' ' << pose.frame << ' ' << timer(actor) << ' '
                      << (actor.item >= 14 && actor.pose == 1) << '\n';
        }
        ++number;
    }
}
} // namespace

int main(int argc, char** argv) {
    if (argc != 2) return 2;
    const auto levels = tr::loadLevels(tr::Data(argv[1]));
    int kind, floor, x, y, ax, ay, solo, difficulty, snapshot;
    std::uint32_t seed;
    while (std::cin >> kind >> floor >> x >> y >> ax >> ay >> solo >> seed >> difficulty >> snapshot) {
        tr::Game game(levels, floor, difficulty);
        auto& world = game.floor();
        auto& player = game.state.player;
        player.pose = {{x / 128., y / 128.}, std::atan2(double(ay - y), double(ax - x))};
        game.previous = player.pose;
        game.state.random = seed;
        const auto find = std::find_if(world.actors.begin(), world.actors.end(), [=](const auto& a) {
            return a.item == kind + 12 && a.pos.x * 128 == ax && a.pos.y * 128 == ay;
        });
        if (find == world.actors.end()) throw std::runtime_error("Actor missing");
        auto& a = *find;
        if (solo)
            for (auto& other : world.actors)
                if (&other != &a && other.hostile()) other.gone = true;
        for (int step = 1; step <= 47; ++step) {
            for (int t = 0; t < tr::cycleTicks; ++t)
                game.tick({});
            if (snapshot) {
                if (step == snapshot) {
                    group(game);
                    break;
                }
                continue;
            }
            const auto pose = tr::monster(a, tr::dosPivot(player.pose), game.state.ticks);
            // Compare the actor record, including the final contact frame.
            // The Seeker explosion is an independent sprite in DOS.
            const int z = kind == 1 ? tr::seekerHeight(a.seekerPhase()) : kind == 0 ? tr::flightHeight(a) : 0;
            const int frame = kind == 1 ? a.seekerFrame() : pose.frame;
            const int recovery = kind == 0   ? 16 * a.attackFrame
                                 : kind == 1 ? 0
                                             : tr::enemies[kind].recovery - a.recovery / tr::cycleTicks;
            std::cout << std::lround(128 * a.pos.x) << ' ' << std::lround(128 * a.pos.y) << ' ' << z << ' '
                      << std::lround(128 * a.destination.x) << ' ' << std::lround(128 * a.destination.y)
                      << ' ' << tr::dosDirection(a.angle) << ' ' << a.targetable() << ' ' << a.alerted << ' '
                      << (a.item >= 14 && a.pose == 1) << ' ' << frame << ' ' << timer(a) << ' ' << recovery
                      << ' ' << game.state.random << ' ' << player.health;
            for (const int zone : player.zones)
                std::cout << ' ' << zone;
            std::cout << '\n';
        }
    }
}
