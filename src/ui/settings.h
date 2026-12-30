#pragma once
#include <SDL3/SDL_scancode.h>
#include <array>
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
}
