#include <vortex/render/first_person/planes/plane_regions.h>
#include <vortex/render/first_person/regional_sampling.h>
#include <vortex/render/first_person/render_workers.h>
#include <vortex/render/first_person/walls/moving_surfaces.h>
#include <vortex/render/first_person/walls/wall_catalog.h>
#include <vortex/render/first_person/walls/wall_sampling.h>

#include <cstdint>
#include <vector>

// Standalone installed SDK. No game, data files, private headers or display.
int main() {
    using namespace vortex;
    using namespace first_person;
    PreparedRayScene scene;
    View view{{}, {128, 21, 0, 1, 4, 16, 1}, 2, 16, scene};
    view.wallAttenuation = {1, 1};
    const Texture tile{2, 1, {{20, 40, 60}, {80, 90, 100}}};
    const WallCatalog catalog{nullptr, &tile};
    SceneStyle style;
    catalog.bind(style);
    style.planeRepeat = 1;
    const std::vector<PreparedRaySurface> empty;
    MovingSurfaces moving;
    moving.caps.push_back({{-1, 2}, {1, 0}, {0, 1}, 2, 1, 0, {}, 0, 1, 0, 1, true});
    MaskedWallLayer mask{empty, nullptr, nullptr};
    mask.moving = &moving;
    style.maskedWalls = &mask;
    planes::RegionSet set;
    const std::vector<planes::RegionMaterials> surfaces;
    const RegionLayer regions{set, surfaces};
    WallSampling sampling{16, 62, 10, 0, 65536, 0, 4, 0, 80, 2};
    sampling.capU = 512;
    sampling.capV = 256;
    const RegionalSampling profile{nullptr, &sampling};
    RenderWorkers workers(2);
    RenderBuffers buffers;
    std::vector<std::uint32_t> frame;
    if (!workers.renderWithRegions(view, style, regions, profile, frame, buffers)) return 1;
    const int row = 15 * 128;
    if (frame.size() != 128 * 21 || frame[row + 56] || frame[row + 68]) return 2;
    if (frame[row + 57] != 0x14283cff || frame[row + 67] != 0x505a64ff) return 3;
    sampling.capV = 0;
    if (workers.renderWithRegions(view, style, regions, profile, frame, buffers)) return 4;
    sampling.capV = 256;
    std::vector<std::uint32_t> retry;
    if (!renderWithRegions(view, style, regions, profile, retry, buffers)) return 5;
    return retry[row + 57] == 0x14283cff && retry[row + 67] == 0x505a64ff ? 0 : 6;
}
