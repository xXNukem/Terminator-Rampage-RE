#pragma once
#include "game.h"
#include "dos_angles.h"
#include <vortex/core/math/constants.h>

#include <algorithm>
#include <cmath>

namespace tr {
void attachMasks(const Data&, std::vector<Level>&);
bool actorSight(const Game&, Point from, Point to);
bool blocksShot(const Game&, int x, int y);
struct SpritePose {
    std::string file;
    int frame;
    bool mirror = false;
};
// DOS 2659h offsets these CFA slots downwards in world units before
// projection. Apply the same adjustment to the display and the sight.
inline int spriteBaseOffset(const SpritePose& pose) {
    if (pose.file == "T8006.CFA") return 14;
    if (pose.file == "CSM101X6.CFA") return 22;
    if (pose.file.compare(0, 6, "MGUARD") == 0 && pose.file.size() == 11 && pose.file[6] >= '1' &&
        pose.file[6] <= '5')
        return 9;
    return 0;
}
inline SpritePose monster(const Actor& a, Point eye, unsigned time) {
    const auto& spec = enemies.at(a.item - 12);
    std::string family = spec.art;
    if (a.item <= 13) {
        if (a.pose == 3) return {family + "X.CFA", a.age * (a.item == 12 ? 19 : 13) / (7 * cycleTicks)};
        if (a.item == 13) return {family + ".CFA", a.seekerFrame() % 11};
        if (a.pose == 1) return {family + ".CFA", 5};
        const int frame = a.viewDirection == 5 ? a.age / cycleTicks : std::abs(a.viewDirection);
        return {family + ".CFA", std::clamp(frame, 0, 4)};
    }
    const bool attacking = a.pose == 1 || a.burst > 0;
    if (a.item == 18 && (attacking || (a.pose != 3 && a.viewDirection == 1)))
        return {family + "2.CFA", a.attackFrame};
    if (a.item == 18)
        return {family + (a.pose == 3 ? "5.CFA" : "1.CFA"),
                a.pose == 3 ? int(time / cycleTicks) : a.attackFrame};
    // 3A6Dh numbers the frames of the shared action bank from zero.
    // The effect created by 3992h does not replace the actor's CFA.
    if (a.pose == 4 && a.attackFrame < 7) return {"CSM1016.CFA", std::max(0, a.attackFrame - 1)};
    if (a.item == 15 && (a.transformed || a.pose == 3)) family += "X";
    if (attacking) return {family + "6.CFA", a.attackFrame};
    if (a.pose == 3) return {family + "7.CFA", a.age * (a.item < 16 ? 11 : 8) / (7 * cycleTicks)};
    if (a.pose == 4) return {family + "6.CFA", 6};
    if (a.pose == 5) return {family + "6.CFA", std::clamp(a.attackFrame - 1, 0, 2)};
    if (a.pose == 6) return {family + "6.CFA", std::clamp(a.attackFrame - 1, 0, 4)};
    const int side = a.viewDirection == 5 ? dosOctant(a.angle, dosBearing(eye.x - a.pos.x, eye.y - a.pos.y))
                                          : a.viewDirection;
    const int rest = a.attackFrame == 1 || a.attackFrame == 2 ? a.attackFrame - 1 : 2;
    return {family + std::to_string(1 + std::abs(side)) + ".CFA", a.walking() ? 2 + a.attackFrame % 9 : rest,
            side < 0};
}
// Position deltas in the Seeker's 64-step loop (DS:0CCE). The DOS sign
// convention points down. Precompute absolute heights, with no simulation
// or RNG side effects when a rendered frame is repeated or skipped.
constexpr auto seekerHeights() {
    constexpr int changes[] = {-1, -1, -2, -2, -3, -3, -2, -2, -1, -1, 0, 0, 0, 0, 1, 1,
                               2,  2,  3,  3,  2,  2,  1,  1,  0,  0,  0, 0, 0, 0, 0, 0,
                               -1, -2, -2, -3, -3, -2, -1, 0,  0,  1,  1, 2, 1, 1, 0, -1,
                               -1, -2, -1, -1, 0,  0,  1,  2,  3,  3,  2, 2, 1, 0, 0, 0};
    std::array<int, 64> heights{};
    int z = 0;
    for (unsigned i = 0; i < heights.size(); ++i) {
        heights[i] = z;
        z -= changes[i];
    }
    return heights;
}
inline int seekerHeight(int phase) {
    constexpr auto heights = seekerHeights();
    return heights[phase % heights.size()];
}
inline int flightHeight(const Actor& actor) {
    if (actor.item == 13) {
        if (actor.pose == 3 && !actor.hp && actor.cooldown > 0) return seekerHeight(actor.cooldown - 1);
        return seekerHeight(actor.seekerPhase());
    }
    return actor.skimmerHeight() ? actor.skimmerHeight() : 60;
}
} // namespace tr
