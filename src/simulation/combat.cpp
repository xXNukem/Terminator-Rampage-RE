#include "simulation/game.h"
#include "simulation/sight.h"
#include "simulation/target.h"
#include <vortex/effects/projectile_motion.h>
#include <vortex/world/aim.h>
#include <algorithm>
#include <cmath>
#include <optional>

namespace tr {
namespace {
// MUZ frame zero is idle. 3DECh compares the old counter before clearing
// the reload bit. Both RE clips therefore display all five frames.
constexpr Weapon gun(const char* name, const char* art, const char* sound, int low, int high, int ammo,
                     int muzzle, int lift, int reload = 0) {
    return {name, art, sound, low, high, (muzzle - 1 + reload) * cycleTicks, ammo, (muzzle - 1) * cycleTicks,
            lift};
}
void increment(int& count) {
    if (count < 65535) ++count;
}

// 5140h and 4BA0h advance once by 0040h (ignoring carry), then by
// 00FEh for at most 81A6h - 1 iterations. The saved position precedes
// the blocked cell. Each multiplication keeps the signed high word.
std::optional<Point> wallImpact(const Game& game) {
    const auto& pose = game.state.player.pose;
    const int direction = dosDirection(pose.angle);
    auto pos = dosPivot(pose);
    const auto start = dosDisplacement(direction, 64);
    const auto step = dosDisplacement(direction, 254);
    pos.x += start.x;
    pos.y += start.y;
    for (int i = 1; i < 15; ++i) {
        const Point next{pos.x + step.x, pos.y + step.y};
        if (blocksShot(game, int(std::floor(next.x)), int(std::floor(next.y)))) return pos;
        pos = next;
    }
    return {};
}
}
// DS:3420, record length 55h. The muzzle and lift lengths come from the CFA files.
const std::array<Weapon, 8> weapons{{gun("Beretta", "BERTA", "45", 20, 50, 0, 4, 5),
                                     gun("Uzi 9mm", "UZI", "UZI", 30, 60, 0, 3, 5),
                                     gun("M-16 Combat Rifle", "M16", "M16", 25, 75, 0, 4, 7),
                                     gun("AK-47 Assault Rifle", "AK47", "AK47", 50, 100, 0, 4, 5),
                                     gun("SPAS-12 Shotgun", "SPAS", "SPAS", 60, 90, 1, 6, 5, 5),
                                     gun("HK-95 Mini-Cannon", "HK95", "HK95", 50, 100, 0, 5, 4),
                                     gun("M-30 Grenade Launcher", "M30", "M30", 100, 200, 2, 7, 6, 5),
                                     gun("V-Tec PPC", "VTEC", "VTEC", 50, 200, -1, 3, 4)}};

void Game::damage(int amount) {
    auto& p = state.player;
    // 4D79h continues through the remaining actors on a lethal cycle.
    // Tick entry stops subsequent cycles after death.
    if (p.invulnerable || state.won) return;
    // 4D79: select an anatomical zone on a 32-way roll. Flat protection
    // applies before durability, only overflow reaches the player's health.
    constexpr int last[] = {1, 4, 7, 19, 21, 23, 25, 27, 29, 31};
    constexpr int shield[] = {30, 20, 20, 45, 15, 15, 15, 15, 20, 20};
    const int zone = int(std::lower_bound(std::begin(last), std::end(last), random(32)) - std::begin(last));
    const int residual = std::max(0, amount - shield[zone]);
    const int absorbed = std::min(p.zones[zone], residual);
    p.zones[zone] -= absorbed;
    p.readArmor();
    p.health = std::max(0, p.health - residual + absorbed);
    if (amount >= shield[zone]) p.hurt = cycleTicks;
}

void Game::wound(Actor& a, int amount) {
    if (a.destructible()) {
        // 5095 compares a single roll with H, without accumulating hits.
        if (amount < a.hp) return;
        a.hp = 0;
        const auto& placement = level().entities.at(std::size_t(&a - floor().actors.data()));
        a.pose = 3;
        a.age = 0;
        a.gone = placement.next < 0;
        if (placement.next > 0) random(2); // 50E0h allocates before clearing the mirror.
        if (placement.sound >= 0) sound(placement.sound);
        return;
    }
    if (!a.targetable()) return;
    // Armor can absorb an entire roll. Only the DOS profile cancels
    // movement and starts a hit reaction on a zero-damage contact.
    const auto& spec = enemies[a.item - 12];
    if (!modern || amount > spec.defense) a.destination = {};
    auto& p = state.player;
    state.combat = cycleTicks;
    // 38BFh resets DS:0DFD for each hit. Only the Meta-Node sets it
    // to 3 before armor, allocating a second effect even on absorption.
    if (amount < spec.defense || (modern && amount == spec.defense)) {
        if (a.item == 18) random(2);
        return;
    }
    // 3987 clears the attack counter on a penetrating hit.
    if (a.item >= 14) a.burst = 0;
    a.hp -= amount - spec.defense;
    if (a.hp < 0 && !a.dropped) {
        a.dropped = true;
        drop(a);
    }
    // 3992h and 39D3h call 4B37h after any drop. Each call consumes
    // a mirror choice at 4B67h, including for the M-30 substitution.
    random(2);
    if (a.item == 18) random(2);
    a.age = 0;
    if (a.hp < spec.lethal) {
        sound(spec.death);
        a.pose = 3;
        ++p.kills;
        increment(p.destroyed[a.item - 12]);
        p.score += spec.points;
        if (a.item == 18) state.won = true;
    } else if (a.pose == 4 || (a.hp < 0 && a.pose == 5)) {
        // A second impact does not restart an action bank already in use.
    } else if (a.item == 15 && !a.transformed && a.hp < 50) {
        // 27FBh gives the transformation priority even below zero health.
        a.transformed = true;
        a.pose = 4;
        a.attackFrame = 0;
        sound(27);
    } else if (a.hp < 0) {
        sound(spec.fall);
        a.pose = 5;
        a.attackFrame = 0;
    } else if (a.pose != 6 && !(a.item >= 14 && a.pose == 1))
        a.pose = 2;
}
void Game::attack(bool extra) {
    auto& p = state.player;
    const auto& w = weapons[p.weapon];
    const int power = p.power * 50;
    if (!p.unlimited && p.reserve() < (p.weapon == 7 ? power : 1)) {
        if (!extra && p.weapon != 7) sound(39);
        return;
    }
    if (!p.unlimited) {
        if (w.ammo < 0) {
            p.energy -= power;
            p.heat = (1000 - p.energy) / 10;
        } else
            --p.ammo[w.ammo == 2 ? p.grenade : w.ammo];
    }
    ++p.shots;
    increment(p.fired[p.weapon]);
    if (!extra) {
        p.cooldown = w.period;
        p.flash = w.muzzle;
    }
    shotIndex = int(sounds.size());
    sounds.emplace_back(p.weapon == 7 && power <= 100 ? "VTECLOW" : w.sound);
    // 10A99h registers the effect at its spawn point. CF31h advances
    // these clips once per cycle, CF54h retires their light after the
    // last frame. Only a wall strike selects the longer AUTO clip.
    const auto impact = [&](Point pos, bool wall) {
        if (p.weapon == 6) {
            constexpr int frames[] = {12, 7, 6}; // M30S, M30C, M30HE
            impactLight(pos, 1000, frames[p.grenade - 2]);
            p.detonation = cycleTicks;
        } else {
            impactLight(pos, 500, wall && p.automatic() ? 4 : 2);
        }
    };
    const auto miss = [&] {
        random(2); // 5140h allocates even if the ray never finds a wall.
        if (const auto point = wallImpact(*this)) {
            random(3); // 5187h chooses the spark before the M-30 substitution.
            impact(*point, true);
        }
    };
    const auto* picked = aimTarget();
    if (!picked) return miss();
    auto& target = floor().actors.at(std::size_t(picked - floor().actors.data()));
    if (target.destructible()) {
        // 505B..50FE has a separate path for INF scenery. It uses
        // the general weapon interval even for grenades and V-TEC.
        wound(target, w.low + random(w.high - w.low + 1));
        if (target.destructible()) miss(); // 5099h falls through to 50FBh.
        return;
    }
    int low = w.low, high = w.high;
    if (p.weapon == 6) {
        low = 50 + (p.grenade - 2) * 25;
        high = 2 * low;
    }
    const int damage = p.weapon == 7 ? power : low + random(high - low + 1);
    wound(target, damage);
    if (damage >= enemies[target.item - 12].defense) impact(target.pos, false);
    // 39ECh selects MNODE4 or MNODE5 for the extra effect even on absorption.
    if (target.item == 18) impactLight(target.pos, 500, 9);
    ++p.hits;
    increment(p.landed[p.weapon]);
}

// Only snapshots from TRSV1 can contain projectiles already in flight.
void Game::blast(const Round& shot) {
    const double radius = shot.kind == 2 ? 3.5 : shot.kind == 3 ? 3. : 2.5;
    bool hit = false;
    for (auto& actor : floor().actors) {
        if (!actor.hostile() && !actor.destructible()) continue;
        const double range = std::hypot(actor.pos.x - shot.pos.x, actor.pos.y - shot.pos.y);
        if (range > radius || !visible(shot.pos, actor.pos)) continue;
        hit = true;
        if (shot.kind == 3) actor.cooldown = 150;
        wound(actor, int((shot.kind == 4 ? 280 : shot.kind == 2 ? 165 : 110) * (1. - .6 * range / radius)));
    }
    if (hit) ++state.player.hits;
    sound(9);
}
void Game::advanceLegacyRounds() {
    for (auto& shot : state.rounds) {
        vortex::effects::ProjectileSlots<vortex::effects::RayFlight, 1> flight;
        flight.admit(0, {shot.pos.x, shot.pos.y, 0});
        struct Hit {
            double distance;
        };
        flight.advanceRays(
            [&](auto&) { return std::optional<vortex::effects::RayDisplacement>{{shot.speed, .25}}; },
            [&](auto&, Point start, Point dir, double travel) -> std::optional<Hit> {
                if (auto d = vortex::nearestSegmentDistance(barriers, start, dir, travel))
                    return Hit{std::max(0., *d - .01)};
                for (const auto& a : floor().actors)
                    if ((a.hostile() || a.destructible()) &&
                        std::hypot(a.pos.x - start.x, a.pos.y - start.y) < .45)
                        return Hit{0};
                return {};
            },
            [&](auto, auto& ray, auto hit) {
                shot.pos = {ray.x, ray.y};
                if (!--shot.life || hit) {
                    shot.life = 0;
                    blast(shot);
                }
                return false;
            });
    }
    auto& rounds = state.rounds;
    rounds.erase(std::remove_if(rounds.begin(), rounds.end(), [](auto& r) { return !r.life; }), rounds.end());
}
}
