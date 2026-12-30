#include "cinema/branding.h"
#include "assets/packed_data.h"
#include "ui/settings_menu.h"
#include <vortex/platform/sdl_presentation.h>
#ifdef TR_GPU
#include <vortex/gpu/presenter.h>
#endif

#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <stdexcept>
#include <vector>

namespace tr {
namespace {
namespace video = vortex::presentation;
void check(bool valid, const char* msg) {
    if (!valid) throw std::runtime_error(msg);
}
Bytes read(video::Display& display) {
    auto* out = display.renderer();
    const auto frame = video::readFrame(out, SDL_PIXELFORMAT_RGB24);
    check(frame && frame->w == 320 && frame->h == 200, "UI readback size");
    Bytes rgb(320 * 200 * 3);
    for (int y = 0; y < 200; ++y)
        std::memcpy(rgb.data() + y * 960, static_cast<Uint8*>(frame->pixels) + y * frame->pitch, 960);
    check(SDL_RenderPresent(out), SDL_GetError());
    return rgb;
}
}
void testBranding(const Data& data) {
    check(SDL_Init(SDL_INIT_VIDEO), SDL_GetError());
    struct Quit {
        ~Quit() { SDL_Quit(); }
    } quit;
    Art art(data);
    video::Display cpu, gpu;
    check(cpu.openSurface(320, 200), SDL_GetError());
    bool compare = false;
#ifdef TR_GPU
    if (std::getenv("TR_INDEXED_METAL")) {
        check(
            gpu.open({"Credits", 320, 200, SDL_WINDOW_HIDDEN},
                     [](SDL_Window* w) { return vortex::gpu::createPresenter(w, SDL_GPU_SHADERFORMAT_MSL); }),
            SDL_GetError());
        compare = true;
    }
#endif
    Branding software(data, art), hardware(data, art);
    for (int part = 0; part < 2; ++part) {
        Bytes previous;
        int changes = 0, sounds = 0;
        for (int i = 0; i < Branding::frames; ++i) {
            software.render(cpu.renderer(), part, i);
            auto shot = read(cpu);
            if (compare) {
                hardware.render(gpu.renderer(), part, i);
                check(shot == read(gpu), "CPU/Metal credit mismatch");
            }
            if (i && previous != shot) ++changes;
            if (auto* cue = Branding::cue(part, i)) {
                check(data.has(std::string(cue) + ".VOC"), "Missing branding cue");
                ++sounds;
            }
            previous.swap(shot);
        }
        check(changes > 50 && sounds == 7, "Incomplete credit animation");
        check(std::all_of(previous.begin(), previous.end(), [](auto p) { return !p; }), "Missing fade out");
    }
    const auto cursor = menuPointer(data);
    if (data.has("RAMPAGE.EXE")) {
        check(cursor.size() == 176 &&
                  std::count_if(cursor.begin(), cursor.end(), [](auto c) { return c == 15 || c == 8; }) == 65,
              "DOS pointer coverage");
    }
    ui::SettingsMenu a(art, data), b(art, data);
    Settings settings;
    std::string warning;
    for (auto key :
         {SDL_SCANCODE_G, SDL_SCANCODE_S, SDL_SCANCODE_C, SDL_SCANCODE_UP, SDL_SCANCODE_UP, SDL_SCANCODE_UP,
          SDL_SCANCODE_RETURN, SDL_SCANCODE_RETURN, SDL_SCANCODE_ESCAPE, SDL_SCANCODE_P}) {
        a.key(key, SDL_KMOD_NONE, settings, warning);
        a.draw(cpu.renderer(), settings, warning);
        const auto frame = read(cpu);
        if (compare) {
            b.key(key, SDL_KMOD_NONE, settings, warning);
            b.draw(gpu.renderer(), settings, warning);
            check(frame == read(gpu), "CPU/Metal settings mismatch");
        }
    }
    a.key(SDL_SCANCODE_G, SDL_KMOD_NONE, settings, warning);
    for (int i = 0; i < 6; ++i) a.key(SDL_SCANCODE_DOWN, SDL_KMOD_NONE, settings, warning);
    const auto command = a.key(SDL_SCANCODE_RIGHT, SDL_KMOD_NONE, settings, warning);
    check(command.field == ui::SettingsMenu::fov, "Graphics FOV row");
    for (int fov : {90, 120}) {
        settings.fov = fov;
        a.draw(cpu.renderer(), settings, warning);
        if (const auto* folder = SDL_getenv("TR_MENU_PREVIEW")) {
            const auto path = std::filesystem::u8path(folder) / ("fov-" + std::to_string(fov) + ".png");
            const auto frame = video::readFrame(cpu.renderer());
            check(frame && !std::filesystem::exists(path) && SDL_SavePNG(frame.get(), path.u8string().c_str()),
                  "Cannot save menu preview");
        }
        read(cpu);
    }
    std::cout << "120 credit frames, 14 cues and 10 menu states. Metal comparison " << compare << "\n";
}
}
