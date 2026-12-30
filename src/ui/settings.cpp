#include "ui/settings.h"
namespace tr {
bool bindable(SDL_Scancode key) {
    if (key <= SDL_SCANCODE_UNKNOWN || key >= SDL_SCANCODE_COUNT ||
        (key >= SDL_SCANCODE_1 && key <= SDL_SCANCODE_8) ||
        (key >= SDL_SCANCODE_F1 && key <= SDL_SCANCODE_F11))
        return false;
    switch (key) {
    case SDL_SCANCODE_RETURN:
    case SDL_SCANCODE_ESCAPE:
    case SDL_SCANCODE_MINUS:
    case SDL_SCANCODE_EQUALS:
    case SDL_SCANCODE_M:
    case SDL_SCANCODE_T:
    case SDL_SCANCODE_V:
    case SDL_SCANCODE_I:
    case SDL_SCANCODE_B:
    case SDL_SCANCODE_P:
    case SDL_SCANCODE_SPACE:
    case SDL_SCANCODE_LALT:
    case SDL_SCANCODE_RALT:
    case SDL_SCANCODE_LCTRL:
    case SDL_SCANCODE_LEFT:
    case SDL_SCANCODE_RIGHT:
    case SDL_SCANCODE_UP:
    case SDL_SCANCODE_DOWN:
        return false;
    default:
        return true;
    }
}
}
