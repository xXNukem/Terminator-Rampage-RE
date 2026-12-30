#pragma once
#include <SDL3/SDL.h>
#include <array>
#include <functional>
#include <filesystem>
#include <string>

namespace tr {
bool bindable(SDL_Scancode);
enum class Movement { automatic, dos, uniform };
struct Settings {
    int width = 1280, height = 720, aspect = 1, fov = 90, renderer = 0, limit = 120, sensitivity = 5,
        music = 7, sfx = 9, scale = 100;
    bool fullscreen = false, sync = true, smooth = true, invert = false;
    Movement movement = Movement::automatic;
    bool uniformMovement(bool original) const {
        return movement == Movement::uniform || (movement == Movement::automatic && !original);
    }
    std::array<SDL_Scancode, 7> keys{SDL_SCANCODE_W, SDL_SCANCODE_S,      SDL_SCANCODE_A,  SDL_SCANCODE_D,
                                     SDL_SCANCODE_E, SDL_SCANCODE_LSHIFT, SDL_SCANCODE_TAB};
};
struct Options {
    Settings settings;
    std::filesystem::path home, data, capture;
    std::string film, music, voice;
    int level = 0, frames = 0;
    bool headless = false, inspect = false, assets = false, levels = false, scenes = false, skip = false,
         benchmark = false, limited = false, offscreen = false;
    bool highDpi = false, help = false, original = false, browse = false;
    Options(int argc, char** argv, std::filesystem::path profile = {});
    void persist() const;
    void locate();
};
// Observe a completed frame before presentation. The renderer is borrowed.
using FrameObserver = std::function<void(int, SDL_Renderer*)>;
int play(const Options&, const FrameObserver& observer = {});
}
