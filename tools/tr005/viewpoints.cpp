// Select diagnostic pivots from MAP1, before measuring either renderer.
#include "simulation/levels.h"
#include <algorithm>
#include <array>
#include <iostream>
#include <string>
#include <vector>

namespace {
struct View {
    int score = -1;
    int x = 0, y = 0, direction = 0;
    std::string kind;
};

void select(const tr::Level& level) {
    std::array<View, 3> views;
    auto inside = [&](int x, int y) {
        return x >= 1 && y >= 1 && x < level.width - 1 && y < level.height - 1;
    };
    const auto index = [&](int x, int y) {
        return y * level.width + x;
    };
    std::vector<std::string> object(level.cells.size());
    for (const auto& a : level.entities) {
        if (a.item >= 12 && a.item <= 18) continue;
        object[index(int(a.x), int(a.y))] = a.item ? "pickup" : a.sound > 0 && !a.hp ? "lamp" : "prop";
    }
    const auto clear = [&](int x, int y) {
        if (!inside(x, y)) return false;
        const auto& c = level.at(x, y);
        return c.wall < 0 && c.cap < 0 && c.door < 0 && c.diagonal < 0 && c.edge < 0 && c.exit == 0;
    };
    constexpr int dx[] = {0, 1, 0, -1}, dy[] = {1, 0, -1, 0};
    for (int y = 1; y < level.height - 1; ++y)
        for (int x = 1; x < level.width - 1; ++x) {
            if (!clear(x, y) || !object[index(x, y)].empty()) continue;
            for (int d = 0; d < 4; ++d) {
                const auto offer = [&](int i, int score, const std::string& kind) {
                    if (score > views[i].score) views[i] = {score, x * 128 + 64, y * 128 + 64, d * 128, kind};
                };
                for (int k = 1; k <= 18; ++k) {
                    const int u = x + dx[d] * k, v = y + dy[d] * k;
                    if (!inside(u, v)) break;
                    const auto& c = level.at(u, v);
                    const auto& type = object[index(u, v)];
                    if (!type.empty()) {
                        const int priority = type == (level.number % 3 ? "lamp" : "pickup") ? 100
                                             : type == "prop"                               ? 30
                                                                                            : 60;
                        offer(0, priority - std::abs(k - 3), type);
                    }
                    if (!clear(u, v)) {
                        const std::string kind = c.edge >= 0       ? "A0"
                                                 : c.transparent   ? "grate"
                                                 : c.cap >= 0      ? "box"
                                                 : c.door >= 0     ? "door"
                                                 : c.diagonal >= 0 ? "diagonal"
                                                                   : "wall";
                        const int priority = kind == "A0" || kind == "grate" ? 120
                                             : kind == "box"                 ? 95
                                             : kind == "door"                ? 80
                                             : kind == "diagonal"            ? 45
                                                                             : 10;
                        offer(1, priority - std::abs(k - 2), kind);
                        break;
                    }
                    offer(2, k, "depth");
                }
            }
        }
    for (int i = 0; i < 3; ++i) {
        auto v = views[i];
        if (v.score < 0) v = views[2];
        if (v.score < 0) throw std::runtime_error("Missing viewpoint");
        std::cout << level.number << ',' << i << ',' << v.x << ',' << v.y << ',' << v.direction << ','
                  << v.kind << ',' << v.score << '\n';
    }
}
}
int main() {
    tr::Data data("research/tr005/original");
    for (const auto& map : tr::loadLevels(data))
        select(map);
}
