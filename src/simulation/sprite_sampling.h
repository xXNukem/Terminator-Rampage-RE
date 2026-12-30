#pragma once

#include "simulation/levels.h"
#include "simulation/dos_angles.h"
#include <vortex/render/first_person/sprites/tabulated_sprite.h>
#include <vortex/render/first_person/vertical_spans.h>

#include <algorithm>
#include <cmath>
#include <optional>
#include <vector>

namespace tr::sprite {
// DCAFh tests the signed Y byte of the MAP1 entry. A positive offset
// selects the early pass, before the opaque floor and ceiling. FLOR
// attachments have a separate lookup and can share a cell with a box.
inline bool beforePlanes(const Placement& placement, const Cell& cell) {
    const unsigned y = unsigned(placement.offsetY) & 255u;
    return cell.map1 == (0x8000 | placement.flat) && y > 0 && y < 128;
}

// DEE5h uses the low byte of DS:8ACEh for map decoration. B14Ah
// advances that counter after the frame, as on the HUD at 4201h.
inline int decorationFrame(unsigned ticks) {
    return int(((ticks ? ticks - 1 : 0) / cycleTicks) & 255u);
}

struct Offset {
    int depth, side;
};

// A142h doubles each operand and keeps the signed high word of each
// product *before* adding. NEG maps -32768 to +32767 on overflow.
inline Offset offset(Point point, Point eye, int direction) {
    const int dx = int(std::lround((point.x - eye.x) * Level::cellUnits));
    const int dy = int(std::lround((point.y - eye.y) * Level::cellUnits));
    const int sine = dosSine[direction], cosine = dosSine[direction + 128];
    const auto product = [](int distance, int factor) {
        return int(std::floor(distance * factor / 32768.));
    };
    return {product(dx, sine) + product(dy, cosine),
            product(dx, cosine) + product(dy, std::min(-sine, 32767))};
}

struct Bounds {
    int left, top, width, height, stepX, stepY;
};

// B2D5h halves the inclusive limits (319,199). D270h anchors a CFA
// at its upper edge. D4E1h subtracts the projected height for a DFA.
// D2B4h/D48Eh change the scale depth only after projecting the anchor.
inline std::optional<Bounds> bounds(Offset view, int eyeMinusBase, int width, int height,
                                    int scale, bool reduced, bool upper, bool enlarge = false) {
    using vortex::sprites::GridProjection;
    constexpr int focal = 160;
    const int wide = width * scale / 256;
    int high = height * scale / 256;
    if (reduced) high = high * 192 / 256;
    const int elevation = eyeMinusBase - (upper ? high : 0);
    auto x = GridProjection::project(view.side * focal, view.depth, wide * focal, wide * focal);
    auto y = GridProjection::project(elevation * focal, view.depth, high * focal, high * focal);
    if (!x || !y) return {};
    if (enlarge) {
        const auto size = GridProjection::project(wide * focal, view.depth / 4, high * focal, high * focal);
        if (!size) return {};
        x->scale = size->column;
        y->scale = size->scale;
    }
    if (!x->scale || !y->scale) return {};
    // 861Dh/8633h truncate each 8.8 step before multiplying by the
    // distance from the unclipped edge. Mirroring follows truncation.
    return Bounds{159 + x->column - x->scale / 2, 99 + y->column - (upper ? 0 : y->scale),
                  x->scale, y->scale, width * 256 / x->scale, height * 256 / y->scale};
}

// Tables describe the entire uncut image. Vortex clips, mirrors, tests
// depth and samples the original index mask on both rendering backends.
struct Axes {
    std::vector<int> columns, rows;
    static void fill(std::vector<int>& axis, int count, int step) {
        const vortex::first_person::VerticalSpan span{0, count, 0, 0, step, 256, 0};
        axis.resize(count);
        for (int i = 0; i < count; ++i)
            axis[i] = int(vortex::first_person::spanNumerator(span, i) / span.divisor);
    }
    vortex::sprites::SpriteGrid grid(const Bounds& b) {
        fill(columns, b.width, b.stepX);
        fill(rows, b.height, b.stepY);
        return {b.left - 160, b.top - 100, &columns, &rows};
    }
};
} // namespace tr::sprite
