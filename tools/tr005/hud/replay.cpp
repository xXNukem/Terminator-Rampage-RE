// Off-line checker. Replays matched samples using Hud::draw on a logical SDL surface.
#include <SDL3/SDL.h>
#include "assets/art.h"
#include "simulation/game.h"
#include "simulation/sight.h"
#include "ui/hud.h"
#include "simulation/target.h"
#include "simulation/dos_angles.h"
#include "simulation/notices.h"
#include <vortex/platform/sdl_presentation.h>
#include <algorithm>
#include <array>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>

namespace {
using namespace tr;
namespace fs = std::filesystem;
namespace v = vortex::presentation;

void dump(const fs::path& path, const void* p, std::size_t n) {
    if (!std::ofstream(path, std::ios::binary).write(static_cast<const char*>(p), n))
        throw std::runtime_error(path.string());
}

void replay(const fs::path& root, const fs::path& output, const std::string& tag) {
    Data data(root / "original");
    Art art(data);
    auto maps = loadLevels(data);
    v::Display cpu;
    if (!cpu.openSurface(320, 200)) throw std::runtime_error(SDL_GetError());
    auto* renderer = cpu.renderer();
    fs::create_directories(output / tag);
    auto shot = [&](const std::string& name) {
        auto frame = v::readFrame(renderer);
        std::array<Uint8, 320 * 200 * 3> bytes{};
        if (!frame || !SDL_ConvertPixels(320, 200, frame->format, frame->pixels, frame->pitch,
                                         SDL_PIXELFORMAT_RGB24, bytes.data(), 960))
            throw std::runtime_error(SDL_GetError());
        dump(output / tag / (name + ".rgb"), bytes.data(), bytes.size());
    };
    if (tag == "cycle") {
        // Stateless samples of each legal phase, aligned in compare.py
        // using the observed VGA publication intervals.
        Game cycle(maps);
        auto& p = cycle.state.player;
        p.pose = {{2097. / 128., 3648. / 128.}, 0};
        cycle.previous = p.pose;
        Hud hud(art, renderer);
        auto publish = [&](const std::string& stage, int index) {
            SDL_SetRenderDrawColor(renderer, 1, 2, 3, 255);
            SDL_RenderClear(renderer);
            hud.draw(cycle, 0);
            shot(stage + std::to_string(index));
        };
        cycle.say(notices::scans[0].text);
        for (int w : {0, 4}) {
            if (w == 4) {
                p.pendingGun = 4;
                for (int i = 0; i < 5; ++i) {
                    p.raise = (5 - i) * cycleTicks;
                    publish("lower", i);
                }
                p.pendingGun = -1;
                cycle.noticeTicks = 0;
            }
            p.weapon = w;
            for (int i = 0; i < weapons[w].lift; ++i) {
                p.raise = (weapons[w].lift - i) * cycleTicks;
                publish("up" + std::to_string(w) + "-", i);
            }
            p.raise = 0;
            publish("idle", w);
        }
        --p.ammo[1];
        for (int i = 0; i < 5; ++i) {
            p.flash = weapons[4].muzzle - i * cycleTicks;
            publish("shot", i);
        }
        p.flash = 0;
        for (int i = 0; i < 5; ++i) {
            p.cooldown = weapons[4].period - weapons[4].muzzle - i * cycleTicks;
            publish("reload", i);
        }
        p.cooldown = 0;
        publish("rest", 4);
        return;
    }
    if (tag == "points") {
        for (const auto& m : maps) {
            std::array<bool, 40> first{};
            for (const auto& a : m.entities) {
                if (a.item > 0 && a.item < 40 && !first[a.item] && (a.item < 12 || a.item > 18)) {
                    first[a.item] = true;
                    std::cout << m.number << " " << a.item << " " << a.x * 128 << " " << a.y * 128 << " "
                              << a.file << "\n";
                }
            }
        }
        return;
    }
    if (tag == "art") {
        for (auto file :
             {"MAINMENU.MNU", "SETUP.MNU", "VTEC.MNU", "LOADSAVE.MNU", "SCORE.MNU", "DEATHTX2.IMG"}) {
            const auto& base = art.get(file);
            const auto& palette = art.palette(file);
            std::cout << file << ' ' << base.width << 'x' << base.height << " at " << base.x << ' ' << base.y
                      << '\n';
            dump(output / tag / (std::string(file) + ".idx"), base.pixels.data(), base.pixels.size());
            dump(output / tag / (std::string(file) + ".pal"), palette.data(), sizeof palette);
        }
        dump(output / tag / "BITENG.pal", art.palette().data(), sizeof(Palette));
        return;
    }
    const auto folder = root / "hud" / tag;
    std::ifstream input(folder / "state.csv");
    std::string line;
    if (!std::getline(input, line)) throw std::runtime_error(folder.string());
    while (std::getline(input, line)) {
        std::istringstream row(line);
        std::array<int, 33> state{};
        for (int& v : state) {
            std::string text;
            if (!std::getline(row, text, ',')) break;
            v = text.empty() ? -1 : std::stoi(text);
        }
        if (state[1] < 0) continue;
        const auto id = std::to_string(state[1] + 100).substr(1);
        std::array<Uint8, 512> ds{};
        auto src = folder / "dos" / ("SHOT" + id + ".RAW");
        if (!std::ifstream(src, std::ios::binary)
                 .seekg(64768)
                 .read(reinterpret_cast<char*>(ds.data()), ds.size()))
            throw std::runtime_error(src.string());
        auto val = [&](int addr) {
            return int(ds.at(addr - 0xe40)) + 256 * ds.at(addr - 0xe3f);
        };
        Game game(maps, tag == "target" ? 4 : tag == "pickups" ? 25 : 1);
        if (tag == "score") game.state.number = 2;
        if (val(0xe8e)) {
            constexpr int messages[]{0x2fed, 0x2fd1, 0x300d, 0x302f, 0x3053, 0x3079,
                                     0x30d4, 0x3097, 0x30f4, 0x30b5, 0x3113};
            for (int i = 0; i < 11; ++i)
                if (val(0xe8c) == messages[i]) game.say(notices::pickups[i].text);
            if (val(0xe8c) == 0x3131 || val(0xe8c) == 0x315d)
                game.say(notices::scans[val(0xe8c) == 0x3131].text);
        }
        auto field = [&](int addr, int length) {
            const auto* text = reinterpret_cast<const char*>(ds.data() + addr - 0xe40);
            return std::string(text, std::find(text, text + length, '\0'));
        };
        game.state.callsign = field(0xf52, 9);
        game.state.ticks = state[2] * cycleTicks;
        auto& p = game.state.player;
        p.pose = {{state[17] / 128., state[18] / 128.}, (128 - state[19]) * 3.14159265359 / 256};
        game.previous = p.pose;
        p.health = val(0xf7a);
        for (int i = 0; i < 10; ++i)
            p.zones[i] = val(0xf7c + i * 2);
        p.readArmor();
        p.ammo = {val(0xf9c), val(0xf9a), val(0xf9e), val(0xfa0), val(0xfa2)};
        p.score = int(val(0xf75) + 65536u * unsigned(val(0xf77)));
        for (int i = 0; i < 8; ++i) {
            p.fired[i] = val(0xfa6 + 4 * i);
            p.landed[i] = val(0xfa8 + 4 * i);
            if (i < 6) p.destroyed[i] = val(0xfc6 + 2 * i);
            if (val(0xf90) == (1 << i)) p.weapon = i;
        }
        p.parts = val(0xf98);
        p.energy = val(0xfa4);
        p.power = val(0xf96) / 50;
        p.owned = val(0xf92);
        p.grenade = val(0xf94) + 2;
        // Stimuli from capture.py and the logged single-cycle hit.
        // These are comparison inputs only, never consulted by the port.
        if (tag == "modes" && p.weapon == 2 && state[0] > 837) p.autofire = false;
        if (tag == "target" && state[2] == 32) p.hurt = cycleTicks;
        if (tag == "target") game.floor().card = true;
        for (auto& actor : game.floor().actors)
            if (actor.targetable()) actor.sighted = actorSight(game, dosPivot(p.pose), actor.pos);
        const auto& spec = weapons[p.weapon];
        int frame = state[6];
        switch (state[5] & 15) {
        case 4:
            for (int i = 0; i < 8; ++i)
                if (state[7] == (1 << i)) p.pendingGun = i;
            p.raise = (frame + 2) * cycleTicks;
            break;
        case 2:
            p.raise = (spec.lift - frame + 1) * cycleTicks;
            break;
        case 1:
            p.flash = spec.muzzle - (frame - 1) * cycleTicks;
            break;
        case 8:
            p.cooldown = spec.period - spec.muzzle - (frame - 1) * cycleTicks;
            break;
        }
        Hud hud(art, renderer);
        if (state[5] & 256) hud.toggleTarget();
        if (state[5] & 512) hud.toggleMap();
        int page = 0;
        if (tag.find("vtec") == 0) page = state[0] >= 857 && state[0] < 910 ? 4 : 2;
        if (tag == "score") page = 3;
        SDL_SetRenderDrawColor(renderer, 1, 2, 3, 255);
        SDL_RenderClear(renderer);
        if (tag == "options") {
            std::array<Uint8, 256> settings{};
            if (!std::ifstream(src, std::ios::binary)
                     .seekg(65280)
                     .read(reinterpret_cast<char*>(settings.data()), settings.size()))
                throw std::runtime_error(src.string());
            constexpr int values[]{13, 25, 38, 51, 64, 76, 89, 102, 114, 120};
            auto volume = [&](int addr) {
                for (int i = 0; i < 10; ++i)
                    if (settings[addr - 0x2690] == values[i]) return i + 1;
                return 0;
            };
            hud.setup(volume(0x2701), volume(0x2703), state[0] < 889 || state[0] >= 912,
                      state[0] < 981 || state[0] >= 1004);
        } else if (tag == "death" || tag == "win") {
            hud.image("MAINMENU.MNU");
            hud.highlight("MAINMENU.MNU", 257, 119, 57, 16);
        } else if (tag == "tab" || tag == "esc") {
            if (state[0] > 890)
                hud.setup(7, 10);
            else
                hud.draw(game, page);
        } else if (tag == "menu" || tag == "load" || tag == "delete") {
            hud.setup(7, 10);
            const bool save = tag == "menu" && state[0] < 955;
            if (save)
                hud.highlight("SETUP.MNU", 78, 3, 73, 20);
            else if (tag == "delete")
                hud.highlight("SETUP.MNU", 155, 3, 73, 20);
            else
                hud.highlight("SETUP.MNU", 2, 3, 72, 20);
            hud.files(true);
            if (save) {
                hud.fileRow(0, "", "", "", true);
                if (state[0] >= 868) {
                    hud.prompt(false, field(0xf5c, 24), !(state[1] & 1));
                }
            } else
                hud.fileRow(0, "TEST 42", "1", "0", true);
        } else if (tag == "entry") {
            hud.image("MAINMENU.MNU");
            hud.highlight("MAINMENU.MNU", 257, 119, 57, 16);
            if (state[1] < 38) hud.prompt(true, game.state.callsign, !(state[1] & 1));
        } else
            hud.draw(game, page);
        shot(id);
    }
}
}
int main(int argc, char** argv) {
    if (argc < 3 || !SDL_Init(SDL_INIT_VIDEO)) return 1;
    const auto root = std::filesystem::path("research/tr005");
    for (int i = 2; i < argc; ++i)
        replay(root, root / "hud" / argv[1], argv[i]);
    SDL_Quit();
}
