#include "render/scene.h"
#include "render/scene_materials.h"
#include "simulation/sprite_sampling.h"
#include <SDL3/SDL.h>
#include <vortex/platform/sdl_presentation.h>
#include <vortex/render/first_person/sprites/sprite_renderer.h>
#ifdef TR_GPU
#include <vortex/gpu/device.h>
#include <vortex/gpu/frame_readback.h>
#include <vortex/gpu/scene_renderer.h>
#endif

#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <memory>
#include <stdexcept>

namespace tr {
namespace {
namespace sp = vortex::sprites;
using Pixels = std::vector<std::uint32_t>;
constexpr std::uint32_t background = 0x010203ff;

void require(bool valid, const char* message) {
    if (!valid) throw std::runtime_error(message);
}

void controls() {
    require(sprite::decorationFrame(0) == 0 && sprite::decorationFrame(88 * cycleTicks) % 14 == 3 &&
                sprite::decorationFrame(88 * cycleTicks + 1) % 14 == 4 &&
                sprite::decorationFrame(108 * cycleTicks) % 9 == 8 &&
                sprite::decorationFrame(256 * cycleTicks) == 255 &&
                sprite::decorationFrame(256 * cycleTicks + 1) == 0, "Decoration draw phase");
    // Floor 16. The pivot of the stationary player differs by one unit
    // after a half turn. The two DOS pages store U+1 and V+1 respectively.
    const Point fan{94.5, 36.5};
    const auto front = sprite::offset(fan, dosPivot({{94.5, 35.5}, vortex::math::pi / 2}), 0);
    const auto back = sprite::offset(fan, dosPivot({{94.5, 39.5}, -vortex::math::pi / 2}), 256);
    require(front.depth == 142 && back.depth == 398, "FAN pivot");
    const auto a = sprite::bounds(front, 60, 89, 90, 256, false, true);
    const auto b = sprite::bounds(back, 60, 89, 90, 256, false, true);
    require(a && a->left == 109 && a->top == 66 && a->width == 100 && a->height == 101 &&
                a->stepX == 227 && a->stepY == 228, "FAN front");
    require(b && b->left == 142 && b->top == 87 && b->width == 35 && b->height == 36 &&
                b->stepX == 650 && b->stepY == 640, "FAN behind grate");
    sprite::Axes axes;
    const auto grid = axes.grid(*a);
    require(grid.columns->at(152 - 160 - grid.left) == 38 && grid.rows->at(66 - 100 - grid.top) == 0,
            "FAN front UV");
    const auto opposite = axes.grid(*b);
    require(opposite.columns->at(158 - 160 - opposite.left) == 40 &&
                opposite.rows->at(88 - 100 - opposite.top) == 2, "FAN rear UV");
    const auto enlarged = sprite::bounds({143, -4}, 60, 17, 26, 256, false, false, true);
    require(enlarged && enlarged->left == 117 && enlarged->top == 48 &&
                enlarged->width == 77 && enlarged->height == 118, "DFA scale depth");
}

void decoration(const Data& data, Art& art) {
    namespace video = vortex::presentation;
    const auto levels = loadLevels(data);
    int early = 0;
    for (const auto& map : levels) {
        for (const auto& cell : map.cells)
            require(cell.floor < 12, "Uncovered FLOR slot in the reference layer");
        for (const auto& flat : map.entities) {
            const auto& cell = map.at(int(flat.x), int(flat.y));
            if (!sprite::beforePlanes(flat, cell)) continue;
            require(!flat.hp && !flat.item && (cell.map1 >> 8) == 0x80, "Early MAP1 decoration");
            ++early;
        }
    }
    require(early == 1126, "Early decoration inventory");
    // Final VGA after both plane passes, captured before the HUD at DS:81BA.
    video::Display display;
    require(display.openSurface(320, 200), "CPU display");
    Scene scene(data, art, display.renderer());
    struct Sample {
        int level, x, y, yaw, u, v, color;
    };
    for (const auto& s : {Sample{19, 7232, 6848, 0, 156, 47, 21}, Sample{26, 9792, 1088, 128, 81, 103, 215},
                          Sample{30, 8384, 960, 0, 161, 31, 111}, Sample{31, 7360, 320, 128, 160, 61, 112}}) {
        Game sample(levels, s.level);
        auto& pose = sample.state.player.pose;
        pose = {{s.x / 128., s.y / 128.}, (128 - s.yaw) * vortex::math::pi / 256};
        for (auto& obj : sample.floor().actors)
            if (obj.item >= 12 && obj.item <= 18) obj.gone = true;
        sample.rebuild();
        auto* frame = scene.draw(sample, pose, 320, 200, 90, video::Backend::CPU);
        require(frame && SDL_RenderTexture(display.renderer(), frame, nullptr, nullptr), "MAP1 draw");
        const auto image = video::readFrame(display.renderer());
        SDL_Color color{};
        require(image && SDL_ReadSurfacePixel(image.get(), s.u, s.v, &color.r, &color.g, &color.b, &color.a) &&
                    vortex::packOpaqueRgb(color.r, color.g, color.b) == art.palette()[s.color],
                "MAP1 composition order");
        require(SDL_RenderPresent(display.renderer()), "MAP1 present");
    }
    Game game(levels, 16);
    game.state.player.pose = {{94.5, 35.5}, vortex::math::pi / 2};
    for (auto& actor : game.floor().actors)
        if (actor.item >= 12 && actor.item <= 18) actor.gone = true;
    game.rebuild();
    // At (166,106), FAN.CFA samples a different opaque index in each of
    // these frames. Allow repeated draws, one tick and skipped displays.
    constexpr unsigned ticks[] = {0, 0, 1, 6, 7, 7, 18, 19, 24, 25, 34};
    constexpr int frames[] = {0, 0, 0, 0, 1, 1, 2, 3, 3, 4, 5};
    for (std::size_t n = 0; n < std::size(ticks); ++n) {
        while (game.state.ticks < ticks[n]) game.tick({});
        auto* texture = scene.draw(game, game.state.player.pose, 320, 200, 90, video::Backend::CPU);
        require(texture && SDL_RenderTexture(display.renderer(), texture, nullptr, nullptr), "FAN draw");
        const auto image = video::readFrame(display.renderer());
        SDL_Color color{};
        const auto& fan = art.get("FAN.CFA", frames[n]);
        const auto index = fan.pixels[35 * fan.width + 50];
        require(image && SDL_ReadSurfacePixel(image.get(), 166, 106, &color.r, &color.g, &color.b, &color.a) &&
                    index && vortex::packOpaqueRgb(color.r, color.g, color.b) == art.palette()[index],
                "FAN presentation phase");
        require(SDL_RenderPresent(display.renderer()), "FAN present");
    }
}

#ifdef TR_GPU
struct Metal {
    vortex::gpu::Device device;
    SDL_GPUDevice* open() {
        if (!device.openOffscreen(SDL_GPU_SHADERFORMAT_MSL, "metal"))
            throw std::runtime_error(SDL_GetError());
        return device.handle();
    }
    vortex::gpu::SceneRenderer target{open(), SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM};
    vortex::gpu::Materials materials{device.handle()};
    vortex::gpu::FrameReadback transfer{device.handle()};
    Pixels pixels;
    Metal() {
        if (!materials.initialize({{nullptr, {0, 0, 0}}})) throw std::runtime_error(SDL_GetError());
    }
    void compare(const sp::Bank& bank, const std::vector<sp::Instance>& objects, int w, int h,
                 const Pixels& cpu) {
        namespace fp = vortex::first_person;
        const vortex::PreparedRayScene scene;
        const fp::View view{{}, {w, h, 1, 0, 1, 160, 0}, 2, 160, scene};
        const fp::SpriteLayer layer{&bank, &objects};
        fp::SceneStyle style;
        style.layers = &layer;
        style.layerCount = 1;
        style.ceilingColor = style.floorColor = background;
        if (!target.render(view, style, materials,
                           [](const void*, const vortex::RayHit&) { return vortex::gpu::WallTexels{}; },
                           nullptr, {}, {}, {1, 0}) ||
            !transfer.capture(target.colorTarget(), w, h, pixels))
            throw std::runtime_error(SDL_GetError());
        require(cpu == pixels, "SpriteGrid CPU/Metal");
    }
};
#endif
}

void testSpriteSampling(const Data& data) {
    controls();
    Art art(data);
    if (!SDL_InitSubSystem(SDL_INIT_VIDEO)) throw std::runtime_error(SDL_GetError());
    struct Video {
        ~Video() { SDL_QuitSubSystem(SDL_INIT_VIDEO); }
    } video;
    decoration(data, art);
    const lighting::Field field;
    const SceneMaterials materials(data, art.palette(), field);
    const auto tables = shadeTable(data);
#ifdef TR_GPU
    std::unique_ptr<Metal> metal;
    if (std::getenv("TR_INDEXED_METAL")) metal = std::make_unique<Metal>();
#endif
    for (const bool cfa : {true, false}) {
        sp::Bank bank;
        int w = 320, h = 200;
        std::size_t count = 0;
        const auto* suffix = cfa ? "CFA" : "DFA";
        for (const auto& file : data.names(suffix)) {
            for (int i = 0; i < art.frames(file); ++i) {
                const auto& img = art.get(file, i);
                w = std::max(w, img.width);
                h = std::max(h, img.height);
                const sp::IndexedImageSource image{
                    {img.pixels.data(), img.pixels.size(), img.width, img.height}, img.width / 2, img.height};
                bank.appendIndexed(std::array{image}, [](const auto& s, auto) { return s; },
                                   &materials.colors(count % lighting::rowCount));
                const auto& entry = bank.images.back();
                require(entry.indices == img.pixels && entry.texture.width == img.width &&
                            entry.texture.height == img.height, "Sprite dimensions and index mask");
                ++count;
            }
        }
        require(count == (cfa ? 750 : 530), "Sprite inventory");
        // At depth 160 each source texel appears exactly once, even on
        // odd-sized images. A unique background exposes zero-key errors.
        sprite::Axes axes;
        Pixels pixels(w * h);
        std::vector<double> depths(w * h);
        std::vector<sp::Instance> objects(1);
        std::size_t texels = 0, opaque = 0;
        for (std::size_t n = 0; n < count; ++n) {
            const auto& entry = bank.images[n];
            const int wide = entry.texture.width, high = entry.texture.height;
            const int top = h / 2 - high / 2, left = w / 2 - wide / 2;
            const auto b = sprite::bounds({160, 1}, 1 + high - high / 2, wide, high, 256, false, cfa);
            require(b && b->width == wide && b->height == high, "Native sprite projection");
            auto& obj = objects.front();
            obj = {1.25, 0, 0, 1, n, bool(n & 1)};
            obj.grid = axes.grid(*b);
            std::fill(pixels.begin(), pixels.end(), background);
            std::fill(depths.begin(), depths.end(), 100.);
            sp::render(pixels, depths, bank, objects, {}, {w, h, 160, 0});
            for (int y = 0; y < high; ++y)
                for (int x = 0; x < wide; ++x) {
                    const auto src = entry.indices[y * wide + (obj.flipX ? wide - 1 - x : x)];
                    const auto dst = (y + top) * w + left + x;
                    const auto color = art.palette()[tables[n % lighting::rowCount][src]];
                    require(pixels[dst] == (src ? color : background) &&
                                depths[dst] == (src ? 1.25 : 100.), "Sprite texel, key or depth");
                    opaque += src != 0;
                    ++texels;
                }
#ifdef TR_GPU
            if (metal) metal->compare(bank, objects, w, h, pixels);
#endif
        }
        std::cout << suffix << " frames=" << count << " texels=" << texels << " opaque=" << opaque;
#ifdef TR_GPU
        if (metal) std::cout << " Metal=" << count;
#endif
        std::cout << '\n';
    }
}
}
