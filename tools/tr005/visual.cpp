// Read back the same native 320x200 surfaces as --original. No resampling or capture overlay.
// Also compiled against archived source trees for DOS comparisons.
#if __has_include("render/scene.h")
#include "render/scene.h"
#include "render/lighting.h"
#else
#include "scene.h"
#include "simulation/lighting.h"
#endif
#include "simulation/dos_angles.h"
#include <vortex/core/math/constants.h>
#include <vortex/gpu/presenter.h>
#include <vortex/platform/sdl_presentation.h>
#include <SDL3/SDL.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
namespace fs = std::filesystem;
namespace v = vortex::presentation;
using namespace tr;
const fs::path lab = "research/tr005";
const fs::path prior = "research/tr004/worldB";
using RGB = std::array<Uint8, 320 * 200 * 3>;

void require(bool ok, const std::string& message) {
    if (!ok) throw std::runtime_error(message);
}

template <class T> void dump(const fs::path& path, const T& bytes) {
    std::ofstream out(path, std::ios::binary);
    require(bool(out.write(reinterpret_cast<const char*>(bytes.data()), bytes.size())),
            "Write " + path.string());
}

RGB render(Scene& scene, const Game& game, v::Display& display, bool metal) {
    auto* out = display.renderer();
    auto* texture =
        scene.draw(game, game.state.player.pose, 320, 200, 90, metal ? v::Backend::GPU : v::Backend::CPU);
    require(texture && scene.device() == metal && SDL_RenderTexture(out, texture, nullptr, nullptr),
            SDL_GetError());
    const auto frame = v::readFrame(out);
    RGB bytes{};
    require(frame && frame->w == 320 && frame->h == 200 &&
                SDL_ConvertPixels(320, 200, frame->format, frame->pixels, frame->pitch, SDL_PIXELFORMAT_RGB24,
                                  bytes.data(), 960) &&
                SDL_RenderPresent(out),
            SDL_GetError());
    return bytes;
}

using Row = std::array<std::uint16_t, 22>;
Row read(const fs::path& folder, int row, int fields) {
    std::ifstream input(folder / "READ.RAW", std::ios::binary);
    Row values{};
    require(bool(input.seekg(row * fields * 2).read(reinterpret_cast<char*>(values.data()), fields * 2)),
            "No sample in " + folder.string());
    return values;
}

void compare(const fs::path& root, bool partial, bool gpu) {
    fs::create_directories(root);
    Data data(lab / "original");
    Art art(data);
    auto maps = loadLevels(data);
    v::Display cpu, metal;
    require(cpu.openSurface(320, 200), SDL_GetError());
    if (gpu)
        require(metal.open(
                    {"DOS pair", 320, 200, SDL_WINDOW_HIDDEN},
                    [](SDL_Window* w) { return vortex::gpu::createPresenter(w, SDL_GPU_SHADERFORMAT_MSL); }),
                SDL_GetError());
    Scene software(data, art, cpu.renderer());
    std::unique_ptr<Scene> device;
    if (gpu) device = std::make_unique<Scene>(data, art, metal.renderer());
    std::array<Uint8, 768> palette{};
    for (int i = 0; i < 256; ++i) {
        const auto color = art.palette()[i];
        for (int ch = 0; ch < 3; ++ch)
            palette[3 * i + ch] = Uint8(color >> (24 - 8 * ch));
    }
    dump(root / "palette.rgb", palette);
    std::ofstream log(root / "views.csv");
    log << "id,pivotX,pivotY,eyeX,eyeY,z,yaw,cycle,lamps,active,radius,ceilingUnits,floor,ceiling,front,"
           "distance,originX,originY,metalErrors\n";
    int count = 0;
    for (const auto& map : maps) {
        auto mat = [&](int id) {
            if (id < 0) return std::string("-");
            const auto& m = map.materials.at(id);
            return m.file + "." + std::to_string(m.frame);
        };
        const auto level = std::to_string(map.number);
        for (int view = 0; view < 4; ++view) {
            const auto dir = (view ? lab / "turn" : prior) / level / "dos";
            if (view && partial && !fs::exists(dir / "READ.RAW")) continue;
            const auto row = read(dir, view ? (view + 1) * 72 - 1 : 149, view ? 22 : 14);
            const auto key = level + "-" + std::to_string(view);
            bool valid = row[4] % 256 + 1 == map.number && row[3] == 60 && row[5] &&
                         (!view || (!row[18] && row[10] == 1100));
            if (!valid && partial) continue;
            require(valid, "Bad reference " + key);
            Game game(maps, map.number);
            auto& p = game.state.player.pose;
            p.angle = (128 - int(row[2])) * vortex::math::pi / 256;
            if (view) {
                p.pos = {row[20] / 128., row[21] / 128.};
                for (auto& actor : game.floor().actors)
                    if (actor.item >= 12 && actor.item <= 18) actor.gone = true;
                game.state.ticks = row[5] * cycleTicks;
                game.rebuild();
            } else {
                p.pos = {map.startX, map.startY};
                const auto before = read(dir, 80, 14), first = read(dir, 86, 14);
                game.lampOrigin = updateLampOrigin({before[0] / 128., before[1] / 128.},
                                                   {first[0] / 128., first[1] / 128.});
                game.tick({});
            }
            const auto eye = dosPivot(p);
            require(eye.x * 128 == row[0] && eye.y * 128 == row[1], "Mismatched eye " + key);
            const auto rgb = render(software, game, cpu, false);
            dump(root / (key + ".cpu"), rgb);
            int errors = 0;
            if (gpu) {
                const auto metalRgb = render(*device, game, metal, true);
                dump(root / (key + ".metal"), metalRgb);
                for (std::size_t i = 0; i < rgb.size(); ++i)
                    errors += rgb[i] != metalRgb[i];
            }
            const auto& under = map.at(int(p.pos.x), int(p.pos.y));
            std::string front = "-";
            int d = 0;
            // Inventory only. The actual texture samples are taken through Scene.
            for (d = 1; d < 8192; d += 8) {
                const int x = int(eye.x + d * std::cos(p.angle) / 128.),
                          y = int(eye.y + d * std::sin(p.angle) / 128.);
                if (x < 0 || y < 0 || x >= map.width || y >= map.height) break;
                const auto& c = map.at(x, y);
                if (c.edge >= 0 || c.wall >= 0 || c.side >= 0 || c.door >= 0) {
                    front = mat(c.edge >= 0 ? c.edge : c.side >= 0 ? c.side : c.wall);
                    break;
                }
            }
            log << key << ',' << p.pos.x * 128 << ',' << p.pos.y * 128 << ',' << row[0] << ',' << row[1]
                << ',' << row[3] << ',' << row[2] << ',' << row[5] << ',' << row[6] << ',' << row[7] << ','
                << row[10] << ',' << map.ceilingZ << ',' << mat(under.floor) << ',' << mat(map.ceiling) << ','
                << front << ',' << d << ',' << game.lampOrigin.x * 128 << ',' << game.lampOrigin.y * 128
                << ',' << errors << std::endl;
            ++count;
        }
    }
    std::cout << "Captured " << count << " views\n";
    require(partial || count == 128, "Incomplete view set");
}
}
int main(int argc, char** argv) {
    if (argc < 2 || !SDL_Init(SDL_INIT_VIDEO)) return 1;
    struct Quit {
        ~Quit() { SDL_Quit(); }
    } quit;
    compare(argv[1], argc > 2 && std::string(argv[2]) == "partial", argc < 4);
}
