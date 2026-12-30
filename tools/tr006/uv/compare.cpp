// Compare the DOS edge-table inputs, the public continuous projection and the
// Vortex 16.16 span at the sampled screen positions. No frame is rendered.
#include "simulation/dos_angles.h"
// Also compiled against archived source trees for DOS comparisons.
#if __has_include("render/lighting.h")
#include "render/lighting.h"
#else
#include "simulation/lighting.h"
#endif

#include <vortex/render/first_person/planes/horizontal_span.h>
#include <vortex/render/first_person/planes/plane_renderer.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <iostream>
#include <vector>

namespace {
struct Endpoint {
    int u, v;
};
struct Limits {
    Endpoint left, right;
};

int floorDiv(int n, int d) {
    return n / d - (n % d < 0);
}

// A142h rotates separately doubled inputs, retaining the high half of
// each product. E7F5h and E8FEh then halve both signed sums.
Endpoint rotated(int side, int depth, int yaw) {
    const int i = 511 - yaw;
    const int sine = tr::dosSine[i], cosine = tr::dosSine[i + 128];
    const auto product = [](int a, int b) {
        return floorDiv(a * b, 32768);
    };
    return {floorDiv(product(side, cosine) + product(depth, std::min(-sine, 32767)), 2),
            floorDiv(product(side, sine) + product(depth, cosine), 2)};
}

Limits endpoints(int height, int yaw, int y) {
    const int depth = height * 160 / (std::abs(y - 99) + 2);
    const int lateral = depth * 159 / 160;
    return {rotated(-lateral, depth, yaw), rotated(lateral, depth, yaw)};
}

int intensity(int x, int y, const std::vector<tr::lighting::Lamp>& lights, bool planar) {
    int level = planar ? 13 : 12;
    for (const auto& lamp : lights) {
        const int d = tr::lighting::distance(x - lamp.x, y - lamp.y);
        if (!planar) {
            level = std::min(level, tr::lighting::sourceRow(d, lamp.radius));
        } else if (d < lamp.radius) {
            const int half = lamp.radius / 2;
            level = std::min(level, std::max(0, d - half) * 13 / half);
        }
    }
    return level;
}

void compare(int eyeX, int eyeY, int yaw, int ceiling, int x, int y,
             const std::vector<tr::lighting::Lamp>& lights) {
    const auto pair = endpoints(y < 99 ? ceiling - 60 : 60, yaw, y);
    const auto a = pair.left, b = pair.right;
    // E3FBh truncates toward zero before E544h doubles the increments.
    // E5B9h and E720h advance once before the paired write.
    const int du = ((b.u - a.u) * 65536 / 320) * 2, dv = ((b.v - a.v) * 65536 / 320) * 2;
    const int u = (eyeX / 2 + a.u) * 65536 + (1 + x / 2) * du;
    const int v = (eyeY / 2 + a.v) * 65536 + (1 + x / 2) * dv;
    int sampleU = 0, sampleV = 0;
    std::uint32_t scratch{};
    vortex::first_person::composeHorizontalSpan(
        &scratch, 0, 1, {u, v, du, dv}, [](int) { return true; },
        [&](int, int i, int j) {
            sampleU = i;
            sampleV = j;
            return 0u;
        });
    const auto interpolate = [&](bool planar, bool unsignedStep) {
        const auto boundary = [&](int n) {
            return intensity(eyeX + 2 * a.u + floorDiv(2 * (b.u - a.u) * n, 8),
                             eyeY + 2 * a.v + floorDiv(2 * (b.v - a.v) * n, 8), lights, planar);
        };
        const int from = boundary(x / 40);
        int delta = (boundary(x / 40 + 1) - from) * 256;
        if (unsignedStep) delta &= 65535;
        return floorDiv(from * 256 + 16 + (x % 40 / 2) * (delta / 19), 256);
    };
    const auto direct = [&](bool plane) {
        return intensity(2 * sampleU, 2 * sampleV, lights, plane);
    };
    std::cout << sampleU << ' ' << sampleV << ' ' << direct(false) << ' ' << direct(true) << ' '
              << interpolate(false, false) << ' ' << interpolate(true, false) << ' '
              << interpolate(true, true);
    for (int angle : {yaw, yaw + 1}) {
        const vortex::CameraPose cam{eyeX / 128., eyeY / 128., (128 - angle) * vortex::math::pi / 256.};
        const auto row = vortex::planes::projectRow(cam, {320, 200, 160, 60 / 128., ceiling / 128.}, y);
        if (!row) throw std::runtime_error("Missing plane row");
        const auto texel =
            vortex::plane_material::coordinates(row->x + x * row->stepX, row->y + x * row->stepY, 64, 64, 1);
        std::cout << ' ' << texel.x << ' ' << texel.y;
    }
    std::cout << '\n';
}
}

int main() {
    int eyeX, eyeY, yaw, ceiling, count, samples;
    while (std::cin >> eyeX >> eyeY >> yaw >> ceiling >> count >> samples) {
        std::vector<tr::lighting::Lamp> lights(count);
        for (auto& lamp : lights)
            std::cin >> lamp.x >> lamp.y >> lamp.radius;
        if (samples == 0) {
            for (int k = 0; k < 200; ++k) {
                const auto p = endpoints(k < 100 ? ceiling - 60 : 60, yaw, k < 100 ? 99 - k : k - 1);
                std::cout << p.left.u << ' ' << p.left.v << ' ' << p.right.u << ' ' << p.right.v << '\n';
            }
        }
        for (int n = 0; n < samples; ++n) {
            int x, y;
            if (!(std::cin >> x >> y)) throw std::runtime_error("Missing sample");
            compare(eyeX, eyeY, yaw, ceiling, x, y, lights);
        }
    }
}
