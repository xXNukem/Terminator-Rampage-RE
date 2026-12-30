#include "render/scene.h"
#include "simulation/geometry.h"
#include "render/scene_materials.h"

#include <vortex/core/math/constants.h>
#include <vortex/platform/sdl_presentation.h>
#ifdef TR_GPU
#include <vortex/gpu/presenter.h>
#endif

#include <array>
#include <cstdint>
#include <cstdlib>
#include <memory>
#include <numeric>
#include <stdexcept>
#include <vector>

namespace tr {
namespace {
void require(bool ok, const char* message) {
    if (!ok) throw std::runtime_error(message);
}

void checkBanks(const Data& data, Art& art, const Level& map) {
    lighting::Field field;
    field.bind(map);
    field.at(1, 1, false, {1, 1});
    SceneMaterials materials(data, art.palette(), field);
    std::array<std::uint8_t, 256> indices{};
    std::iota(indices.begin(), indices.end(), 0);
    materials.bind({{indices.data(), indices.size(), 16, 16}});
    const auto table = shadeTable(data);
    require(materials.sources().size() == 14, "Unexpected number of resident surfaces");
    for (unsigned row = 0; row <= 13; ++row) {
        const auto& texture = materials.bank(row).textures.front();
        require(materials.sources()[row].texture == &texture, "Surface lost its atlas slot");
        for (auto index : indices) {
            const auto c = texture.pixels[index];
            const auto output = row == 13 ? 112 : table[row][index];
            require(vortex::packOpaqueRgb(c.r, c.g, c.b) == art.palette()[output],
                    "Regional scene palette translation");
        }
    }
    // Floor 11 has no static emitters. A light behind the face receives
    // the C499h penalty. The same light on the visible side wins.
    require(materials.at({11, 1}) == 12 && field.selector(1408, 128, true) == 13,
            "Terminal plane and wall rows");
    const Point a{11, 1}, b{11, 2};
    field.observe(ImpactLight{{11.25, 1.5}, 500, 1});
    field.at(1, 1, false, {1, 1});
    require(field.wall(a, b, 0) == 8 && field.wall(a, b, 1) == 8 && materials.at(a) == 0,
            "Back light on wall or sprite");
    field.observe(ImpactLight{{10.75, 1.5}, 500, 1});
    field.at(1, 1, false, {1, 1});
    require(field.wall(a, b, .5) == 0, "Front light on wall");
    field.at(1, 1, false, {1, 1});
    require(field.wall(a, b, .5) == 12 && materials.at(a) == 12, "Stale translated material");
}

// The DOS wall at (9088,3456)..(9216,3456) receives the same selector
// at both ends. Pixel (70,95) samples index 22. See tools/tr008/mobile.py.
void mobile(Scene& scene, Game game, vortex::presentation::Display& display, bool metal, const Palette& pal) {
    using vortex::presentation::Backend;
    const auto sample = [&](int expected) {
        auto* texture =
            scene.draw(game, game.state.player.pose, 320, 200, 90, metal ? Backend::GPU : Backend::CPU);
        auto* renderer = display.renderer();
        require(texture && scene.device() == metal && SDL_RenderTexture(renderer, texture, nullptr, nullptr),
                "Mobile receiver rendering");
        const auto frame = vortex::presentation::readFrame(renderer);
        SDL_Color c{};
        require(frame && SDL_ReadSurfacePixel(frame.get(), 70, 95, &c.r, &c.g, &c.b, &c.a) &&
                    vortex::packOpaqueRgb(c.r, c.g, c.b) == pal[expected],
                "Mobile receiver color or phase");
        require(SDL_RenderPresent(renderer), SDL_GetError());
    };
    struct Pulse {
        int y, radius, cycles, index;
    };
    for (const auto pulse : {Pulse{3276, 300, 10, 187}, Pulse{3156, 500, 2, 57}, Pulse{2856, 1000, 7, 57},
                             Pulse{3756, 500, 4, 110}}) {
        sample(110);
        game.impactLight({9152. / 128, pulse.y / 128.}, pulse.radius, pulse.cycles);
        sample(pulse.index);
        for (int tick = 1; tick < pulse.cycles * cycleTicks; ++tick)
            game.tick({});
        sample(pulse.index);
        game.tick({});
        sample(110);
    }
}

std::vector<Uint8> doorFrame(const Game& game, Scene& scene, vortex::presentation::Display& display,
                             bool metal, int w = 320, int h = 200) {
    namespace v = vortex::presentation;
    auto* texture =
        scene.draw(game, game.state.player.pose, w, h, 90, metal ? v::Backend::GPU : v::Backend::CPU);
    auto* renderer = display.renderer();
    require(texture && scene.device() == metal && SDL_RenderTexture(renderer, texture, nullptr, nullptr),
            "Door render backend");
    const auto image = v::readFrame(renderer, SDL_PIXELFORMAT_RGB24);
    require(image && image->w == w && image->h == h, "Door frame size");
    std::vector<Uint8> pixels;
    pixels.reserve(w * h * 3);
    for (int row = 0; row < h; ++row) {
        const auto* start = static_cast<const Uint8*>(image->pixels) + row * image->pitch;
        pixels.insert(pixels.end(), start, start + w * 3);
    }
    require(SDL_RenderPresent(renderer), SDL_GetError());
    return pixels;
}

// At full travel the static jamb used to win the depth test, producing
// exactly the same image as an empty doorway. Check both approaches.
void hingeFrames(const Data& data, Art& art, const std::vector<Level>& levels, int w, int h) {
    namespace v = vortex::presentation;
    v::Display cpu;
    require(cpu.openSurface(w, h), SDL_GetError());
    Scene software(data, art, cpu.renderer());
#ifdef TR_GPU
    v::Display gpu;
    std::unique_ptr<Scene> device;
    if (std::getenv("TR_INDEXED_METAL")) {
        require(gpu.open({"Hinge", w, h, SDL_WINDOW_HIDDEN},
                         [](SDL_Window* win) {
                             return vortex::gpu::createPresenter(win, SDL_GPU_SHADERFORMAT_MSL);
                         }),
                SDL_GetError());
        device = std::make_unique<Scene>(data, art, gpu.renderer());
    }
#endif
    Game game(levels);
    for (auto& actor : game.floor().actors)
        actor.gone = true;
    const auto render = [&] {
        game.rebuild();
        std::array<std::vector<Uint8>, 2> images;
        images[0] = doorFrame(game, software, cpu, false, w, h);
#ifdef TR_GPU
        if (device) images[1] = doorFrame(game, *device, gpu, true, w, h);
#endif
        return images;
    };
    // DSW02L01 has transparent texels. WDOORL01 is opaque and
    // turns onto the perpendicular wall.
    for (bool vertical : {true, false}) {
        const int index = vertical ? 28 * game.level().width + 19 : 8 * game.level().width + 29;
        require(game.level().cells.at(index).door == 0, "Missing hinge fixture");
        for (bool reverse : {false, true}) {
            for (double yaw : {0., .38}) {
                const double angle = yaw + (reverse ? vortex::math::pi : 0.);
                game.state.player.pose =
                    vertical ? Pose{{reverse ? 20.75 : 18.25, 28.5}, angle}
                             : Pose{{29.5, reverse ? 9.75 : 7.25}, angle + vortex::math::pi / 2};
                auto& doors = game.floor().doors;
                doors.clear();
                const auto bare = render();
                doors.push_back({index});
                for (unsigned travel = doorTicks - cycleTicks; travel <= doorTicks; ++travel) {
                    doors.front().motion = vortex::SlidingOpening(doorTicks, travel, true);
                    const auto frame = render();
                    // In HD compare every pixel affected by the leaf on
                    // either backend. The bare room can already differ on
                    // texel boundaries. VGA must match over the entire view.
                    int changed = 0;
                    for (std::size_t k = 0; k < frame[0].size(); k += 3) {
                        const auto same = [k](const auto& a, const auto& b) {
                            return a[k] == b[k] && a[k + 1] == b[k + 1] && a[k + 2] == b[k + 2];
                        };
                        const bool metal = !frame[1].empty();
                        const bool affected = !same(frame[0], bare[0]) || (metal && !same(frame[1], bare[1]));
                        if (metal && (affected || w == 320))
                            require(same(frame[0], frame[1]), "Hinge CPU/Metal mismatch");
                        changed += affected;
                    }
                    require(changed > w * h / 100, "Hinge texture lost against jamb");
                }
            }
        }
    }
}

// Exercise material selection, transparency and depth with the actual
// installed doors. Retain one prior frame, never a capture on disk.
void slidingFrames(const std::vector<Level>& levels, Scene& software, vortex::presentation::Display& cpu,
                   Scene* device = nullptr, vortex::presentation::Display* gpu = nullptr) {
    std::array<bool, 4> seen{};
    for (const auto& map : levels) {
        for (int i = 0; i < int(map.cells.size()); ++i) {
            const int kind = map.cells[i].door;
            if (kind <= 0 || seen.at(kind)) continue;
            const auto frame = geometry::doorPose(map, Door{i}, {0, 0}).parts[0].line;
            const bool vertical = frame.a.x == frame.b.x;
            const int x = i % map.width, y = i / map.width;
            if (map.at(x - vertical, y - !vertical).wall >= 0) continue;
            Game game(levels, map.number);
            for (auto& actor : game.floor().actors)
                actor.gone = true;
            auto& camera = game.state.player.pose;
            camera = vertical ? Pose{{x - .75, y + .5}, 0} : Pose{{x + .5, y - .75}, vortex::math::pi / 2};
            for (auto& door : game.floor().doors) {
                if (door.index != i) continue;
                std::vector<Uint8> previous;
                for (int phase = 0; phase <= 7; ++phase) {
                    door.motion = vortex::SlidingOpening(doorTicks, phase * cycleTicks, true);
                    game.rebuild();
                    auto pixels = doorFrame(game, software, cpu, false);
                    require(pixels != previous, "Door phase did not change");
                    if (device)
                        require(doorFrame(game, *device, *gpu, true) == pixels, "Door CPU/Metal mismatch");
                    previous.swap(pixels);
                }
                seen[kind] = true;
            }
            if (seen[1] && seen[2] && seen[3]) return;
        }
    }
    throw std::runtime_error("Missing door motion");
}

void checkFrame(Scene& scene, const Game& game, vortex::presentation::Display& display, bool metal) {
    namespace v = vortex::presentation;
    const auto backend = metal ? v::Backend::GPU : v::Backend::CPU;
    auto* texture = scene.draw(game, game.state.player.pose, 320, 200, 90, backend);
    require(texture && scene.device() == metal &&
                SDL_RenderTexture(display.renderer(), texture, nullptr, nullptr),
            "Regional renderer or implicit fallback");
    const auto frame = v::readFrame(display.renderer());
    require(frame && frame->w == 320 && frame->h == 200, "Native world dimensions");
    // DOS fixture 11-2. These four different source texels used to be
    // multiplied by 92/255. Values here are DAC colors at A000h.
    struct Sample {
        int x, y;
        Uint8 r, g, b;
    };
    constexpr Sample samples[] = {
        {70, 95, 20, 20, 32}, {40, 97, 24, 24, 36}, {75, 99, 28, 28, 40}, {198, 101, 20, 20, 32}};
    for (const auto& p : samples) {
        SDL_Color c{};
        require(SDL_ReadSurfacePixel(frame.get(), p.x, p.y, &c.r, &c.g, &c.b, &c.a) && p.r == c.r &&
                    p.g == c.g && p.b == c.b,
                "DOS terminal wall texel");
    }
    require(SDL_RenderPresent(display.renderer()), SDL_GetError());
}
}

void testMaterials(const Data& data) {
    Art art(data);
    const auto levels = loadLevels(data);
    checkBanks(data, art, levels.at(10));
    Game game(levels, 11);
    game.state.player.pose = {{9792 / 128., 2240 / 128.}, vortex::math::pi / 2};
    for (auto& actor : game.floor().actors)
        if (actor.item >= 12 && actor.item <= 18) actor.gone = true;
    game.state.ticks = 86 * cycleTicks;
    game.rebuild();

    require(SDL_Init(SDL_INIT_VIDEO), SDL_GetError());
    struct Quit {
        ~Quit() { SDL_Quit(); }
    } quit;
    hingeFrames(data, art, levels, 320, 200);
    hingeFrames(data, art, levels, 960, 540);
    vortex::presentation::Display cpu;
    require(cpu.openSurface(320, 200), SDL_GetError());
    Scene software(data, art, cpu.renderer());
    checkFrame(software, game, cpu, false);
    mobile(software, game, cpu, false, art.palette());
#ifdef TR_GPU
    if (std::getenv("TR_INDEXED_METAL")) {
        vortex::presentation::Display gpu;
        require(
            gpu.open({"Regional", 320, 200, SDL_WINDOW_HIDDEN},
                     [](SDL_Window* w) { return vortex::gpu::createPresenter(w, SDL_GPU_SHADERFORMAT_MSL); }),
            SDL_GetError());
        Scene device(data, art, gpu.renderer());
        checkFrame(device, game, gpu, true);
        mobile(device, game, gpu, true, art.palette());
        slidingFrames(levels, software, cpu, &device, &gpu);
        checkFrame(device, game, gpu, true);
        return;
    }
#endif
    slidingFrames(levels, software, cpu);
}
}
