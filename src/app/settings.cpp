#include "app/session.h"
#include <algorithm>
#include <iterator>

namespace tr {
namespace {
constexpr int resolutions[][2] = {{640, 480},   {960, 720},   {1280, 720}, {1440, 900},
                                  {1920, 1080}, {2560, 1440}, {3440, 1440}};
}
void Session::toggleVolume(bool musicRow) {
    auto& volume = musicRow ? cfg.music : cfg.sfx;
    auto& muted = musicRow ? mutedMusic : mutedSound;
    muted = volume ? volume : (muted ? muted : 8);
    volume = volume ? 0 : muted;
}

void Session::settings(ui::SettingsMenu::Command command) {
    using Menu = ui::SettingsMenu;
    const auto field = command.field;
    if (field == Menu::none) {
        if (command.cue) audio.navigation(command.cue);
        return;
    }
    const int direction = command.direction;
    auto cycle = [direction](int n, int size) {
        return (n + direction + size) % size;
    };
    switch (field) {
    case Menu::resolution: {
        int i = 0;
        constexpr int count = int(std::size(resolutions));
        while (i < count - 1 && resolutions[i][0] != cfg.width)
            ++i;
        i = cycle(i, count);
        cfg.width = resolutions[i][0];
        cfg.height = resolutions[i][1];
        break;
    }
    case Menu::fullscreen:
        cfg.fullscreen = !cfg.fullscreen;
        break;
    case Menu::sync:
        cfg.sync = !cfg.sync;
        break;
    case Menu::renderer:
        cfg.renderer = cycle(cfg.renderer, 3);
        break;
    case Menu::aspect:
        cfg.aspect = cycle(cfg.aspect, 5);
        break;
    case Menu::fov:
        // Snap legacy two-degree profiles in the requested direction.
        cfg.fov = std::clamp((cfg.fov + (direction > 0 ? 5 : -1)) / 5 * 5, 60, 120);
        break;
    case Menu::limit:
        cfg.limit = cycle(cfg.limit / 30, 9) * 30;
        break;
    case Menu::sensitivity:
        cfg.sensitivity = std::clamp(cfg.sensitivity + direction, 1, 20);
        break;
    case Menu::invert:
        cfg.invert = !cfg.invert;
        break;
    case Menu::smooth:
        cfg.smooth = !cfg.smooth;
        break;
    case Menu::movement:
        cfg.movement = Movement(cycle(int(cfg.movement), 3));
        break;
    case Menu::scale:
        cfg.scale = 75 + 25 * cycle(cfg.scale / 25 - 3, 4);
        break;
    case Menu::music:
        cfg.music = command.value >= 0 ? command.value : std::clamp(cfg.music + direction, 0, 10);
        break;
    case Menu::sound:
        cfg.sfx = command.value >= 0 ? command.value : std::clamp(cfg.sfx + direction, 0, 10);
        break;
    case Menu::musicSwitch:
    case Menu::soundSwitch:
        toggleVolume(field == Menu::musicSwitch);
        break;
    case Menu::defaults:
        cfg = Settings{};
        mutedMusic = mutedSound = 0;
        break;
    case Menu::leave:
        back();
        audio.navigation("BEEP2");
        return;
    default:
        return;
    }
    audio.volume(cfg.music * .1f, cfg.sfx * .1f);
    if (command.cue) audio.navigation(command.cue);
    if (display.window()) {
        if ((field == Menu::fullscreen || field == Menu::defaults) &&
            !SDL_SetWindowFullscreen(display.window(), cfg.fullscreen)) {
            cfg.fullscreen = bool(SDL_GetWindowFlags(display.window()) & SDL_WINDOW_FULLSCREEN);
            warning = "FULLSCREEN UNAVAILABLE";
        }
        if ((field == Menu::resolution || field == Menu::fullscreen || field == Menu::defaults) &&
            !cfg.fullscreen && !SDL_SetWindowSize(display.window(), cfg.width, cfg.height)) {
            SDL_GetWindowSize(display.window(), &cfg.width, &cfg.height);
            warning = "RESOLUTION UNAVAILABLE";
        }
        if ((field == Menu::sync || field == Menu::defaults) &&
            !SDL_SetRenderVSync(renderer(), int(cfg.sync))) {
            int actual = 0;
            SDL_GetRenderVSync(renderer(), &actual);
            cfg.sync = actual != 0;
            warning = "VSYNC UNAVAILABLE";
        }
    }
}

} // namespace tr
