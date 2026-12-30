#include "app/options.h"
#include "cinema/branding.h"
#include <fstream>
#include <vortex/platform/sdl_presentation.h>
#include <filesystem>
#include <iostream>
#include <stdexcept>
#include <string>

namespace {
void key(SDL_Scancode code) {
    SDL_Event e{};
    e.key.scancode = code;
    for (auto type : {SDL_EVENT_KEY_DOWN, SDL_EVENT_KEY_UP}) {
        e.type = type;
        e.key.down = type == SDL_EVENT_KEY_DOWN;
        if (!SDL_PushEvent(&e)) throw std::runtime_error(SDL_GetError());
    }
}
}
int main(int argc, char** argv) {
    try {
        if (argc < 3) return 2;
        const auto folder = std::filesystem::u8path(argv[2]);
        if (argc == 5 && std::string(argv[3]) == "--film") {
            const int which = std::stoi(argv[4]);
            if (which != 0 && which != 1) return 2;
            SDL_SetHint(SDL_HINT_VIDEO_DRIVER, "dummy");
            if (!SDL_Init(SDL_INIT_VIDEO)) throw std::runtime_error(SDL_GetError());
            {
                tr::Data data(std::filesystem::u8path(argv[1]));
                tr::Art art(data);
                vortex::presentation::Display cpu;
                if (!cpu.openSurface(320, 200)) throw std::runtime_error(SDL_GetError());
                tr::Branding film(data, art);
                std::ofstream cues(folder / "cues.txt");
                for (int f = 0; f < tr::Branding::frames; ++f) {
                    if (auto* cue = tr::Branding::cue(which, f))
                        cues << f * tr::Branding::periodMs << " " << cue << "\n";
                    film.render(cpu.renderer(), which, f);
                    const auto image = vortex::presentation::readFrame(cpu.renderer(), SDL_PIXELFORMAT_RGB24);
                    if (!image) throw std::runtime_error(SDL_GetError());
                    for (int y = 0; y < 200; ++y)
                        std::cout.write(static_cast<const char*>(image->pixels) + image->pitch * y, 320 * 3);
                    if (!SDL_RenderPresent(cpu.renderer())) throw std::runtime_error(SDL_GetError());
                }
            }
            SDL_Quit();
            return std::cout ? 0 : 1;
        }
        tr::Options options(0, nullptr, folder);
        options.data = std::filesystem::u8path(argv[1]);
        options.settings = tr::Settings{};
        options.headless = argc < 4;
        options.skip = true;
        options.frames = 8;
        options.settings.width = argc >= 5 ? std::stoi(argv[4]) : 960;
        options.settings.height = argc >= 6 ? std::stoi(argv[5]) : 720;
        options.original = argc >= 4 && std::string(argv[3]) == "--original";
        const char* names[] = {"", "graphics", "sound", "controls", "keyboard", "binding", "gameplay", ""};
        tr::play(options, [&](int n, SDL_Renderer* renderer) {
            if (n == 1) std::cerr << SDL_GetRendererName(renderer) << "\n";
            if (n >= 2 && n <= 7) {
                const auto image = vortex::presentation::readFrame(renderer);
                const auto path = folder / (std::string(names[n - 1]) + ".png");
                if (!image || !SDL_SavePNG(image.get(), path.u8string().c_str()))
                    throw std::runtime_error(SDL_GetError());
            }
            switch (n) {
            case 1:
                key(SDL_SCANCODE_O);
                break;
            case 2:
            case 3:
                key(SDL_SCANCODE_TAB);
                break;
            case 4:
                key(SDL_SCANCODE_UP);
                key(SDL_SCANCODE_UP);
                key(SDL_SCANCODE_UP);
                key(SDL_SCANCODE_RETURN);
                break;
            case 5:
                key(SDL_SCANCODE_RETURN);
                break;
            case 6:
                key(SDL_SCANCODE_ESCAPE);
                key(SDL_SCANCODE_P);
                break;
            case 7:
                key(SDL_SCANCODE_ESCAPE);
                break;
            }
        });
        SDL_Quit();
    } catch (const std::exception& e) {
        std::cerr << e.what() << "\n";
        return 1;
    }
}
