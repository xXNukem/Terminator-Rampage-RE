#include "persistence/save.h"
#include "simulation/game.h"
#include "visual.h"

#include <vortex/core/geometry/segment.h>
#include <vortex/core/math/constants.h>

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <optional>
#include <stdexcept>
#include <string>
#include <system_error>
#include <vector>

namespace tr {
namespace {

namespace fs = std::filesystem;

// The active run resumes from disk. A second instance follows the same inputs
// continuously. Comparing their full native saves checks all floors and RNG state.
class Continuation {
    fs::path directory;
    std::optional<Game> original;
    int remaining = 0;
    int completed = 0;

    static Bytes bytes(const fs::path& file) {
        std::ifstream input(file, std::ios::binary);
        if (!input) throw std::runtime_error("Cannot read campaign save");
        Bytes result{std::istreambuf_iterator<char>(input), {}};
        if (result.empty() || input.bad()) throw std::runtime_error("Short campaign save");
        return result;
    }

    void compare(const Game& restored) {
        const auto first = directory / "continuous.sav";
        const auto next = directory / "restored.sav";
        save(*original, first);
        save(restored, next);
        if (bytes(first) != bytes(next)) throw std::runtime_error("Campaign diverged after restoring");
    }

public:
    Continuation() {
        directory =
            fs::temp_directory_path() /
            ("tr-campaign-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
        if (!fs::create_directory(directory)) throw std::runtime_error("Cannot reserve campaign directory");
    }
    Continuation(const Continuation&) = delete;
    Continuation& operator=(const Continuation&) = delete;
    ~Continuation() {
        std::error_code error;
        for (auto file : {"original.sav", "continuous.sav", "restored.sav"})
            fs::remove(directory / file, error);
        fs::remove(directory, error);
    }

    void restore(Game& game) {
        if (original) throw std::runtime_error("Overlapping campaign saves");
        const auto slot = directory / "original.sav";
        original.emplace(game);
        save(game, slot);
        load(game, slot);
        compare(game);
        remaining = 600;
    }

    void advance(const Game& game, Input input) {
        if (!original) return;
        original->tick(input);
        if (--remaining > 0) return;
        compare(game);
        original.reset();
        ++completed;
        std::cout << "Restored campaign verified at tick " << game.state.ticks << '\n';
    }

    int count() const { return completed; }
};

// Omniscient test driver. The only state transitions are Game::tick(Input)
// and restoring a snapshot through the public native save API.
class Campaign {
    Game game;
    Observer observe;
    Continuation continuation;
    const int difficulty;
    const bool uniform;
    int hitsTaken = 0;
    int coverRuns = 0;

    void advance(Input input) {
        input.uniformMovement = uniform;
        const auto health = player().health;
        const auto armor = player().armor;
        game.tick(input);
        if (game.state.difficulty != difficulty || player().invulnerable || player().unlimited)
            check(false, "Difficulty or damage changed");
        if (player().health < health || player().armor < armor) ++hitsTaken;
        continuation.advance(game, input);
        if (observe) observe(game);
    }
    int opened = 0;
    int steps = 0;
    int transitions = 0;
    bool lockChecked = false;
    std::uint64_t revision = 0;
    std::vector<vortex::Segment> walls;

    const Level& map() const { return game.level(); }
    const Player& player() const { return game.state.player; }
    int cell(Point p) const { return static_cast<int>(p.x) + static_cast<int>(p.y) * map().width; }
    Point center(int k) const {
        const int row = k / map().width;
        return {k % map().width + 0.5, row + 0.5};
    }

    void check(bool valid, const std::string& issue) const {
        if (valid) return;
        const auto p = player().pose.pos;
        throw std::runtime_error("Campaign " + std::to_string(game.state.number) + " at " +
                                 std::to_string(p.x) + "," + std::to_string(p.y) + " - " + issue);
    }

    Input face(Point target) const {
        const auto& pose = player().pose;
        Input input;
        input.turn = std::atan2(target.y - pose.pos.y, target.x - pose.pos.x) - pose.angle;
        return input;
    }

    void use(int target) {
        auto action = face(center(target));
        action.use = true;
        advance(action);
    }

    const Actor* threat(const std::vector<const Actor*>& hidden = {}) {
        if (revision != game.revision) {
            revision = game.revision;
            walls.clear();
            for (const auto& face : game.faces)
                walls.push_back(face.line);
        }
        const auto p = player().pose.pos;
        const Actor* nearest = nullptr;
        double best = 100;
        // Preserve ammunition before assembly. With the V-TEC, engage
        // around the activation distance of the enemy AI.
        const double range = player().parts == allParts ? 15 : 7;
        for (const auto& actor : game.floor().actors) {
            if (!actor.hostile() && !(map().number == 32 && actor.targetable())) continue;
            if (!actor.sighted || std::find(hidden.begin(), hidden.end(), &actor) != hidden.end()) continue;
            const auto q = actor.pos;
            const double distance = std::hypot(q.x - p.x, q.y - p.y);
            if (distance > (actor.item == 18 ? 13 : range)) continue;
            const auto& spec = enemies.at(actor.item - 12);
            const double soon = actor.alarm ? std::min(actor.cooldown, 90) : 50;
            double priority = distance + 0.25 * soon + (distance > spec.reach ? 12 : 0);
            if (actor.item == 13) priority = distance * 1.4;
            if (actor.item == 18) priority = 40;
            if (priority >= best) continue;
            if (!game.visible(p, q) || !vortex::unobstructed(walls, p, q)) continue;
            nearest = &actor;
            best = priority;
        }
        return nearest;
    }

    int selectWeapon() const {
        const auto& p = player();
        if (p.owned & (1 << 7)) return 7;
        for (int id : {5, 3, 4, 2, 1, 0}) {
            if ((p.owned & (1 << id)) && p.ammo.at(weapons[id].ammo) > 0) return id;
        }
        return -1;
    }

    Input aim(const Actor& actor, int weapon) const {
        auto action = face(actor.pos);
        const auto& p = player();
        // Conserve charge against light targets and use 200 W against heavy armor.
        const auto& spec = enemies.at(actor.item - 12);
        const int power = actor.item >= 16 ? 4 : std::min(4, (actor.hp + spec.defense) / 50 + 1);
        if (p.weapon != weapon || (weapon == 7 && p.power != power)) {
            action.weapon = weapon;
        } else {
            // Release the trigger between shots, including semiautomatic weapons.
            action.fire =
                !p.trigger && !p.raise && p.cooldown <= 1 && (weapon != 7 || p.energy >= power * 50);
        }
        return action;
    }

    // Cover exactly 128 * 6 units with full digital inputs. The high word
    // of IMUL loses one unit on positive axes. Use a short strafe to trim
    // the distance without crossing the next cell's centre.
    struct Stride {
        double direction;
        bool shortStride;
        int length() const { return shortStride ? 12 : 14; }
    };
    Stride stride(Point goal) const {
        const auto start = player().pose.pos;
        const auto angle = std::atan2(goal.y - start.y, goal.x - start.x);
        return {angle, uniform || goal.x - start.x + goal.y - start.y > 0};
    }
    void forward(Stride step, int tick) {
        // +8*74 +2*49 +2*39 or -11*75 +3*19
        const bool strafe = step.shortStride ? tick >= 10 : tick >= 8 && tick < 11;
        Input action;
        action.turn = step.direction - player().pose.angle;
        if (uniform) {
            // Eight runs, two walks and two symmetric diagonal steps
            // cover exactly one cell (8*75 + 2*50 + 2*34 = 128*6).
            action.run = tick < 8;
            action.forward = 1;
            if (tick >= 10) {
                action.right = tick == 10 ? 1 : -1;
                action.turn += action.right * (vortex::math::pi / 4 - std::acos(34. / 50.));
            }
        } else if (strafe) {
            action.turn += step.shortStride ? vortex::math::pi / 2 : -vortex::math::pi / 2;
            action.right = 1;
            action.run = step.shortStride;
        } else {
            action.forward = 1;
            action.run = !step.shortStride || tick < 8;
        }
        advance(action);
    }

    // Try nearby cover along a straight corridor, then return to the same
    // firing position after charging. The Meta-Node can follow the player.
    void cover(std::size_t boss) {
        const auto start = player().pose.pos;
        // A whole-tile retreat from a half-step can finish inside the
        // collision margin even when the destination cell is clear.
        if (std::abs(start.x - int(start.x) - .5) > .001 || std::abs(start.y - int(start.y) - .5) > .001)
            return;
        const auto exposed = [&](Point p) {
            return game.visible(game.floor().actors.at(boss).pos, p);
        };
        for (int span = 1; span <= 5; ++span) {
            for (auto delta : {Point{-1, 0}, Point{1, 0}, Point{0, -1}, Point{0, 1}}) {
                if (delta.x && std::abs(start.y - int(start.y) - .5) > .001) continue;
                if (delta.y && std::abs(start.x - int(start.x) - .5) > .001) continue;
                const Point edge{start.x + span * delta.x, start.y + span * delta.y};
                if (!game.clear(int(edge.x), int(edge.y)) || !game.visible(start, edge) || exposed(edge))
                    continue;
                const auto move = [&](Point goal) {
                    const auto travel = stride(goal);
                    for (int tick = 0; tick < travel.length() * span; ++tick)
                        forward(travel, tick % travel.length());
                    const auto p = player().pose.pos;
                    check(std::hypot(p.x - goal.x, p.y - goal.y) < .002, "Cannot take cover");
                };
                move(edge);
                for (int i = 0; i < tickRate * 10 && player().energy < 980 && !exposed(edge); ++i)
                    advance({});
                move(start);
                ++coverRuns;
                return;
            }
        }
    }

    void fight() {
        std::vector<const Actor*> hidden;
        int misses = 0;
        const int limit = int(tickRate * (map().number == 32 ? 110 : 10));
        const int reserve = map().number == 32 ? 900 : 800;
        for (int tick = 0; tick < limit; ++tick) {
            check(player().health > 0, "Defeated");
            const auto* actor = threat(hidden);
            if (!actor) {
                if (!hidden.empty()) return;
                if (player().weapon != 7 || player().energy >= reserve) return;
                // Keep moving if an unseen attacker can hit this square.
                const auto p = player().pose.pos;
                if (player().hurt ||
                    std::any_of(game.floor().actors.begin(), game.floor().actors.end(),
                                [&](const Actor& enemy) {
                                    return enemy.hostile() && (enemy.pose == 1 || enemy.burst) &&
                                           std::hypot(enemy.pos.x - p.x, enemy.pos.y - p.y) < 10;
                                }))
                    return;
                advance({});
                continue;
            }
            const auto id = std::size_t(actor - game.floor().actors.data());
            if (actor->item == 18 && player().energy < 200) cover(id);
            const int choice = selectWeapon();
            if (choice == -1) return;
            auto action = aim(game.floor().actors.at(id), choice);
            // Turn first and wait for a positive sight or a destructible
            // obstruction. Reconsider obscured actors after moving.
            if (action.fire && !game.aimTarget()) {
                action.fire = false;
                if (++misses >= 3) {
                    hidden.push_back(actor);
                    misses = 0;
                }
            }
            const auto shots = player().shots;
            const auto hits = player().hits;
            advance(action);
            if (game.state.won) return;
            if (player().shots != shots) {
                if (hits == player().hits && ++misses >= 2) return;
                if (hits != player().hits) misses = 0;
            }
        }
    }

    void step(int target) {
        fight();
        if (game.state.won) return;
        const auto goal = center(target);
        if (map().cells[target].door >= 0 && !game.clear(int(goal.x), int(goal.y))) {
            use(target);
            for (unsigned tick = 0; tick < doorTicks && !game.clear(int(goal.x), int(goal.y)); ++tick)
                advance({});
            check(game.clear(int(goal.x), int(goal.y)), "Door stayed closed");
            ++opened;
        }

        const auto travel = stride(goal);
        const int total = travel.length();
        for (int tick = 0; tick < total; ++tick) {
            if (tick == total / 2 || tick == total - 2) fight();
            if (game.state.won) return;
            // A moving enemy can occupy the path between input samples.
            // Engage it or wait for it to clear before retrying that step.
            const auto prior = player().pose.pos;
            for (int attempt = 0;; ++attempt) {
                forward(travel, tick);
                if (prior.x != player().pose.pos.x || prior.y != player().pose.pos.y) break;
                check(attempt < 2 * cycleTicks, "Occupied path");
                fight();
                if (game.state.won) return;
            }
        }
        const auto pos = player().pose.pos;
        check(player().health > 0, "Defeated while moving");
        check(std::hypot(pos.x - goal.x, pos.y - goal.y) < 0.002,
              "Blocked on the way to " + std::to_string(int(goal.x)) + "," + std::to_string(int(goal.y)));
        ++steps;
    }

    // Test-only breadth-first search, distinct from the runtime actor decisions.
    // Predecessors are needed to reconstruct a short sequence of input events.
    template <class Goal> int walk(Goal goal, bool stopBefore, bool optional = false) {
        const int start = cell(player().pose.pos);
        const auto& cells = map().cells;
        std::vector<int> parent(cells.size(), -1);
        for (const auto& entry : map().entities) {
            if (!entry.item && (entry.flags & 1)) parent[cell({entry.x, entry.y})] = -2;
        }
        parent[start] = start;
        std::vector<int> queue{start};
        const int width = map().width;
        int target = -1;
        for (std::size_t n = 0; n < queue.size() && target < 0; ++n) {
            const int here = queue[n];
            for (int delta : {1, -1, width, -width}) {
                const int next = here + delta;
                if (parent.at(next) != -1) continue;
                const bool openable = map().canStep(cells[here], cells[next]);
                if ((stopBefore || openable) && goal(next)) {
                    target = next;
                    parent[next] = here;
                    break;
                }
                if (!openable) continue;
                parent[next] = here;
                queue.push_back(next);
            }
        }
        if (target < 0 && optional) return -1;
        check(target >= 0, "No route to objective");
        std::vector<int> route;
        for (int k = stopBefore ? parent[target] : target; k != start; k = parent[k])
            route.push_back(k);
        for (auto it = route.rbegin(); it != route.rend() && !game.state.won; ++it)
            step(*it);
        return target;
    }

    bool acquired(int item) const {
        if (item == 25) return game.floor().card;
        return (player().parts & (1 << (item - 26))) != 0;
    }

    bool resupply(int item) {
        std::vector<bool> targets(map().cells.size());
        for (const auto& actor : game.floor().actors)
            if (actor.item == item && !actor.gone) targets[cell(actor.pos)] = true;
        if (std::none_of(targets.begin(), targets.end(), [](bool a) { return a; })) return false;
        return walk([&](int k) { return targets[k]; }, false, true) >= 0;
    }

    void collectObjectives() {
        // Re-evaluate the closest still-needed item after each pickup. Floor
        // 15 has two disconnected regions accessed through different lifts.
        for (;;) {
            std::vector<int> targets(map().cells.size());
            bool any = false;
            for (const auto& entry : map().entities) {
                if (entry.item < 25 || entry.item > 39 || acquired(entry.item)) continue;
                targets[cell({entry.x, entry.y})] = entry.item;
                any = true;
            }
            if (!any) return;
            const int target = walk([&](int k) { return targets[k] != 0; }, false, map().number == 15);
            if (target < 0) return;
            check(acquired(targets[target]), "Missing item " + std::to_string(targets[target]));
        }
    }

    int approachExit(int direction, int requireX = -1) {
        return walk(
            [&](int k) {
                return map().cells[k].exit == direction && (requireX < 0 || k % map().width == requireX);
            },
            true);
    }

    void changeFloor(int direction, int requireX = -1) {
        const int before = game.state.number;
        const int target = approachExit(direction, requireX);
        use(target);
        check(game.state.number == before + direction, "Transition rejected");
        const auto p = player().pose.pos;
        const auto marker = center(target);
        check(std::abs(std::hypot(p.x - marker.x, p.y - marker.y) - 1) < 0.001, "Wrong landing");
        ++transitions;
    }

    void finalEncounter() {
        check(player().parts == allParts, "V-TEC set incomplete");
        const auto& actors = game.floor().actors;
        const auto boss =
            std::find_if(actors.begin(), actors.end(), [](const Actor& a) { return a.item == 18; });
        check(boss != actors.end() && boss->hostile(), "Missing Meta-Node");
        const auto bossId = static_cast<std::size_t>(boss - actors.begin());
        const int target = cell(boss->pos);
        const int shotsBefore = player().fired[7];
        std::cout << "Boss route hp " << player().health << " armor " << player().armor << " heat "
                  << player().heat << "\n";
        const int hitsBefore = player().landed[7];
        // The narrow line of sight from (32,46) allows a volley from outside
        // the Meta-Node's reach. Engage the guards and approach for the kill.
        walk([&](int k) { return k == 46 * map().width + 32; }, false);
        fight();
        for (int cycle = 0; cycle < 150; ++cycle) {
            fight();
            for (int s = 0; s < cycleTicks; ++s)
                advance({});
        }
        for (int tick = 0; tick < tickRate * 95 && !game.state.won; ++tick) {
            const auto& enemy = game.floor().actors.at(bossId);
            if (enemy.hp < 100 || !game.visible(player().pose.pos, enemy.pos)) break;
            if (threat())
                fight();
            else
                advance(aim(enemy, 7));
        }
        walk([&](int k) { return k == target; }, true);
        for (int tick = 0; tick < tickRate * 60 && !game.state.won; ++tick) {
            check(player().health > 0, "Defeated by the Meta-Node");
            advance(aim(game.floor().actors.at(bossId), 7));
        }
        std::cout << "Boss HP " << game.floor().actors.at(bossId).hp << " player health " << player().health
                  << " armor " << player().armor << " heat " << player().heat << " shots "
                  << player().fired[7] - shotsBefore << "\n";
        check(player().weapon == 7 && player().power == 4 && player().fired[7] > shotsBefore &&
                  player().landed[7] > hitsBefore,
              "V-TEC failed to fire");
        check(game.state.won && player().destroyed[6] == 1 && !game.floor().actors.at(bossId).hostile(),
              "No victory after Meta-Node");
    }

    void checkInitialPlacements() const {
        // Independent counts from an offline MIF/INF inventory. No runtime difficulty
        // changes to the initial identity, position or multiplicity have been established.
        constexpr std::array<int, 40> expected{
            {6386, 2,  5,  9,  11, 4,  5, 192, 257, 37, 36, 26, 392, 1007, 375, 321, 710, 320, 1, 60,
             68,   46, 37, 32, 49, 23, 2, 1,   2,   2,  1,  1,  1,   1,    1,   2,   1,   2,   1, 1}};
        std::array<int, 40> actual{};
        int destructible = 0;
        check(game.state.floors.size() == 32 && game.levels.size() == 32, "Floor count");
        for (std::size_t n = 0; n < game.levels.size(); ++n) {
            const auto& placements = game.levels[n].entities;
            const auto& actors = game.state.floors[n].actors;
            check(actors.size() == placements.size(), "Initial placement count");
            for (std::size_t i = 0; i < placements.size(); ++i) {
                const auto& a = actors[i];
                const auto& p = placements[i];
                if (a.item != p.item || a.pos.x != p.x || a.pos.y != p.y || a.gone ||
                    a.hostile() != (p.item >= 12 && p.item <= 18) ||
                    a.destructible() != (p.item == 0 && p.hp > 0))
                    check(false, "Initial actor mismatch on floor " + std::to_string(n + 1));
                ++actual.at(a.item);
                destructible += a.destructible();
            }
        }
        check(actual == expected && destructible == 303, "Placement inventory");
    }

public:
    explicit Campaign(const std::vector<Level>& levels, const Observer& observer = {}, int difficulty = 0,
                      bool uniform = false)
        : game(levels, 1, difficulty), observe(observer), difficulty(difficulty), uniform(uniform) {}

    void run() {
        checkInitialPlacements();
        check(!player().invulnerable && !player().unlimited && !player().parts, "Invalid starting inventory");
        for (int level = 1; level < 32; ++level) {
            check(map().number == level, "Skipped a floor");
            if (level == 4) continuation.restore(game);
            // Gather a Uzi, a SPAS and an AK-47 before facing tougher armor.
            const int weapon = level == 2 ? 1 : level == 4 ? 4 : level == 6 ? 3 : 0;
            if (weapon && !(player().owned & (1 << weapon))) {
                resupply(weapon);
                check(player().owned & (1 << weapon), "Failed to obtain weapon " + std::to_string(weapon));
            }
            if (level < 15 && player().ammo[0] < 350) resupply(8);
            if (level != 15) {
                const int threshold = level >= 16 ? 95 : 75;
                if (player().health < threshold) {
                    for (int item : {19, 21, 23})
                        if (resupply(item)) break;
                }
                if (player().armor < threshold) {
                    for (int item : {20, 22, 24})
                        if (resupply(item)) break;
                }
            }
            if (level == 4) {
                const int target = approachExit(1);
                check(!game.floor().card, "Reached the card before testing the lock");
                use(target);
                check(map().number == level && !game.floor().card, "Bypassed the access check");
                lockChecked = true;
            }
            collectObjectives();
            if (level == 15) {
                check(game.floor().card && acquired(38), "Missing west sector items");
                continuation.restore(game);
                changeFloor(-1);
                check(game.floor().card, "Lost floor 14 card on return");
                changeFloor(1, 84);
                check(game.floor().card, "Lost floor 15 card on re-entry");
                collectObjectives();
                check(acquired(39) && player().parts == allParts, "Missing east sector items");
            }
            std::cout << "Campaign floor " << level << " ticks " << game.state.ticks << " hp "
                      << player().health << " armor " << player().armor << " kills " << player().kills
                      << " shots " << player().shots << " ammo " << player().ammo[0] << " parts "
                      << player().parts << " card " << game.floor().card << '\n';
            changeFloor(1, level == 14 ? 18 : -1);
        }
        check(map().number == 32 && transitions == 33 && opened && lockChecked, "Campaign coverage");
        continuation.restore(game);
        finalEncounter();
        check(continuation.count() == 3, "Missing campaign checkpoint");
        check(hitsTaken > 0 && player().health > 0, "Expected to take damage and survive");
        check(std::count_if(game.state.floors.begin(), game.state.floors.end(),
                            [](const auto& floor) { return floor.card; }) == 20,
              "Access cards");
        std::cout << "Campaign victory - " << steps << " squares, " << opened << " door uses, " << transitions
                  << " transitions, " << game.state.ticks << " ticks, " << player().shots << " shots, "
                  << player().health << " health, " << hitsTaken << " damage events, " << coverRuns
                  << " runs for cover\n";
    }
};
} // namespace

void observeCampaign(const Data& data, const Observer& observer) {
    const auto levels = loadLevels(data);
    Campaign(levels, observer).run();
}

void testCampaignDifficulty(const Data& data, int difficulty) {
    if (difficulty < 0 || difficulty > 2) throw std::invalid_argument("Campaign difficulty");
    const auto levels = loadLevels(data);
    std::cout << "Campaign difficulty " << difficulty << '\n';
    Campaign(levels, {}, difficulty).run();
    std::cout << "Uniform movement, difficulty " << difficulty << '\n';
    Campaign(levels, {}, difficulty, true).run();
}

void testCampaign(const Data& data) {
    testCampaignDifficulty(data, 0);
}

} // namespace tr
