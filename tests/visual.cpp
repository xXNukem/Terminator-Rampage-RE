#include "visual.h"
#include "audio/audio.h"
#include "ui/hud.h"
#include "cinema/movie.h"
#include "render/scene.h"
#include <SDL3/SDL.h>
#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <set>
#include <stdexcept>
#include <string>

namespace tr {
void testVisual(const Data& data) {
    namespace v = vortex::presentation;
    const auto check = [](bool pass) {
        if (!pass) throw std::runtime_error(std::string("Visual test ") + SDL_GetError());
    };
    check(SDL_Init(SDL_INIT_VIDEO));
    struct Quit {
        ~Quit() { SDL_Quit(); }
    } quit;
    v::Display display;
    check(display.openSurface(640, 480));
    auto* r = display.renderer();
    Art art(data);
    Audio audio(data);
    Hud hud(art, r);
    Scene scene(data, art, r);
    const auto* destination = std::getenv("TR_CAPTURE_DIR");
    std::set<std::string> frames, effects;
    auto clear = [&] {
        check(SDL_SetRenderScale(r, 1, 1));
        check(SDL_SetRenderDrawColor(r, 0, 0, 0, 255));
        check(SDL_RenderClear(r));
    };
    auto record = [&](const std::string& name) {
        check(SDL_SetRenderScale(r, 1, 1));
        const auto surface = v::readFrame(r);
        check(surface && surface->w == 640 && surface->h == 480);
        check(frames.insert(name).second);
        if (destination) {
            const auto path = std::filesystem::u8path(destination) / (name + ".png");
            check(!std::filesystem::exists(path) && SDL_SavePNG(surface.get(), path.u8string().c_str()));
        }
        check(SDL_RenderPresent(r));
    };
    const auto sequence = [&](Sequence type, const std::string& name) {
        Movie movie(data, audio, r, type);
        int n = 0;
        do {
            if (n == 3 || (type == Sequence::intro && (n == 195 || n == 400)) ||
                (type == Sequence::win && n % 100 == 0)) {
                clear();
                check(SDL_SetRenderScale(r, 2, 2.4f));
                movie.draw();
                record(name + std::to_string(n));
            }
            ++n;
            check(n < 2400);
        } while (movie.advance(.05));
        check(n >= 30);
        std::cout << name << " duration " << n * .05 << " s\n";
    };
    sequence(Sequence::intro, "intro");
    sequence(Sequence::mission, "mission");
    int last = 0;
    bool won = false;
    auto capture = [&](const Game& g, const std::string& name, int page = 0) {
        if (frames.count(name)) return;
        clear();
        if (!page) {
            auto* world = scene.draw(g, g.state.player.pose, 640, 480, 90, v::Backend::CPU);
            check(world && SDL_RenderTexture(r, world, nullptr, nullptr));
        }
        check(SDL_SetRenderScale(r, 2, 2.4f));
        hud.draw(g, page);
        record(name);
    };
    observeCampaign(data, [&](const Game& g) {
        const auto& p = g.state.player;
        if (last != g.state.number) {
            last = g.state.number;
            capture(g, "floor" + std::to_string(last));
            if (last == 2) capture(g, "arrival-map", 1);
        }
        if (last == 4 && g.floor().card) capture(g, "automap", 1);
        for (auto name : g.sounds) {
            name = upper(name);
            if (name.find('.') == std::string::npos) name += ".VOC";
            if (!data.has(name)) throw std::runtime_error("Missing campaign sound " + name);
            effects.insert(name);
            if (name == "VIDEOX.VOC") capture(g, "camera-hit");
        }
        if (p.flash == weapons[p.weapon].muzzle) capture(g, "weapon" + std::to_string(p.weapon));
        if (g.state.combat && p.hits > 0 && p.flash == weapons[p.weapon].muzzle - 1) capture(g, "combat");
        if (p.parts == allParts && !frames.count("inventory")) {
            capture(g, "inventory", 2);
            sequence(Sequence::assembly, "assembly");
        }
        if (last == 32 && p.flash > 0 &&
            std::any_of(g.floor().actors.begin(), g.floor().actors.end(),
                        [](const auto& a) { return a.item == 18 && a.hp < 2000; }))
            capture(g, "boss");
        if (g.state.won) {
            won = true;
            capture(g, "score", 3);
            sequence(Sequence::win, "win");
        }
    });
    check(won && last == 32 && frames.count("combat") && frames.count("inventory") &&
          frames.count("automap"));
    check(effects.size() >= 12);
    std::cout << "Campaign effect events " << effects.size() << " unique VOC:";
    for (const auto& name : effects)
        std::cout << " " << name;
    std::cout << "\n";
    sequence(Sequence::death, "death");
    sequence(Sequence::credits, "credits");
    std::cout << frames.size() << " captured views, " << art.loaded() << " graphical resources in cache\n";
}
}
