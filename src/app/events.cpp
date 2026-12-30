#include "app/session.h"
#include <algorithm>
#include <iostream>

namespace tr {
void Session::key(SDL_Scancode k, SDL_Keymod mod) {
    if (branding) return interruptBranding();
    if (entry.active()) {
        entry.key(k, display.window(), callsign);
        return;
    }
    if (mode == Mode::gallery && movie) {
        if (k == SDL_SCANCODE_ESCAPE)
            galleryAction(Gallery::Action::back);
        else if (k == SDL_SCANCODE_LEFT)
            galleryAction(Gallery::Action::previous);
        else if (k == SDL_SCANCODE_RIGHT)
            galleryAction(Gallery::Action::next);
        else if (k == SDL_SCANCODE_SPACE || k == SDL_SCANCODE_P || k == SDL_SCANCODE_RETURN)
            movie->pause(!movie->paused());
        return;
    }
    if (movie) {
        if (!movie->interrupt()) finishMovie();
        return;
    }
    if (mode == Mode::settings && (k != SDL_SCANCODE_F11 || optionsPage->listening())) {
        settings(optionsPage->key(k, mod, cfg, warning));
        return;
    }
    if ((mode == Mode::main || mode == Mode::setup) && k == SDL_SCANCODE_O) {
        change(Mode::settings);
        audio.navigation("BEEP2");
        return;
    }
    if (k == SDL_SCANCODE_F11) {
        settings({ui::SettingsMenu::fullscreen});
        return;
    }
    if (mode == Mode::gallery) {
        galleryAction(gallery.key(k));
        return;
    }
    if (mode == Mode::extras && k == SDL_SCANCODE_ESCAPE) {
        change(Mode::main);
        selected = 3;
        return;
    }
    if (k == SDL_SCANCODE_F2) {
        if (mode == Mode::main) {
            entry.begin(display.window(), -1, callsign);
            return;
        }
        if (mode == Mode::slots && action == Action::save) {
            entry.begin(display.window(), slot, catalogue[slot].title);
            return;
        }
    }
    if (page) return pageKey(k);
    if (k == SDL_SCANCODE_ESCAPE) return back();
    if (mode == Mode::game) return gameKey(k, mod);
    menuKey(k);
}

void Session::pageKey(SDL_Scancode k) {
    if (page == 1) {
        const int dx = (k == SDL_SCANCODE_RIGHT) - (k == SDL_SCANCODE_LEFT);
        const int dy = (k == SDL_SCANCODE_DOWN) - (k == SDL_SCANCODE_UP);
        const int zoom = (k == SDL_SCANCODE_EQUALS || k == SDL_SCANCODE_KP_PLUS) -
                         (k == SDL_SCANCODE_MINUS || k == SDL_SCANCODE_KP_MINUS);
        if (dx || dy || zoom || k == SDL_SCANCODE_HOME) {
            hud.navigateMap(*game, dx, dy, zoom);
            return;
        }
    }
    if (k == SDL_SCANCODE_F1 && (page == 2 || page == 4 || page == 5))
        page = page == 2 ? (expandedInventory ? 5 : 4) : 2;
    else {
        page = 0;
        audio.pause(false);
    }
}
void Session::gameKey(SDL_Scancode k, SDL_Keymod mod) {
    auto& p = game->state.player;
    if (k == cfg.keys[6] || k == SDL_SCANCODE_V || k == SDL_SCANCODE_I || k == SDL_SCANCODE_F9) {
        page = k == cfg.keys[6] ? 1 : k == SDL_SCANCODE_F9 ? 3 : 2;
        if (page == 1) hud.navigateMap(*game);
        expandedInventory = k == SDL_SCANCODE_I;
        controls.discard();
        audio.pause(true);
        return;
    }
    if (k == SDL_SCANCODE_M) hud.toggleMap();
    if (k == SDL_SCANCODE_T) hud.toggleTarget();
    if (k == SDL_SCANCODE_B && (p.weapon == 2 || p.weapon == 3 || p.weapon == 7)) {
        p.toggleMode();
    }
    if (k == SDL_SCANCODE_MINUS || k == SDL_SCANCODE_EQUALS) {
        const int dir = k == SDL_SCANCODE_MINUS ? -1 : 1;
        if (p.weapon == 6) p.grenade = std::clamp(p.grenade + dir, 2, 4);
        if (p.weapon == 7) p.power = std::clamp(p.power + dir, 1, 4);
    }
    if (k == SDL_SCANCODE_F10 || k == SDL_SCANCODE_P) {
        change(Mode::setup);
        return;
    }

    controls.key(*game, k, mod, cfg);
}
void Session::menuKey(SDL_Scancode k) {
    if (mode == Mode::main) {
        if (k == SDL_SCANCODE_X) {
            change(Mode::extras);
            return;
        }
        if (k == SDL_SCANCODE_N) {
            start(1);
            return;
        }
        if (k == SDL_SCANCODE_LEFT || k == SDL_SCANCODE_RIGHT)
            difficulty = (difficulty + (k == SDL_SCANCODE_LEFT ? 2 : 1)) % 3;
    }
    if (k == SDL_SCANCODE_L && (mode == Mode::main || mode == Mode::setup || mode == Mode::dead)) {
        slots(Action::load);
        return;
    }
    if (mode == Mode::setup && (k == SDL_SCANCODE_S || k == SDL_SCANCODE_D)) {
        slots(k == SDL_SCANCODE_S ? Action::save : Action::erase);
        return;
    }
    if (mode == Mode::confirm && k == SDL_SCANCODE_N) {
        back();
        return;
    }
    if (k == SDL_SCANCODE_RETURN || k == SDL_SCANCODE_SPACE ||
        (k == SDL_SCANCODE_Y && mode == Mode::confirm)) {
        enter();
        return;
    }
    if (k != SDL_SCANCODE_UP && k != SDL_SCANCODE_DOWN) return;
    int& row = mode == Mode::slots ? slot : selected;
    const int rows = mode == Mode::main ? 5 : mode == Mode::extras ? 2 : mode == Mode::slots ? 8 : 7;
    row = (row + (k == SDL_SCANCODE_UP ? -1 : 1) + rows) % rows;
}

void Session::poll() {
    SDL_Event e;
    while (SDL_PollEvent(&e)) {
        controls.event(e, active());
        if (e.type == SDL_EVENT_QUIT || e.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED) quit = true;
        if (e.type == SDL_EVENT_TEXT_INPUT && entry.active()) entry.text(e.text.text);
        if (e.type == SDL_EVENT_KEY_DOWN && !e.key.repeat) key(e.key.scancode, e.key.mod);
        if (mode == Mode::settings && e.type == SDL_EVENT_MOUSE_MOTION &&
            SDL_ConvertEventToRenderCoordinates(renderer(), &e)) {
            const auto [x, y] = screen.point(e.motion.x, e.motion.y);
            optionsPage->pointer(x, y, false);
        }
        if (e.type == SDL_EVENT_MOUSE_BUTTON_DOWN && (e.button.button == SDL_BUTTON_LEFT || branding) &&
            !active()) {
            if (SDL_ConvertEventToRenderCoordinates(renderer(), &e)) click(e.button.x, e.button.y);
        }
        if (e.type == SDL_EVENT_MOUSE_WHEEL && page == 1 && e.wheel.y)
            hud.navigateMap(*game, 0, 0, e.wheel.y > 0 ? 1 : -1);

        if (e.type == SDL_EVENT_MOUSE_WHEEL && active() && e.wheel.y)
            controls.wheel(game->state.player, e.wheel.y > 0 ? 1 : -1);
    }
    if (!controls.sample(active() ? game.get() : nullptr, options)) {
        std::cerr << "Mouse capture: " << SDL_GetError() << '\n';
        change(Mode::setup);
        warning = "MOUSE CAPTURE FAILED";
    }
}

} // namespace tr
