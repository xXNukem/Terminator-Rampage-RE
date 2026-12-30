#include "render/plane_sampling.h"
#include "render/lighting.h"

#include <vortex/render/first_person/planes/plane_regions.h>
#include <vortex/render/first_person/render_workers.h>
#include <vortex/render/first_person/scene_renderer.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace tr {
namespace {
struct Fixture {
    const char* name;
    int level, x, y, yaw;
    struct Probe {
        int x, y, u, v, row;
    };
    std::array<Probe, 2> samples;
};

struct Labels {
    std::array<vortex::Texture, 14> images;
    lighting::Field field;
    Labels() {
        for (std::size_t row = 0; row < images.size(); ++row) {
            auto& texture = images[row];
            texture.width = texture.height = 64;
            for (int v = 0; v < 64; ++v)
                for (int u = 0; u < 64; ++u)
                    texture.pixels.push_back({std::uint8_t(u), std::uint8_t(v), std::uint8_t(row)});
        }
    }
};
}

void testPlaneSampling(const Data& data) {
    namespace fp = vortex::first_person;
    namespace planes = vortex::planes;
    const auto levels = loadLevels(data);
    Labels labels;
    const planes::VariantRamp ramp{8, 16, &labels,
                                   [](const void* ctx, int x, int y) {
                                       return static_cast<const Labels*>(ctx)->field.selector(x, y, true);
                                   },
                                   [](const void* ctx, std::size_t, bool, std::uint8_t row) {
                                       return &static_cast<const Labels*>(ctx)->images.at(row);
                                   }};
    // Label the UV and resident slot through an unobstructed scene to
    // distinguish an incorrect fragment from one lost to an occluder.
    vortex::PreparedRayScene empty;
    planes::RegionSet set;
    if (!set.replace({{{-256, -256}, {256, -256}, {256, 256}, {-256, 256}}}))
        throw std::runtime_error("Plane fixture geometry");
    const auto* tile = labels.images.data();
    const std::vector<planes::RegionMaterials> surfaces{{{tile}, {tile}}};
    fp::SceneStyle style;
    style.planeRepeat = 1;
    fp::RenderWorkers workers(3);
    fp::RenderBuffers buffers;
    std::vector<std::uint32_t> pixels;
    constexpr Fixture cases[] = {{"1-1", 1, 4302, 576, 384, {{{42, 21, 62, 2, 0}, {68, 90, 1, 0, 2}}}},
                                 {"1-2", 1, 3121, 192, 128, {{{42, 21, 63, 59, 0}, {69, 30, 4, 55, 0}}}},
                                 {"1-3", 1, 8128, 177, 0, {{{42, 21, 2, 63, 0}, {60, 90, 50, 59, 2}}}},
                                 {"17-2", 17, 3249, 192, 128, {{{42, 21, 36, 1, 0}, {84, 121, 31, 56, 0}}}},
                                 {"25-1", 25, 9792, 1329, 0, {{{42, 21, 2, 63, 0}, {60, 90, 50, 59, 2}}}},
                                 {"31-2", 31, 7345, 320, 128, {{{188, 31, 54, 63, 0}, {114, 64, 6, 46, 2}}}}};
    for (const auto& test : cases) {
        const auto& level = levels.at(test.level - 1);
        const Point eye{test.x / 128., test.y / 128.};
        labels.field.bind(level);
        labels.field.at(eye.x, eye.y, false, eye);
        const auto profile = planeSampling(test.yaw, ramp);
        const fp::View view{
            {eye.x, eye.y, 0}, {320, 200, 1, 0, 1, 160, 60 / 128.}, level.ceilingZ / 128., 160, empty};
        if (!workers.renderWithRegions(view, style, {set, surfaces}, {&profile}, pixels, buffers))
            throw std::runtime_error("Plane profile rejected");
        for (const auto& p : test.samples)
            if (pixels[p.y * 320 + p.x] != vortex::packOpaqueRgb(p.u, p.v, p.row))
                throw std::runtime_error(std::string("DOS plane texel or selector ") + test.name);
        if (const auto* path = std::getenv("TR_PLANE_LOG")) {
            std::ofstream out(std::filesystem::path(path) / test.name, std::ios::binary);
            if (!out.write(reinterpret_cast<const char*>(pixels.data()), pixels.size() * sizeof(pixels[0])))
                throw std::runtime_error("Plane observation failed");
        }
    }
}
}
