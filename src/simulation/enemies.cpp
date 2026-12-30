#include "simulation/game.h"
#include "simulation/sight.h"
#include "simulation/dos_angles.h"

#include <vortex/core/math/constants.h>

#include <algorithm>
#include <array>
#include <cmath>

namespace tr {
// DS:2E3B, 45 bytes per family. Health, defence, lethal threshold,
// score, attack/fall/death cues, step, range, delay, damage [lo,hi),
// inclusive hit threshold and regeneration interval.
const std::array<Enemy, 7> enemies{
    {{"Skimmer", "SKIMMER", 25, 20, 0, 25, 8, -1, 9, 40, 8, 3, 30, 50, 50, 0},
     {"Seeker", "SEEKER", 50, 15, 0, 50, -1, -1, 10, 20, 1, 0, 50, 51, 0, 0},
     {"Terminator", "T800", 100, 45, -50, 100, 5, 12, 13, 15, 8, 8, 30, 50, 45, 20},
     {"Infiltrator", "CSM101", 100, 40, -50, 250, 11, 12, 13, 15, 8, 8, 30, 50, 40, 20},
     {"Meta-Borg", "MBORG", 150, 60, -75, 500, 14, 15, 16, 15, 8, 10, 30, 50, 55, 15},
     {"Meta-Guard", "MGUARD", 200, 75, -100, 1000, 17, 18, 19, 17.5, 8, 12, 40, 60, 65, 10},
     {"Meta-Node", "MNODE", 2000, 145, 0, 5000, 4, 10, 10, 12.5, 8, 14, 35, 75, 75, 5}}};
namespace {
double dosDistance(double dx, double dy) {
    const int x = int(std::abs(dx) * 128), y = int(std::abs(dy) * 128);
    const int units = std::max(x, y) + (std::min(x, y) >> 2);
    return units / 128.;
}

constexpr double turnUnit = vortex::math::pi / 256.;
double radians(int angle) {
    return std::remainder((128 - angle) * turnUnit, 2 * vortex::math::pi);
}

// DS:0D0E. Four upward profiles, then their sign-reversed versions.
// The first height change follows the shot. During the maneuver the
// Skimmer bypasses 3763h until the sixteenth step completes.
void advanceFlight(Actor& a) {
    constexpr int changes[][16] = {
        {0, 1, 2, 3, 4, 5, 4, 3, 2, 1},
        {0, 0, 0, 1, 2, 3, 3, 2, 1},
        {0, 0, 0, 0, 0, 1, 1, 2, 2, 3, 2, 2, 1, 1},
        {0, 0, 0, 1, 3, 5, 6, 5, 3, 1},
    };
    if (!a.skimmerHeight()) a.skimmerHeight() = 60;
    const int step = a.flightStep();
    if (step <= 0 || step > 16) {
        a.flightStep() = 0;
        return;
    }
    const int pattern = a.skimmerPattern();
    const int rise = changes[pattern & 3][step - 1];
    a.skimmerHeight() = std::clamp(a.skimmerHeight() + (pattern >= 4 ? -rise : rise), 1, 120);
    a.flightStep() = step == 16 ? 0 : step + 1;
}

} // namespace

void Game::shoot(Actor& a) {
    const auto& spec = enemies[a.item - 12];
    a.pose = 1;
    a.age = 0;
    sound(spec.attack);
    if (random(101) <= spec.accuracy) damage(spec.low + random(spec.high - spec.low));
}
bool Game::advanceBurst(Actor& a, bool seen) {
    // 3B0C: a biped fires on entry to frame 8. 33FB uses a separate
    // loop for the Meta-Node, firing when the animation wraps to frame 3.
    const auto& spec = enemies[a.item - 12];
    const bool boss = a.item == 18;
    const int rest = boss ? 0 : 6;
    if (!a.burst && a.pose != 1) return false;
    a.pose = 1;
    if (!seen)
        a.burst = 0;
    else if (a.burst > 0)
        --a.burst;
    if (!a.burst) {
        // 3B19h/3410h clear the attack bit on the cycle AFTER returning
        // to rest. A final shot on the downward pass also occurs on loss
        // of contact (3B61h/3439h).
        if (a.attackFrame > rest) {
            if (--a.attackFrame == (boss ? 3 : 8)) shoot(a);
        } else {
            a.pose = 0;
            // 3B31h masks a single word with 021Fh. Bit 9 schedules
            // the first alternate pose at the end of a ground burst.
            const int roll = boss ? 0 : random(65536);
            a.attackFrame = (roll & 0x200) ? 3 : 0;
            a.cooldown = (boss ? 10 : spec.delay + (roll & 31)) * cycleTicks;
            // The caller can turn or move as soon as the high byte is zero.
            return a.attackFrame != 0;
        }
    } else if (boss) {
        if (++a.attackFrame > 5) {
            a.attackFrame = 3;
            shoot(a);
        }
    } else {
        ++a.attackFrame;
        if (a.attackFrame != 8 && random(2)) a.attackFrame = 9;
        if (a.attackFrame > 9) a.attackFrame = 8;
        if (a.attackFrame == 8) shoot(a);
    }
    return true;
}

// Substep effects run even between decisions. Only live enemies take a turn.
bool Game::advanceActor(Actor& a, bool cycle, Point pos) {
    // 2D57h advances even the spent record before checking the death
    // bit. The independently spawned explosion stays at contact Z.
    if (cycle && a.item == 13 && a.pose == 3 && !a.hp && a.cooldown > 0) {
        if (a.alarm) a.seekerPhase() = (a.seekerPhase() + 1) % 64;
        a.alarm = dosDistance(pos.x - a.pos.x, pos.y - a.pos.y) <= 15;
    }
    if (a.gone) {
        // The Seeker contact light outlives the hit sprite.
        if (a.item == 13 && a.pose == 3 && !a.hp && a.age < 12 * cycleTicks) ++a.age;
        return false;
    }
    if (a.item == 0 && a.pose == 3) {
        if (++a.age >= 27 * 4) a.gone = true;
        return false;
    }
    if (a.item < 12 || a.item > 18) return false;
    if (a.age < 10000 && (a.item != 12 || a.pose)) ++a.age;
    if (a.pose == 3) {
        // 2768h allocates a separate effect on the first update after
        // a lethal shot. The contact explosion at 2E2Dh already drew.
        if (cycle && a.age <= cycleTicks && a.hp < enemies[a.item - 12].lethal) {
            random(2);
            // 27F2h uses radius 300 at the original position. CF39h
            // tests the low seven bits of effect +0Eh after advancing.
            constexpr int frames[] = {18, 12, 10, 10, 7, 7, 6};
            impactLight(a.pos, 300, frames[a.item - 12]);
        }
        if (a.age >= 7 * cycleTicks) a.gone = true;
        return false;
    }
    // The extra shot at the end of the second cycle still sees the
    // second SPARK01 frame. Expire the wound on the next substep.
    if (a.pose == 2 && a.age > 2 * cycleTicks) a.pose = 0;
    return cycle;
}

// Snapshot the pivot and range before a waypoint can snap to its cell.
// Each stage may end this actor's turn. The order also fixes the RNG stream.
struct Game::EnemyTurn {
    Game& game;
    Actor& a;
    Point pos;
    const Enemy& spec = enemies[a.item - 12];
    const bool seeker = a.item == 13;
    const bool skimmer = a.item == 12;
    const double dx = pos.x - a.pos.x, dy = pos.y - a.pos.y;
    const double distance = dosDistance(dx, dy);
    // 26EFh dispatches the activation and active handlers on separate
    // cycles. Proximity (10h) is independent of the voice flag (02h).
    const bool active = a.alarm > 0;
    const bool biped = a.item >= 14 && a.item < 18;

    void recover() {
        // The last action frame is still displayed after the logic bit
        // clears. 3BBBh then advances that frame up to 10 before wrapping.
        if ((a.pose == 4 && a.attackFrame >= 7) || (a.pose == 6 && a.attackFrame >= 5)) {
            a.pose = 0;
            a.attackFrame -= 3;
            if (a.hp < 0) {
                game.sound(spec.fall);
                a.pose = 5;
                a.attackFrame = 0;
            } else if (active) {
                a.alarm = Actor::finishingStride;
            }
        }
        if (active && skimmer) advanceFlight(a);
        if (active && seeker) a.seekerPhase() = (a.seekerPhase() + 1) % 64;
        if (!active || !spec.recovery) return;
        a.recovery += cycleTicks;
        if (a.recovery < spec.recovery * cycleTicks) return;
        a.recovery = 0;
        if (a.hp >= spec.hp) return;
        const bool down = a.hp < 0;
        a.hp += 2;
        if (down && a.hp >= 0) {
            if (a.pose != 4 && a.pose != 5) a.attackFrame = 3;
            a.pose = 6;
            a.age = 0;
        }
    }

    void act() {
        recover();
        if (biped && a.viewDirection == 5) a.viewDirection = 0;
        if (distance > 15) {
            a.alarm = 0;
            a.alerted = false;
            return;
        }
        const bool seen = actorSight(game, pos, a.pos);
        if (seen) {
            if (!a.alerted && !a.sighted) {
                a.alerted = true;
                game.sound(41 + a.item - 12);
            }
            game.state.combat = cycleTicks;
        }
        a.sighted = seen;
        const bool walking = biped && a.walking();
        a.alarm = 1;
        if (!active) {
            if (biped && a.destination.x && a.attackFrame) a.alarm = Actor::finishingStride;
            a.destination = {};
            if (a.item >= 14) a.cooldown = spec.delay * cycleTicks;
            return;
        }
        if (seen && (!skimmer || !a.flightStep())) a.cooldown = std::max(0, a.cooldown - cycleTicks);
        if (!advancePose(seen, walking)) return;
        if (seeker && distance < spec.reach) {
            detonate();
            return;
        }
        if (seeker) {
            a.seekerFrame() = (a.seekerFrame() + 1) % 11;
            if (seen) a.destination = {};
        }
        pursue(seen);
    }

    bool advancePose(bool seen, bool walking) {
        if (a.pose == 4 || a.pose == 5 || a.pose == 6) {
            const int end = a.pose == 4 ? 7 : a.pose == 5 ? 3 : 5;
            a.attackFrame = std::min(end, a.attackFrame + 1);
            if (a.attackFrame != end || a.pose == 5) return false;
            a.angle = radians(dosBearing(dx, dy));
            return false;
        }
        if (a.hp < 0) return false;
        if (skimmer && a.pose == 1) a.pose = 0;
        if (skimmer) {
            // 2C2Eh commits the orientation frame BEFORE steering or
            // advancing the actor. Hold this frame between cycles.
            // Keep the spark age independent of the selected flight frame.
            a.viewDirection = std::abs(dosOctant(a.angle, dosBearing(dx, dy)));
            if (!a.pose) a.age = a.viewDirection * cycleTicks;
        }
        // +1Ah is committed before the handler changes +10h or position.
        const bool endingBurst = a.item >= 14 && (a.pose == 1 || a.burst);
        if (biped) a.viewDirection = dosOctant(a.angle, dosBearing(dx, dy));
        if (a.item == 18) a.viewDirection = int(endingBurst);
        if (a.item >= 14 && game.advanceBurst(a, seen)) return false;
        if (biped && !walking && a.attackFrame) {
            // 3B6Fh and 3B95h alternate 0/1 with neutral frame 2.
            // In rest mode, 3/4 schedule a tilt and 1/2 display it.
            if (a.attackFrame == 3 || a.attackFrame == 4) {
                a.attackFrame -= 2;
                if (a.destination.x) a.alarm = Actor::leaning;
                return false;
            }
            if (a.attackFrame <= 2 && game.random(2)) {
                a.attackFrame = a.attackFrame == 1 ? 4 : 3;
                if (a.destination.x) a.alarm = Actor::leaning;
                return false;
            }
            a.attackFrame = 0;
        }
        // 3BBBh advances the previous frame before a destination can be
        // changed. 3359h waits for frame 2 and a frontal CFA before firing.
        if (walking) {
            a.attackFrame = (a.attackFrame + 1) % 9;
            if (a.attackFrame) a.alarm = Actor::finishingStride;
        }
        if (a.item == 18 && !endingBurst) a.attackFrame = (a.attackFrame + 1) % 6;
        return true;
    }

    void detonate() {
        // 2E2Dh allocates the explosion and chooses its mirror in
        // 4B67h before 4D85h rolls the player's anatomical zone.
        game.random(2);
        game.damage(spec.low);
        // A spent Seeker has no cooldown. Store its explosion phase
        // one-based so a historical zero keeps the old frozen height.
        a.cooldown = a.seekerPhase() + 1;
        a.hp = 0;
        a.sighted = false;
        a.pose = 3;
        a.age = 0;
        game.sound(spec.death);
    }

    void pursue(bool seen) {
        const auto arrived = [&] {
            return dosDistance(a.destination.x - a.pos.x, a.destination.y - a.pos.y) <=
                   (skimmer || seeker ? 30. : 20.) / Level::cellUnits;
        };
        if (a.destination.x) {
            const int target = dosBearing(a.destination.x - a.pos.x, a.destination.y - a.pos.y);
            if (skimmer)
                a.flightHeading = target;
            else
                a.angle = radians(target);
            if (arrived()) {
                // 2F19h commits the final waypoint directly, after writing
                // the course but before retesting the original distance.
                if (game.modern) {
                    const Point delta{a.destination.x - a.pos.x, a.destination.y - a.pos.y};
                    a.pos = game.moveActor(a.pos, delta, a.item >= 14);
                } else
                    a.pos = a.destination;
                a.destination = {};
            }
        }
        const bool attack = seen && !seeker && !a.destination.x && distance <= spec.reach;
        if (!attack && !a.destination.x && !(seeker && seen)) {
            a.destination = game.destination(a.pos, pos, seen, false);
            if (!a.destination.x) return;
            // 2C67h writes the new course to +10h. 3527h still reads
            // the previous steering target from +12h on this first step.
            if (skimmer) a.angle = radians(dosBearing(a.destination.x - a.pos.x, a.destination.y - a.pos.y));
        }
        // 28DBh writes +0Eh before the waypoint snap. 3356h reuses that
        // bearing when the actor turns to attack on the arrival cycle.
        int direction = a.destination.x ? dosBearing(a.destination.x - a.pos.x, a.destination.y - a.pos.y)
                                        : dosBearing(dx, dy);
        if (skimmer) {
            // 4B1Ch and 3527h use a signed quarter-turn correction. Keep
            // the current direction when already within eight units.
            if (attack && a.cooldown) return;
            if (attack) a.flightHeading = direction;
            const int current = dosDirection(a.angle);
            int error = a.flightHeading - current;
            if (error > 256) error -= 511;
            if (error <= -256) error += 511;
            if (std::abs(error) > 8) {
                a.angle = radians((current + int(std::floor(error / 4.))) & 511);
                return;
            }
            direction = current;
        }
        if (!seeker || !seen) a.angle = radians(direction);
        if (attack)
            fire(seen);
        else
            stepForward(direction);
    }

    void fire(bool seen) {
        const bool frontal = !biped || !a.viewDirection;
        if (a.cooldown || !frontal || (biped && a.attackFrame)) return;
        if (skimmer) {
            game.shoot(a);
            const auto n = game.random(65536);
            if (n > 32000 && n < 32768) return;
            a.cooldown = (spec.delay + n % 4) * cycleTicks;
            a.destination = game.destination(a.pos, pos, seen, true);
            if (a.destination.x)
                a.flightHeading = dosBearing(a.destination.x - a.pos.x, a.destination.y - a.pos.y);
            const int height = a.skimmerHeight();
            a.skimmerPattern() = height > 75 ? 4 + game.random(4) : game.random(height > 30 ? 8 : 4);
            a.flightStep() = 1;
        } else {
            // 34D5h only enters MNODE2 at frame zero of MNODE1.
            if (a.item == 18 && a.attackFrame) return;
            a.pose = 1;
            a.attackFrame = a.item == 18 ? 0 : 6;
            a.burst = spec.delay + game.random(8);
        }
    }

    void stepForward(int direction) {
        if (biped && !a.attackFrame) {
            // Each return to walking frame 2 tests the 012Ch threshold
            // in 2F31h/309Eh/31EDh/3333h before advancing the actor.
            const int choice = game.random(65536);
            if (choice <= 300) {
                a.alarm = Actor::leaning;
                a.attackFrame = (choice & 1) ? 4 : 3;
                return;
            }
        }
        const Point step = dosDisplacement(direction, int(spec.speed * 2));
        const auto next = game.moveActor(a.pos, step, a.item >= 14);
        if (game.modern) {
            // Keep the valid sliding component returned by GridContact.
            if (std::hypot(next.x - a.pos.x, next.y - a.pos.y) >= 1. / Level::cellUnits) {
                a.pos = next;
                return;
            }
            // Escape a head-on contact along the wall. Keep the chosen
            // side for the next stride instead of retrying the same ray.
            a.destination = {};
            for (int turn : {128, -128}) {
                const auto side = dosDisplacement(direction + turn, int(spec.speed * 2));
                const auto slide = game.moveActor(a.pos, side, false);
                if (slide.x == a.pos.x && slide.y == a.pos.y) continue;
                a.pos = slide;
                const auto follow = game.moveActor(slide, side, false);
                if (follow.x != slide.x || follow.y != slide.y) a.destination = follow;
                break;
            }
            return;
        }
        // 35E0h abandons a blocked step when either component falls short.
        const auto blocked = [](double actual, double requested) {
            const int threshold = int(std::abs(requested) * Level::cellUnits) >> 1;
            return std::abs(actual) * Level::cellUnits < threshold;
        };
        if (!seeker && (blocked(next.x - a.pos.x, step.x) || blocked(next.y - a.pos.y, step.y))) {
            a.destination = {};
        } else {
            a.pos = next;
        }
    }
};

void Game::think() {
    if (!state.rounds.empty()) advanceLegacyRounds();
    const bool cycle = state.ticks % cycleTicks == 0;
    const Point pos = cycle ? dosPivot(state.player.pose) : Point{};
    if (cycle) {
        // 25D7h samples 8AB6h/8AB8h from the preceding D613h pass.
        // 28B5h already sees the new 81E2h/81E6h pivot. A door can
        // invalidate the older cell's grid before it is consumed.
        const auto& last = state.pursuit;
        updatePursuit(last.floor == state.number ? Point{last.x + .5, last.y + .5} : pos);
    }
    for (auto& actor : floor().actors) {
        if (advanceActor(actor, cycle, pos)) EnemyTurn{*this, actor, pos}.act();
    }
    if (cycle) updatePursuit(pos);
}
}
