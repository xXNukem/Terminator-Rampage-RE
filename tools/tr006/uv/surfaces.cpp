// Also compiled against archived source trees for DOS comparisons.
#if __has_include("render/scene.h")
#include "render/scene.h"
#else
#include "scene.h"
#endif

#include <vortex/core/math/constants.h>
#include <vortex/platform/sdl_presentation.h>
#include <vortex/gpu/presenter.h>

#include <SDL3/SDL.h>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>

namespace {
using namespace tr;
namespace video = vortex::presentation;
const std::filesystem::path lab = "research/tr006/uv";
void write(const std::string& name, const Bytes& content) {
    std::ofstream out(lab / name, std::ios::binary);
    if (!out.write(reinterpret_cast<const char*>(content.data()), content.size()))
        throw std::runtime_error(name);
}
}

int main(int argc, char** argv) {
    if (!SDL_Init(SDL_INIT_VIDEO)) throw std::runtime_error(SDL_GetError());
    struct Quit {
        ~Quit() { SDL_Quit(); }
    } quit;
    const bool gpu = argc > 1 && std::string(argv[1]) == "metal";
    const std::string suffix = argc > 1 ? argv[1] : "cpu";
    Data data("research/tr006/original");
    Art art(data);
    auto maps = loadLevels(data);
    write("FAN.CFA-0.dat", art.get("FAN.CFA", 0).pixels);
    for (const int n : {1, 7, 16, 17, 25, 31}) {
        const auto& map = maps.at(n - 1);
        const auto id = std::to_string(n);
        Bytes cells{std::uint8_t(map.ceiling), std::uint8_t(map.ceilingZ)};
        for (const auto& cell : map.cells)
            cells.push_back(std::uint8_t(cell.floor));
        write(id + ".cells", cells);
        Bytes planes;
        for (std::size_t i = 0; i < map.materials.size(); ++i) {
            const auto& m = map.materials.at(i);
            const auto& pixels = art.get(m.file, m.frame).pixels;
            if (i < std::size_t(map.numf))
                planes.insert(planes.end(), pixels.begin(), pixels.end());
            else if (n == 7 || n == 16 || n == 31)
                write(id + "-" + std::to_string(i) + ".dat", pixels);
        }
        write(id + ".planes", planes);
    }
    video::Display display;
    if (gpu) {
        if (!display.open({"UV", 320, 200, SDL_WINDOW_HIDDEN}, [](SDL_Window* w) {
                return vortex::gpu::createPresenter(w, SDL_GPU_SHADERFORMAT_MSL);
            }))
            throw std::runtime_error(SDL_GetError());
    } else if (!display.openSurface(320, 200)) {
        throw std::runtime_error(SDL_GetError());
    }
    auto* out = display.renderer();
    Scene scene(data, art, out);
    const auto sample = [&](const std::string& name, int level, int x, int y, int yaw) {
        Game game(maps, level);
        auto& p = game.state.player.pose;
        p.pos = {x / 128., y / 128.};
        p.angle = (128 - yaw) * vortex::math::pi / 256.;
        for (auto& actor : game.floor().actors) {
            if (actor.item >= 12 && actor.item <= 18) actor.gone = true;
        }
        game.state.ticks = 0;
        game.rebuild();
        auto* texture = scene.draw(game, p, 320, 200, 90, gpu ? video::Backend::GPU : video::Backend::CPU);
        if (!texture || scene.device() != gpu || !SDL_RenderTexture(out, texture, nullptr, nullptr))
            throw std::runtime_error(SDL_GetError());
        const auto frame = video::readFrame(out);
        Bytes rgb(320 * 200 * 3);
        if (!frame ||
            !SDL_ConvertPixels(320, 200, frame->format, frame->pixels, frame->pitch, SDL_PIXELFORMAT_RGB24,
                               rgb.data(), 960) ||
            !SDL_RenderPresent(out))
            throw std::runtime_error(SDL_GetError());
        write(name + "." + suffix, rgb);
    };
    sample("north", 7, 1600, 1344, 0);
    sample("south", 7, 1600, 1856, 256);
    sample("front", 16, 12096, 4544, 0);
    sample("back", 16, 12096, 5056, 256);
    sample("31-2", 31, 7360, 320, 128);
}
