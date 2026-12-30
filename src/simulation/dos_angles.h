#pragma once
#include "simulation/game.h"
#include <vortex/core/math/constants.h>

#include <algorithm>
#include <array>
#include <cmath>

namespace tr {
// DS:6DD0h stores 512 sine values plus another quarter turn. The
// independently rounded tail matters for cosines in the fourth quadrant.
inline const auto dosSine = [] {
    std::array<int, 640> values{};
    for (int i = 0; i < 640; ++i)
        values[i] = std::min(32767, int(std::lround(32768 * std::sin(i * vortex::math::pi / 256.))));
    // Differences of one unit from the nearest mathematical integer.
    for (int i : {51,  53,  55,  63,  64,  68,  82,  83,  89,  90,  97,  98,  102, 105, 109, 112, 113, 116,
                  119, 120, 121, 122, 123, 126, 130, 133, 134, 135, 136, 137, 140, 143, 144, 147, 151, 154,
                  158, 159, 166, 167, 173, 188, 192, 193, 262, 265, 273, 274, 279, 475, 477, 480, 485, 486,
                  489, 490, 494, 495, 496, 497, 500, 501, 503, 504, 506, 508, 509, 510, 511, 563, 565, 567,
                  570, 575, 576, 578, 580, 582, 585, 589, 591, 594, 595, 596, 598, 599, 601, 602, 609, 610,
                  614, 616, 617, 618, 620, 621, 624, 625, 628, 631, 632, 633, 634, 635, 638})
        ++values[i];
    for (int i : {4,   6,   8,   9,   16,  17,  18,  22,  23,  35,  219, 221, 230, 233, 234, 238, 239, 240,
                  241, 245, 247, 248, 250, 252, 307, 309, 311, 319, 320, 324, 326, 329, 335, 338, 339, 343,
                  345, 346, 353, 354, 358, 360, 361, 362, 365, 368, 369, 372, 375, 376, 377, 378, 379, 382,
                  386, 389, 390, 391, 392, 393, 396, 399, 400, 403, 407, 410, 414, 415, 444, 448, 518, 530})
        --values[i];
    return values;
}();

inline int dosDirection(double radians) {
    constexpr double turn = vortex::math::pi / 256.;
    return (128 - int(std::lround(std::remainder(radians, 2 * vortex::math::pi) / turn))) & 511;
}

// 4AC0h interpolates 64 directions per octant. DOS zero points along
// positive Y. Its quadrant reflections use 127, 255 and 511.
inline int dosBearing(double dx, double dy) {
    const int x = int(std::abs(dx) * Level::cellUnits);
    const int y = int(std::abs(dy) * Level::cellUnits);
    int angle = x > y ? 127 - (64 * y) / x : (64 * x) / std::max(y, 1);
    if (dy < 0 && y) angle = 255 - angle;
    if (dx < 0 && x) angle = 511 - angle;
    return angle;
}

// 3BD5h divides the difference into eight sectors before choosing
// the directional CFA. Negative values select its mirrored version.
inline int dosOctant(double radians, int toEye) {
    constexpr int sides[] = {0, -1, -2, -3, 4, 3, 2, 1};
    return sides[((dosDirection(radians) - toEye + 32) & 511) >> 6];
}

// 354Dh/B609h use the signed high word of IMUL, rounding down even for
// negative products. The magnitude is a signed 16-bit operand.
inline Point dosDisplacement(int direction, int magnitude) {
    const auto component = [&](int index) {
        const int product = dosSine[index] * magnitude;
        return std::floor(product / 65536.) / Level::cellUnits;
    };
    return {component(direction & 511), component((direction & 511) + 128)};
}

inline Point dosPivot(const Pose& pose) {
    const auto delta = dosDisplacement(dosDirection(pose.angle) + 256, 30);
    return {pose.pos.x + delta.x, pose.pos.y + delta.y};
}

inline Point updateLampOrigin(Point last, Point eye) {
    // 86FFh stores a sum, so travelling between two sectors with
    // equal sums does not refresh the active lamps. Sample independently
    // of the rendering cadence and interpolation.
    const auto sector = [](Point p) {
        return (int(p.x * 128) >> 9) + (int(p.y * 128) >> 9);
    };
    return sector(eye) == sector(last) ? last : eye;
}
} // namespace tr
