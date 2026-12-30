#include "assets/art.h"
#include "assets/shade_table.h"

#include <vortex/core/graphics/indexed_lighting.h>
#include <vortex/render/first_person/indexed_grid.h>
#ifdef TR_GPU
#include <SDL3/SDL_error.h>
#include <SDL3/SDL_gpu.h>
#include <SDL3/SDL_init.h>
#include <vortex/gpu/device.h>
#include <vortex/gpu/frame_readback.h>
#include <vortex/gpu/indexed_grid_scene.h>
#include <vortex/gpu/scene_renderer.h>
#endif

#include <algorithm>
#include <array>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

namespace tr {
namespace {
namespace fp = vortex::first_person;
namespace sp = vortex::sprites;
constexpr int side = 96, unit = 65536;
using Pixels = std::vector<std::uint32_t>;

// Exercise the public emission mask with an independently testable pattern.
// This odd-index rule is a test stimulus, never a game lighting rule.
Bytes emission(const Bytes& pixels) {
    Bytes result(pixels.size());
    std::transform(pixels.begin(), pixels.end(), result.begin(), [](auto index) { return index & 1; });
    return result;
}

void check(bool valid, const char* reason) {
    if (!valid) throw std::runtime_error(std::string("indexed grid ") + reason);
}

struct Materials {
    const Image& floor;
    const Image& ceiling;
    const Image& wall;
    const Palette& palette;
    Bytes columns;
    std::array<Bytes, 3> masks;

    Materials(Art& art, const std::array<const char*, 3>& names)
        : floor(art.get(names[0])), ceiling(art.get(names[1])), wall(art.get(names[2])),
          palette(art.palette()), columns(64 * 64) {
        for (auto image : {&floor, &ceiling, &wall})
            check(image->width == 64 && image->height == 64, "material size");
        // GridWallProfile takes contiguous columns. Art keeps row-major pixels.
        for (unsigned y = 0; y < 64; ++y)
            for (unsigned x = 0; x < 64; ++x)
                columns[x * 64 + y] = wall.pixels[y * 64 + x];
        masks = {emission(floor.pixels), emission(ceiling.pixels), emission(columns)};
    }
    vortex::IndexedMaterial image(unsigned slot) const {
        const auto& pixels = slot == 0 ? floor.pixels : slot == 1 ? ceiling.pixels : columns;
        return {pixels.data(), 64, 64, palette.data(), nullptr, -1, false, masks.at(slot).data()};
    }
};

#ifdef TR_GPU
struct Metal {
    struct Video {
        Video() {
            if (!SDL_InitSubSystem(SDL_INIT_VIDEO)) throw std::runtime_error(SDL_GetError());
        }
        ~Video() { SDL_QuitSubSystem(SDL_INIT_VIDEO); }
    } video;
    vortex::gpu::Device device;
    SDL_GPUDevice* open() {
        if (!device.openOffscreen(SDL_GPU_SHADERFORMAT_MSL, "metal"))
            throw std::runtime_error(SDL_GetError());
        return device.handle();
    }
    vortex::gpu::SceneRenderer target{open(), SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM};
    vortex::gpu::IndexedGridScene scene{device.handle()};
    vortex::gpu::FrameReadback transfer{device.handle()};

    void upload(const Materials& materials, vortex::IndexedLighting lights) {
        if (!target.resize(side, side) ||
            !scene.replace(
                3, lights, [&](unsigned i) { return std::optional{materials.image(i)}; }, materials.image(0),
                0))
            throw std::runtime_error(SDL_GetError());
    }
    void compare(fp::IndexedGridFrame& frame, fp::RenderWorkers& workers, const fp::IndexedGridView& view,
                 const Pixels& cpu, const std::string& label) {
        Pixels pixels;
        if (!scene.render(target.colorTarget(), frame, workers, view) ||
            !transfer.capture(target.colorTarget(), side, side, pixels))
            throw std::runtime_error(SDL_GetError());
        check(pixels.size() == cpu.size(), "Metal size");
        const auto i = std::mismatch(cpu.begin(), cpu.end(), pixels.begin()).first - cpu.begin();
        if (std::size_t(i) != cpu.size())
            throw std::runtime_error(label + " pixel " + std::to_string(i % side) + "," +
                                     std::to_string(i / side) + " CPU " + std::to_string(cpu[i]) + " Metal " +
                                     std::to_string(pixels[i]));
    }
};
#endif
} // namespace

void testIndexed(const Data& data) {
    Art art(data);
    const auto tables = shadeTable(data);
    check(tables[15][255] == 0 && tables[13][255] == 112, "original translations unavailable");
    std::array<std::array<std::uint8_t, 1>, 16> rows{};
    for (unsigned i = 0; i < rows.size(); ++i)
        rows[i][0] = std::uint8_t(i);
    std::uint8_t level = 255;
    const auto lights =
        vortex::IndexedLighting(rows, tables).withCells(&level, [](const void* ctx, int, int) {
            return *static_cast<const std::uint8_t*>(ctx);
        });
    check(lights.variants() == 17 && lights.at(0, 0, 0).handle(2) == 34, "identity handle");
    const auto transient = vortex::IndexedLighting(rows, tables, 2).resolve(2, 0);
    check(transient.translation == tables[2].data(), "transient table");
    bool rejected = false;
    try {
        (void)transient.handle(0);
    } catch (const std::out_of_range&) {
        rejected = true;
    }
    check(rejected, "transient table used as resident material");
    const auto* request = std::getenv("TR_INDEXED_METAL");
    const bool gpu = request && std::string(request) == "1";
#ifdef TR_GPU
    std::optional<Metal> metal;
    if (gpu) metal.emplace();
#else
    check(!gpu, "Metal requested on CPU-only build");
#endif

    sp::Bank bank;
    const auto& guard = art.get("TARGMGUA.CFA");
    const sp::IndexedImageSource guardSource{
        {guard.pixels.data(), guard.pixels.size(), guard.width, guard.height}};
    bank.appendIndexed(std::array{guardSource}, [](const auto& entry, auto) { return entry; });
    const auto mask = emission(guard.pixels);
    const vortex::IndexedRadiance emissive{
        mask.data(), [](const void*, vortex::Receiver, int, int, unsigned, double, double) { return 0u; },
        [](const void* ctx, double, double, std::size_t) {
            return vortex::IndexedBillboardLight{0, 0, 0, static_cast<const std::uint8_t*>(ctx)};
        }};
    std::optional<std::uint8_t> overrideLevel;
    sp::IndexedActorLayer layer;
    sp::IndexedActorBatch actors{bank, 1, {0, 4, 4}, [&](std::size_t) {
                                     return sp::IndexedActor{{5 * unit / 2, 5 * unit / 2, 0, 0},
                                                             overrideLevel};
                                 }};

    // Parallel east rays through a single row. Move the eye only between
    // samples, keeping all source coordinates invariant during each sweep.
    fp::RenderWorkers workers(2);
    fp::IndexedGridFrame frame;
    const fp::GridWallPolicy map{nullptr,
                                 [](const void*, int x, int) {
                                     return x == 4 ? fp::GridWallCell{1, fp::GridCellShape::full, false}
                                                   : fp::GridWallCell{};
                                 },
                                 [](const void*, int, int, int, unsigned) { return 2; }, nullptr, lights};
    const int slopes[]{0, 8 * unit};
    const std::vector<fp::FixedDirection> rays(side, {0, unit, 0});
    std::array<std::atomic_bool, 30> seen{};
    std::vector<fp::GridWallHit> hits;
    fp::GridTrace trace{
        {6, 5, side / 2, 1, 32 * unit, unit / 4}, map, slopes, 2, rays, seen.data(), seen.size(), hits};
    std::array<int, side / 2> distances;

    // The diagnostic palette recovers source indices even when BITENG has duplicate RGBs.
    Palette indices;
    for (unsigned i = 0; i < indices.size(); ++i)
        indices[i] = (i << 24) | 255;
    struct Sample {
        std::array<const char*, 3> names;
        int eye, planeDepth, wallScale, actorScale;
    };
    const Sample samples[] = {
        {{"FLRCPT01.IMG", "CEILNG01.IMG", "WH18L01.IMG"}, 3 * unit / 2, unit, 12, 32},
        {{"FLR02L07.SET", "CEILNG07.IMG", "WO05L07.IMG"}, unit / 2, 3 * unit / 2, 9, 16},
        {{"FLR01L31.IMG", "FLR01L31.IMG", "WSET2L31.SET"}, 5 * unit / 4, 5 * unit / 4, 11, 25}};
    unsigned frames = 0, opaque = 0, holes = 0;
    std::array<unsigned, 4> preserved{};
    for (const auto& [names, eye, planeDepth, wallScale, actorScale] : samples) {
        distances.fill(planeDepth);
        const fp::GridPlaneView camera{6, 5,   side, side / 2, 1, eye,   5 * unit / 2,    0,
                                       0, 192, 64,   0,        1, false, distances.data()};
        trace.map.lighting = lights;
        const Materials materials(art, names);
#ifdef TR_GPU
        if (metal) metal->upload(materials, lights);
#endif
        const auto draw = [&](const Palette& palette) {
            fp::IndexedGridView view{camera,
                                     palette,
                                     materials.image(0),
                                     &materials,
                                     [](const void*, int, int) { return fp::GridTiles{0, 1}; },
                                     [](const void* ctx, unsigned slot) {
                                         return static_cast<const Materials*>(ctx)->image(slot);
                                     }};
            frame.prepare(workers, view, trace, {},
                          [&](const auto& scene) -> const auto& { return layer.prepare(scene, actors); });
            Pixels cpu;
            check(frame.render(workers, view, cpu) && cpu.size() == side * side, "CPU composition");
#ifdef TR_GPU
            if (metal) metal->compare(frame, workers, view, cpu, "frame " + std::to_string(frames));
#endif
            ++frames;
            return cpu;
        };
        level = 255;
        overrideLevel.reset();
        actors.count = 0;
        const auto background = draw(indices);
        check(background.front() != indices[0] && background.back() != indices[0] &&
                  background[side * side / 2] != indices[0],
              "missing ceiling, floor or wall");
        check(hits.at(0).scale == wallScale && hits[0].depth == 4 * unit - eye, "wall depth or scale");
        actors.count = 1;
        const auto source = draw(indices);
        check(layer.billboards().size() == 1 && source != background, "missing sprite");
        const auto initialOpaque = opaque, initialHoles = holes;
        Bytes coverage(side * side);
        const auto& box = layer.billboards().front();
        check(box.half_size == actorScale && box.depth == unsigned(5 * unit / 2 - eye),
              "sprite depth or scale");
        for (const auto& col : box.columns)
            for (int y = box.first_row; y < box.past_row; ++y) {
                const auto raw = guard.pixels.at(64 * box.source_rows.at(y - box.first_row) + col.source_x);
                const auto p = y * side + col.screen_x;
                check(source[p] == (raw ? indices[raw] : background[p]), "source key");
                coverage[p] = raw;
                raw ? ++opaque : ++holes;
            }
        check(opaque > initialOpaque && holes > initialHoles, "sprite coverage");
        for (level = 0; level < 16; ++level) {
            const auto resolved = lights.at(2, 2, 32);
            check(resolved.handle(2) == 35u + level && resolved.translation == tables[level].data(),
                  "resident variant");
            const auto shaded = draw(art.palette());
            frame.columns.visit([&](int, const fp::ColumnSamples* samples, const fp::VerticalSpan&) {
                if (samples) check(samples->handle == resolved.handle(2), "wall handle");
            });
            for (std::size_t i = 0; i < shaded.size(); ++i) {
                const auto expected = art.palette()[tables[level][source[i] >> 24]];
                if (shaded[i] != expected)
                    throw std::runtime_error("incorrect translation " + std::to_string(level) + " at " +
                                             std::to_string(i % side) + "," + std::to_string(i / side));
            }
        }
        // A visible index translated to zero must still occlude the brighter wall.
        level = 4;
        overrideLevel = 15;
        const auto mixed = draw(art.palette());
        overrideLevel.reset();
        trace.map.lighting = lights.withRadiance(emissive);
        const auto emitted = draw(art.palette());
        const auto wall = trace.profile.primary(wallScale);
        for (std::size_t i = 0; i < mixed.size(); ++i) {
            const auto back = art.palette()[tables[4][background[i] >> 24]];
            check(mixed[i] == (coverage[i] ? art.palette()[0] : back), "mask after translation");
            const auto raw = source[i] >> 24;
            const auto translated = tables[4][raw];
            if ((raw & 1) && art.palette()[raw] != art.palette()[translated]) {
                const int y = int(i / side);
                const int role = coverage[i] ? 3 : y < wall[0].begin ? 0 : y >= wall[1].end ? 1 : 2;
                ++preserved[role];
            }
            check(emitted[i] == art.palette()[(raw & 1) ? raw : translated], "emission mask");
        }
    }
    check(std::all_of(preserved.begin(), preserved.end(), [](auto n) { return n != 0; }),
          "inactive emission mask");
    std::cout << "IndexedLighting " << (gpu ? "CPU + Metal" : "CPU") << " frames=" << frames
              << " pixels=" << frames * side * side << " resident=" << lights.variants()
              << " opaque=" << opaque << " holes=" << holes
              << " emission(ceiling/floor/wall/actor)=" << preserved[0] << "/" << preserved[1] << "/"
              << preserved[2] << "/" << preserved[3] << '\n';
}
}
