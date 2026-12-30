// Compare the private world.py samples with the actual public CPU / GPU paths.
#include "ui/hud.h"
#ifndef TR003
#include "simulation/dos_angles.h"
#endif
#include "render/scene.h"
#include "render/lighting.h"
#include <vortex/core/math/constants.h>
#include <vortex/gpu/presenter.h>
#include <vortex/platform/sdl_presentation.h>
#include <array>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <stdexcept>
using namespace tr;
namespace v = vortex::presentation;

namespace {
using RGB = std::array<Uint8, 320 * 200 * 3>;
RGB pixels(SDL_Renderer* renderer) {
    auto frame = v::readFrame(renderer);
    RGB bytes{};
    if (!frame || !SDL_ConvertPixels(320, 200, frame->format, frame->pixels, frame->pitch,
                                     SDL_PIXELFORMAT_RGB24, bytes.data(), 960))
        throw std::runtime_error(SDL_GetError());
    return bytes;
}
int mainCompare() {
    std::string root = "research/tr004/";
    Data data(root + "original");
    Art art(data);
    auto maps = loadLevels(data);
    v::Display cpu, gpu;
    if (!cpu.openSurface(320, 200) ||
        !gpu.open({"World comparison", 320, 200, SDL_WINDOW_HIDDEN},
                  [](SDL_Window* w) { return vortex::gpu::createPresenter(w, SDL_GPU_SHADERFORMAT_MSL); }))
        throw std::runtime_error(SDL_GetError());
    Scene software(data, art, cpu.renderer()), metal(data, art, gpu.renderer());
    Hud hud(art, cpu.renderer());
    hud.toggleTarget(); // The DOS probe sets bit 0100h of DS:1018h.
    std::cout << "floor,eyeX,eyeY,yaw,pivotX,pivotY,eyeError,lamps,tableErrors,active,activeErrors,mobile,"
                 "radarHash,radarErrors,ceilingMAE,wallsMAE,floorMAE,cpuMetalMAE\n";
    bool verified = maps.size() == 32;
    for (auto& map : maps) {
        auto folder = root + "worldB/" + std::to_string(map.number) + "/dos/";
        std::ifstream read(folder + "READ.RAW", std::ios::binary);
        unsigned short reg[14]{};
        if (!read.seekg(-28, std::ios::end).read(reinterpret_cast<char*>(reg), 28) ||
            (reg[4] & 255) + 1 != map.number || reg[3] != 60 || !reg[5])
            throw std::runtime_error("Invalid capture for floor " + std::to_string(map.number));
        std::ifstream shot(folder + "SHOT00.RAW", std::ios::binary);
        std::array<Uint8, 64000> vga{};
        std::array<Uint8, 3368> ds{};
        if (!shot.read(reinterpret_cast<char*>(vga.data()), vga.size())
                 .read(reinterpret_cast<char*>(ds.data()), ds.size()))
            throw std::runtime_error("Incomplete capture");
        auto word = [&](int addr) {
            int n = addr - 0x79de;
            return int(ds.at(n)) + 256 * ds.at(n + 1);
        };
        // Preserve the actual observer before the diagnostic relocation.
        // 86FFh is invalidated on load and reused while the sector sum agrees.
        unsigned short before[14]{};
        if (!read.seekg((870 - 790) * 28).read(reinterpret_cast<char*>(before), 28))
            throw std::runtime_error("Missing origin");
        Game game(maps, map.number);
        auto& p = game.state.player.pose;
        p.angle = (128 - int(reg[2])) * vortex::math::pi / 256;
        const int x = int(map.startX * 128), y = int(map.startY * 128);
        p.pos = {x / 128., y / 128.};
#ifndef TR003
        // The TSR moved at pulse 875. At 876 the entry to B007h
        // can precede B609h or follow it, depending on the BIOS phase.
        unsigned short first[14]{};
        if (!read.seekg((876 - 790) * 28).read(reinterpret_cast<char*>(first), 28))
            throw std::runtime_error("Missing relocation");
        game.lampOrigin =
            updateLampOrigin({before[0] / 128., before[1] / 128.}, {first[0] / 128., first[1] / 128.});
        const auto eye = dosPivot(p);
#else
        Point eye{p.pos.x - 15 * std::cos(p.angle) / 128., p.pos.y - 15 * std::sin(p.angle) / 128.};
#endif
        game.tick({});
        const auto error = std::abs(128 * eye.x - reg[0]) + std::abs(128 * eye.y - reg[1]);
#ifndef TR003
        int anchorX = int(game.lampOrigin.x * 128), anchorY = int(game.lampOrigin.y * 128);
#else
        int anchorX = int(std::lround(eye.x * 128)), anchorY = int(std::lround(eye.y * 128));
#endif
        auto lamps = lighting::sources(map);
        int errors = std::abs(int(lamps.size()) - word(0x7aa0)), active = 0, diff = 0;
        int counter = 0;
        for (auto lamp : lamps) {
            const auto matches = [&](int a, int r) {
                return word(a) == lamp.x && word(a + 2) == lamp.y && word(a + 4) == r;
            };
            const int pos = counter++;
            errors += !matches(0x7aa2 + pos * 6, lamp.radius * 8 / 5);
            if (lighting::distance(lamp.x - anchorX, lamp.y - anchorY) < reg[13]) {
                diff += !matches(0x81f6 + 6 * active, lamp.radius);
                ++active;
            }
        }
        diff += std::abs(active + 1 - word(0x81ee));
        auto draw = [&](v::Display& display, Scene& scene, bool device) {
            auto* r = display.renderer();
            auto* t = scene.draw(game, p, 320, 200, 90, device ? v::Backend::GPU : v::Backend::CPU);
            if (!t || !SDL_RenderTexture(r, t, nullptr, nullptr) || scene.device() != device)
                throw std::runtime_error(SDL_GetError());
            auto frame = pixels(r);
            if (!SDL_RenderPresent(r)) throw std::runtime_error(SDL_GetError());
            return frame;
        };
        auto a = draw(cpu, software, false), b = draw(gpu, metal, true);
        hud.draw(game, 0);
        auto overlay = pixels(cpu.renderer());
        unsigned hash = 2166136261u;
        int radar = 0;
        std::array<int, 3> total{}, count{};
        double delta = 0;
        for (int j = 0; j < 200; ++j)
            for (int i = 0; i < 320; ++i) {
                int k = j * 320 + i;
                auto color = art.palette()[vga[k]];
                bool different = false;
                for (int c = 0; c < 3; ++c) {
                    auto byte = int((color >> (24 - 8 * c)) & 255);
                    if (int(overlay[3 * k + c]) != byte) different = true;
                    delta += std::abs(a[3 * k + c] - b[3 * k + c]);
                    // Fixed rectangles, avoiding meters, weapons, crosshair and radar.
                    int band = j < 65 ? 0 : j < 125 ? 1 : 2;
                    if ((j >= 21 && j < 65 && i >= 42 && i < 278) ||
                        (j >= 75 && j < 125 && ((i >= 10 && i < 92) || (i >= 181 && i < 242))) ||
                        (j >= 140 && j < 170 && i >= 50 && i < 117)) {
                        total[band] += std::abs(a[3 * k + c] - byte);
                        ++count[band];
                    }
                }
                if (j >= 114 && j < 172 && i >= 252 && i < 318) {
                    hash = (hash ^ vga[k]) * 16777619u;
                    radar += different;
                }
            }
        if (error || errors || diff || radar || delta) verified = false;
        std::cout << map.number << ',' << reg[0] << ',' << reg[1] << ',' << reg[2] << ',' << x << ',' << y
                  << ',' << error << ',' << lamps.size() << ',' << errors << ',' << active << ',' << diff
                  << ',' << reg[8] << ",0x" << std::hex << hash << std::dec << ',' << radar << std::fixed
                  << std::setprecision(4);
        for (int n = 0; n < 3; ++n)
            std::cout << ',' << double(total[n]) / count[n];
        std::cout << ',' << delta / a.size() << std::endl;
    }
#ifdef TR003
    (void)verified;
    return 0;
#else
    return verified ? 0 : 1;
#endif
}
}
int main() {
    if (!SDL_Init(SDL_INIT_VIDEO)) throw std::runtime_error(SDL_GetError());
    const int result = mainCompare();
    SDL_Quit();
    return result;
}
