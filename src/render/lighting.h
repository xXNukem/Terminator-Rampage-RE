#pragma once

#include "simulation/game.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <utility>
#include <vector>

namespace tr::lighting {
// C410h..C494h uses a maximum plus a quarter of the other component.
// 86F9h, 86FBh and 86FDh. C494h returns 14 for an exhausted
// source. C459h clamps the minimum to 12 before looking up a colour.
constexpr int rowCount = 13, outside = 14;
constexpr std::uint8_t ambient = rowCount - 1;
inline int distance(int x, int y) {
    return std::max(std::abs(x), std::abs(y)) + std::min(std::abs(x), std::abs(y)) / 4;
}
inline int sourceRow(int d, int radius) {
    if (d > radius) return outside;
    const int half = radius / 2;
    if (d < half) return 0;
    const int row = 1 + (d - half) / std::max(1, half / rowCount);
    return row < rowCount ? row : outside;
}
inline std::uint8_t shade(int d, int radius) {
    return std::uint8_t(std::min(sourceRow(d, radius), rowCount - 1));
}
// E957h computes the continuous range before integer division. Unlike
// C467h, the plane endpoint can select the terminal fill at row 13.
inline int planeRow(int d, int radius) {
    const int half = radius / 2;
    if (d >= radius) return rowCount;
    return d <= half ? 0 : (d - half) * rowCount / half;
}
struct Lamp {
    int x, y, radius;
};
inline std::vector<Lamp> sources(const Level& map) {
    std::vector<Lamp> output;
    for (const auto& p : map.entities) {
        // 20E2h..2144h reads the overloaded S byte only on non-destructible
        // MAP1 flats. EE78h..EE89h reduces its 8.8 value to five eighths.
        if (p.hp || p.sound <= 0 || map.at(int(p.x), int(p.y)).map1 >> 8 != 0x80) continue;
        output.push_back({int(p.x * Level::cellUnits), int(p.y * Level::cellUnits), p.sound * 160});
        if (output.size() == 256) break;
    }
    return output;
}

class Field {
    std::vector<Lamp> lamps, active, mobile, pending;
    int sourceX = -1, sourceY = -1;
    Lamp eye{};

    template <class Fn> void visitSources(Fn visit) const {
        visit(eye);
        for (const auto lamp : active)
            visit(lamp);
        for (const auto lamp : mobile)
            visit(lamp);
    }

public:
    void bind(const Level& level) {
        lamps = sources(level);
        sourceX = sourceY = -1;
        active.clear();
        mobile.clear();
        pending.clear();
    }
    std::size_t activeCount() const { return active.size(); }
    void observe(const ImpactLight& impact) {
        if (impact.ticks > 0 && impact.radius > 0 && pending.size() < 32)
            pending.push_back(
                {int(impact.pos.x * Level::cellUnits), int(impact.pos.y * Level::cellUnits), impact.radius});
    }
    void observe(const Actor& actor) {
        // 26AAh checks attack bit 0400 and CFA frame 8. 2E2Dh spawns
        // a separate 500-unit light when a Seeker detonates on contact.
        const bool shot =
            actor.item >= 14 && actor.item <= 17 && !actor.gone && actor.pose == 1 && actor.attackFrame == 8;
        const bool contact = actor.item == 13 && !actor.hp && actor.pose == 3 && actor.age < 12 * cycleTicks;
        if (shot || contact) observe(ImpactLight{actor.pos, 500, 1});
    }
    const Field& at(double eyeX, double eyeY, bool flash, Point anchor) {
        // 16E8h restores the normal radius. 4FDAh expands the shot frame.
        eye = {int(std::lround(eyeX * Level::cellUnits)), int(std::lround(eyeY * Level::cellUnits)),
               flash ? 1500 : 1100};
        mobile.swap(pending);
        pending.clear();
        const int fromX = int(anchor.x * Level::cellUnits);
        const int fromY = int(anchor.y * Level::cellUnits);
        if (sourceX != fromX || sourceY != fromY) {
            sourceX = fromX;
            sourceY = fromY;
            active.clear();
            for (const auto& lamp : lamps)
                if (distance(lamp.x - fromX, lamp.y - fromY) < 2048) active.push_back(lamp);
        }
        return *this;
    }

    // Bethesda's selector policy for IndexedLighting::withCells. Positions
    // are DOS units. The table address is independent of viewport resolution.
    std::uint8_t selector(int x, int y, bool plane = false) const {
        int row = plane ? rowCount : ambient;
        const auto visit = [&](Lamp lamp) {
            const int d = distance(x - lamp.x, y - lamp.y);
            row = std::min(row, plane ? planeRow(d, lamp.radius) : sourceRow(d, lamp.radius));
        };
        visitSources(visit);
        return std::uint8_t(row);
    }
    // C354h, C39Bh and C499h classify each source at the middle
    // of the face before taking separate minima at its two vertices.
    // The test is asymmetric at equality. Diagonals have no side bias.
    std::pair<int, int> wallEnds(Point a, Point b) const {
        const int ax = int(a.x * Level::cellUnits), ay = int(a.y * Level::cellUnits);
        const int bx = int(b.x * Level::cellUnits), by = int(b.y * Level::cellUnits);
        const int x = (ax + bx) / 2, y = (ay + by) / 2;
        int first = ambient, last = ambient;
        visitSources([&](Lamp lamp) {
            const bool behind =
                (ax == bx && ((eye.x <= x) != (lamp.x < x))) || (ay == by && ((eye.y <= y) != (lamp.y < y)));
            const int bias = behind ? 8 : 0;
            first = std::min(first, bias + sourceRow(distance(ax - lamp.x, ay - lamp.y), lamp.radius));
            last = std::min(last, bias + sourceRow(distance(bx - lamp.x, by - lamp.y), lamp.radius));
        });
        return {first, last};
    }
    unsigned wall(Point a, Point b, double position) const {
        const auto [first, last] = wallEnds(a, b);
        return unsigned(first + (last - first) * position);
    }
    std::uint8_t sampleWorld(double x, double y) const {
        return selector(int(x * Level::cellUnits), int(y * Level::cellUnits));
    }
};
}
