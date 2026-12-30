#include "game.h"
#include "dos_angles.h"

#include <vortex/core/geometry/grid_contact.h>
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

// 2AFAh is shared by the perception ray and by the miss effect at 4BA0h.
bool blocksShot(const Game& game, int x, int y) {
    const auto& map = game.level();
    if (x < 0 || y < 0 || x >= map.width || y >= map.height) return true;
    const auto& cell = map.at(x, y);
    if (cell.cap >= 0) return cell.baseZ < 64 && cell.topZ > 48;
    if (cell.door >= 0) {
        // 2B41h tests the opening bits before passing the Bx byte
        // through 1094Fh. Phases 1..3 reuse the scaled box heights.
        const int index = y * map.width + x;
        const auto& doors = game.floor().doors;
        const auto door = std::lower_bound(doors.begin(), doors.end(), index,
                                           [](const Door& d, int n) { return d.index < n; });
        if (door == doors.end() || door->index != index) return true;
        const auto phase = int(door->motion.travel()) / cycleTicks;
        if (phase == 0 || phase >= 4) return phase == 0;
        const int high = 0xb0 | (2 * phase);
        const int base = map.boxBase(high);
        return base < 64 && base + map.boxHeight(high) > 48;
    }
    // 2B2Fh overwrites AL with the flat slot. 2B41h then compares it
    // with the door nibble, so that slot blocks with 80h in the high
    // byte even if flag 1 is clear. Only occupants still in MAP1 count.
    constexpr int doorNibble = 0xb;
    if ((cell.map1 >> 8) == 0x80) {
        const int slot = cell.map1 & 255;
        const auto& flat = map.flats.at(slot);
        if ((flat.flags & 1 || slot == doorNibble) && (flat.item < 12 || flat.item > 18)) {
            if (!flat.hp && !flat.item) return true;
            for (const auto& a : game.floor().actors)
                if (a.item == flat.item && !a.gone && a.pose != 3 && int(a.pos.x) == x && int(a.pos.y) == y)
                    return true;
        }
    }
    for (const auto& drop : game.floor().loot)
        if (drop.flat == doorNibble && drop.index == y * map.width + x) return true;
    return !game.clear(x, y);
}

// 2A0Fh visits whole map cells, always in order of increasing Y.
// The first minor-axis crossing is at one full unit, before the next
// major step. Phase the Vortex line so its midpoint bias cancels.
bool actorSight(const Game& game, Point from, Point to) {
    if (int(from.y) >= int(to.y)) std::swap(from, to);
    const int dx = int(to.x) - int(from.x), dy = int(to.y) - int(from.y);
    const bool vertical = dy > std::abs(dx);
    const int major = std::max(std::abs(dx), dy);
    const int minor = std::min(std::abs(dx), dy);
    if (!major) return true;
    if (major > 15) return false; // 2B83h rejects before visiting the initial cell.
    int phase = 0, residue = major / 2;
    for (int i = 1; i < major && residue; ++i) {
        const int candidate = (i * minor + major / 2) % major;
        if (candidate < residue) {
            phase = i;
            residue = candidate;
        }
    }
    const int start = (phase * minor + major / 2) / major;
    const auto& map = game.level();
    return vortex::traceGridCells(0, 0, 2 * major, 2 * minor, vortex::AxisSample::after, [&](int u, int v) {
        u -= phase + 1;
        v -= start;
        if (u < 0 || u > major) return true;
        const int x = int(from.x) + (dx < 0 ? -1 : 1) * (vertical ? v : u);
        const int y = int(from.y) + (vertical ? u : v);
        if (x < 0 || y < 0 || x >= map.width || y >= map.height) return false;
        const auto& cell = map.at(x, y);
        if (!u && !v && (cell.diagonal >= 0 || (cell.map1 >> 12) == 8)) return true;
        return !blocksShot(game, x, y);
    });
}

namespace {
// 2944h samples an 8x8 window around the player in two-cell steps.
// Cache the 64 one-bit answers, including failed samples. A door can
// change immediate sight without invalidating the destination list.
class Destinations {
    Game& game;

    void prepare(Point player) {
        auto& grid = game.state.pursuit;
        const auto& map = game.level();
        const int firstX = int(player.x) - 8, firstY = int(player.y) - 8;
        // 29A6h zeroes the clipped Y origin. 29CBh leaves AX equal to
        // the number of skipped columns. DI is adjusted once, then the
        // shortened rows are packed consecutively. 35FEh still reads
        // eight columns at a time from the original, unclipped origin.
        const int skipY = std::max(0, -firstY / 2);
        const int skipX = std::max(0, -firstX / 2);
        const int originX = firstX < 0 ? skipX : firstX;
        const int originY = std::max(0, firstY);
        int slot = skipY * 8 + skipX;
        for (int row = 0; row < 8 - skipY; ++row)
            for (int col = 0; col < 8 - skipX; ++col, ++slot) {
                const int x = originX + col * 2, y = originY + row * 2;
                if (x >= map.width || y >= map.height) continue;
                if (actorSight(game, {x + .5, y + .5}, player))
                    (slot < 32 ? grid.low : grid.high) |= 1u << (slot % 32);
            }
    }

public:
    explicit Destinations(Game& g) : game(g) {}

    void update(Point player) {
        auto& grid = game.state.pursuit;
        const int x = int(player.x), y = int(player.y);
        const auto& map = game.level();
        // 2944h observes bit 0800h of the tracked door. Without the DOS
        // rendering callback, track the nearest door in the search window.
        int index = -1, nearest = 0;
        bool wide = false;
        for (const auto& door : game.floor().doors) {
            const int dx = door.index % map.width - x, dy = door.index / map.width - y;
            if (std::abs(dx) > 8 || std::abs(dy) > 8) continue;
            const int distance = dx * dx + dy * dy;
            if (index >= 0 && distance >= nearest) continue;
            index = door.index;
            nearest = distance;
            wide = door.motion.travel() >= 4 * cycleTicks;
        }
        if (grid.floor == game.state.number && grid.x == x && grid.y == y && grid.door == index &&
            grid.wide == wide)
            return;
        grid = {game.state.number, x, y, index, wide};
        prepare(player);
    }

    template <class Random> Point select(Point from, Point player, bool seen, bool evade, Random roll) {
        const auto& grid = game.state.pursuit;
        // 35FEh retains the last two improving choices. A visible player
        // supplies the initial fallback. The metric here uses whole cells.
        Point best{}, previous{};
        if (seen && !evade) best = {int(player.x) + .5, int(player.y) + .5};
        int distance = 65535;
        for (int i = 0; i < 64; ++i) {
            if (!((i < 32 ? grid.low : grid.high) & (1u << (i % 32)))) continue;
            const int row = i / 8;
            const Point candidate{grid.x - 8 + 2 * (i % 8) + .5, grid.y - 8 + 2 * row + .5};
            if (candidate.x < 0 || candidate.y < 0) continue;
            const int dx = std::abs(int(from.x) - int(candidate.x));
            const int dy = std::abs(int(from.y) - int(candidate.y));
            const int d = std::max(dx, dy) + std::min(dx, dy) / 4;
            if ((evade ? d < 2 : d > distance) || !actorSight(game, from, candidate)) continue;
            // 36D5h lets a Skimmer escape to a visible cell after shooting.
            if (evade && best.x && !roll(2)) continue;
            distance = d;
            previous = best;
            best = candidate;
        }
        if (!evade && previous.x && roll(4)) return previous;
        return best;
    }
};
}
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

void Game::think() {
    if (!state.rounds.empty()) advanceLegacyRounds();
    const bool cycle = state.ticks % cycleTicks == 0;
    const Point pos = cycle ? dosPivot(state.player.pose) : Point{};
    Destinations grid(*this);
    if (cycle) {
        // 25D7h samples 8AB6h/8AB8h from the preceding D613h pass.
        // 28B5h already sees the new 81E2h/81E6h pivot. A door can
        // invalidate the older cell's grid before it is consumed.
        const auto& last = state.pursuit;
        grid.update(last.floor == state.number ? Point{last.x + .5, last.y + .5} : pos);
    }
    const auto roll = [&](int n) {
        return random(n);
    };
    for (auto& a : floor().actors) {
        // 2D57h advances even the spent record before checking the death
        // bit. The independently spawned explosion stays at contact Z.
        if (cycle && a.item == 13 && a.pose == 3 && !a.hp && a.cooldown > 0) {
            if (a.alarm) a.seekerPhase() = (a.seekerPhase() + 1) % 64;
            a.alarm = dosDistance(pos.x - a.pos.x, pos.y - a.pos.y) <= 15;
        }
        if (a.gone) {
            // The Seeker contact light outlives the hit sprite.
            if (a.item == 13 && a.pose == 3 && !a.hp && a.age < 12 * cycleTicks) ++a.age;
            continue;
        }
        if (a.item == 0 && a.pose == 3) {
            if (++a.age >= 27 * 4) a.gone = true;
            continue;
        }
        if (a.item < 12 || a.item > 18) continue;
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
            continue;
        }
        // The extra shot at the end of the second cycle still sees the
        // second SPARK01 frame. Expire the wound on the next substep.
        if (a.pose == 2 && a.age > 2 * cycleTicks) a.pose = 0;
        if (!cycle) continue;
        const auto& spec = enemies[a.item - 12];
        const bool seeker = a.item == 13;
        const bool skimmer = a.item == 12;
        const double dx = pos.x - a.pos.x, dy = pos.y - a.pos.y;
        const double distance = dosDistance(dx, dy);
        // 26EFh dispatches the activation and active handlers on separate
        // cycles. Proximity (10h) is independent of the voice flag (02h).
        const bool active = a.alarm > 0;
        const bool biped = a.item >= 14 && a.item < 18;
        // The last action frame is still displayed after the logic bit
        // clears. 3BBBh then advances that frame up to 10 before wrapping.
        if ((a.pose == 4 && a.attackFrame >= 7) || (a.pose == 6 && a.attackFrame >= 5)) {
            a.pose = 0;
            a.attackFrame -= 3;
            if (a.hp < 0) {
                sound(spec.fall);
                a.pose = 5;
                a.attackFrame = 0;
            } else if (active) {
                a.alarm = Actor::finishingStride;
            }
        }
        if (active && skimmer) advanceFlight(a);
        if (active && seeker) a.seekerPhase() = (a.seekerPhase() + 1) % 64;
        if (active && spec.recovery) {
            a.recovery += cycleTicks;
            if (a.recovery >= spec.recovery * cycleTicks) {
                a.recovery = 0;
                if (a.hp < spec.hp) {
                    const bool down = a.hp < 0;
                    a.hp += 2;
                    if (down && a.hp >= 0) {
                        if (a.pose != 4 && a.pose != 5) a.attackFrame = 3;
                        a.pose = 6;
                        a.age = 0;
                    }
                }
            }
        }
        if (biped && a.viewDirection == 5) a.viewDirection = 0;
        if (distance > 15) {
            a.alarm = 0;
            a.alerted = false;
            continue;
        }
        const bool seen = actorSight(*this, pos, a.pos);
        if (seen) {
            if (!a.alerted && !a.sighted) {
                a.alerted = true;
                sound(41 + a.item - 12);
            }
            state.combat = cycleTicks;
        }
        a.sighted = seen;
        const bool walking = biped && a.walking();
        a.alarm = 1;
        if (!active) {
            if (biped && a.destination.x && a.attackFrame) a.alarm = Actor::finishingStride;
            a.destination = {};
            if (a.item >= 14) a.cooldown = spec.delay * cycleTicks;
            continue;
        }
        if (seen && (!skimmer || !a.flightStep())) a.cooldown = std::max(0, a.cooldown - cycleTicks);
        if (a.pose == 4 || a.pose == 5 || a.pose == 6) {
            const int end = a.pose == 4 ? 7 : a.pose == 5 ? 3 : 5;
            a.attackFrame = std::min(end, a.attackFrame + 1);
            if (a.attackFrame != end || a.pose == 5) continue;
            a.angle = radians(dosBearing(dx, dy));
            continue;
        }
        if (a.hp < 0) continue;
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
        if (a.item >= 14 && advanceBurst(a, seen)) continue;
        if (biped && !walking && a.attackFrame) {
            // 3B6Fh and 3B95h alternate 0/1 with neutral frame 2.
            // In rest mode, 3/4 schedule a tilt and 1/2 display it.
            if (a.attackFrame == 3 || a.attackFrame == 4) {
                a.attackFrame -= 2;
                if (a.destination.x) a.alarm = Actor::leaning;
                continue;
            }
            if (a.attackFrame <= 2 && random(2)) {
                a.attackFrame = a.attackFrame == 1 ? 4 : 3;
                if (a.destination.x) a.alarm = Actor::leaning;
                continue;
            }
            a.attackFrame = 0;
        }
        // 3BBBh advances the previous frame before a destination can be
        // changed. 3359h waits for frame 2 and a frontal CFA before firing.
        const bool frontal = !biped || !a.viewDirection;
        if (walking) {
            a.attackFrame = (a.attackFrame + 1) % 9;
            if (a.attackFrame) a.alarm = Actor::finishingStride;
        }
        if (a.item == 18 && !endingBurst) a.attackFrame = (a.attackFrame + 1) % 6;
        if (seeker && distance < spec.reach) {
            // 2E2Dh allocates the explosion and chooses its mirror in
            // 4B67h before 4D85h rolls the player's anatomical zone.
            random(2);
            damage(spec.low);
            // A spent Seeker has no cooldown. Store its explosion phase
            // one-based so a historical zero keeps the old frozen height.
            a.cooldown = a.seekerPhase() + 1;
            a.hp = 0;
            a.sighted = false;
            a.pose = 3;
            a.age = 0;
            sound(spec.death);
            continue;
        }
        if (seeker) {
            a.seekerFrame() = (a.seekerFrame() + 1) % 11;
            if (seen) a.destination = {};
        }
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
                a.pos = a.destination;
                a.destination = {};
            }
        }
        const bool attack = seen && !seeker && !a.destination.x && distance <= spec.reach;
        if (!attack && !a.destination.x && !(seeker && seen)) {
            a.destination = grid.select(a.pos, pos, seen, false, roll);
            if (!a.destination.x) continue;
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
            if (attack && a.cooldown) continue;
            if (attack) a.flightHeading = direction;
            const int current = dosDirection(a.angle);
            int error = a.flightHeading - current;
            if (error > 256) error -= 511;
            if (error <= -256) error += 511;
            if (std::abs(error) > 8) {
                a.angle = radians((current + int(std::floor(error / 4.))) & 511);
                continue;
            }
            direction = current;
        }
        if (!seeker || !seen) a.angle = radians(direction);
        if (attack) {
            if (a.cooldown || !frontal || (biped && a.attackFrame)) continue;
            if (skimmer) {
                shoot(a);
                const auto n = random(65536);
                if (n > 32000 && n < 32768) continue;
                a.cooldown = (spec.delay + n % 4) * cycleTicks;
                a.destination = grid.select(a.pos, pos, seen, true, roll);
                if (a.destination.x)
                    a.flightHeading = dosBearing(a.destination.x - a.pos.x, a.destination.y - a.pos.y);
                const int height = a.skimmerHeight();
                a.skimmerPattern() = height > 75 ? 4 + random(4) : random(height > 30 ? 8 : 4);
                a.flightStep() = 1;
            } else {
                // 34D5h only enters MNODE2 at frame zero of MNODE1.
                if (a.item == 18 && a.attackFrame) continue;
                a.pose = 1;
                a.attackFrame = a.item == 18 ? 0 : 6;
                a.burst = spec.delay + random(8);
            }
            continue;
        }
        if (biped) {
            // Each return to walking frame 2 tests the 012Ch threshold
            // in 2F31h/309Eh/31EDh/3333h before advancing the actor.
            if (!a.attackFrame) {
                const int choice = random(65536);
                if (choice <= 300) {
                    a.alarm = Actor::leaning;
                    a.attackFrame = (choice & 1) ? 4 : 3;
                    continue;
                }
            }
        }
        const Point step = dosDisplacement(direction, int(spec.speed * 2));
        const auto next = moveActor(a.pos, step, a.item >= 14);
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
    if (cycle) grid.update(pos);
}
}
