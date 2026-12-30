#include "app/session.h"
#include <algorithm>
#include <iterator>

namespace tr {
namespace {
// SETUP.MNU contains five original buttons and two additions. One
// rectangle per row for hit testing, selection and slot highlights.
struct Button {
    int x, y, w, h;
    const char* text = nullptr;
};
constexpr Button setup[] = {{246, 3, 73, 20},  {78, 3, 73, 20},
                            {2, 3, 72, 20},    {54, 128, 100, 20, "OPTIONS"},
                            {155, 3, 73, 20},  {166, 128, 100, 20, "MAIN MENU"},
                            {236, 180, 78, 16}};
int setupRow(int x, int y) {
    if (y >= 38 && y < 114) return 3;
    for (int i = 0; i < int(std::size(setup)); ++i) {
        const auto& b = setup[i];
        if (x >= b.x && x < b.x + b.w && y >= b.y && y < b.y + b.h) return i;
    }
    return -1;
}
void highlight(Hud& hud, int row) {
    const auto& b = setup[row];
    hud.highlight("SETUP.MNU", b.x, b.y, b.w, b.h);
}
} // namespace
void Session::click(float px, float py) {
    if (branding) return interruptBranding();
    if (entry.active()) return;
    if (movie && mode == Mode::gallery) {
        movie->pause(!movie->paused());
        return;
    }
    if (movie) {
        if (!movie->interrupt()) finishMovie();
        return;
    }
    if (page) {
        page = 0;
        audio.pause(false);
        return;
    }
    if (mode == Mode::game || !screen.panel.w || !screen.panel.h) return;
    const auto [x, y] = screen.point(px, py);
    if (x < 0 || y < 0 || x >= 320 || y >= 200) return;
    if (mode == Mode::gallery) {
        galleryAction(gallery.click(x, y));
        return;
    }
    if (mode == Mode::extras) {
        if (x < 89 || x >= 231) return;
        if (y >= 80 && y < 100)
            selected = 0;
        else if (y >= 108 && y < 128)
            selected = 1;
        else
            return;
    } else if (mode == Mode::main) {
        if (x < 104 && y >= 160 && y < 178) {
            key(SDL_SCANCODE_F2, SDL_KMOD_NONE);
            return;
        }
        if (x > 253 && y >= 97 && y < 157) {
            difficulty = (y - 97) / 20;
            return;
        }
        if (x < 102 && y >= 38 && y < 109)
            selected = (y - 38) / 25;
        else if (x < 104 && y >= 178)
            selected = 3;
        else if (x > 218 && y > 175)
            selected = 4;
        else
            return;
    } else if (mode == Mode::slots) {
        if (x < 276 && y >= 166 && y < 178 && action == Action::save) {
            key(SDL_SCANCODE_F2, SDL_KMOD_NONE);
            return;
        }
        if (y >= 178) {
            back();
            return;
        }
        if (x >= 280 && x < 291 && ((y >= 36 && y < 50) || (y >= 160 && y < 174))) {
            slot = std::clamp(slot + (y < 50 ? -1 : 1), 0, 7);
            return;
        }
        if (x < 25 || x >= 276 || y < 39 || y >= 95) return;
        slot = (y - 39) / 7;
    } else if (mode == Mode::setup) {
        if (y >= 155 && y < 200 && x < 203) {
            const bool musicRow = y < 166 || (y >= 177 && y < 188);
            using Menu = ui::SettingsMenu;
            if (y < 177) {
                if (x < 82) settings({musicRow ? Menu::musicSwitch : Menu::soundSwitch});
            } else if (x >= 86 && x <= 199 && (x - 86) % 12 < 6) {
                settings({musicRow ? Menu::music : Menu::sound, 1, 1 + (x - 86) / 12});
            }
            return;
        }
        const int row = setupRow(x, y);
        if (row < 0) return;
        selected = row;
    } else if (mode == Mode::settings) {
        warning.clear();
        settings(optionsPage->pointer(x, y, true));
        return;
    } else if (mode == Mode::confirm) {
        if (x > 160)
            back();
        else
            execute(true);
        return;
    }
    enter();
}

void Session::panel(float x, float y, float width, float height) {
    SDL_FRect r{x, y, width, height};
    SDL_SetRenderDrawColor(renderer(), 10, 12, 24, 255);
    SDL_RenderFillRect(renderer(), &r);
    SDL_SetRenderDrawColor(renderer(), 83, 91, 121, 255);
    SDL_RenderRect(renderer(), &r);
}

void Session::setupBackground() {
    // The DOS mute switches leave DS:2701h/2703h (selected levels) intact.
    hud.setup(cfg.music ? cfg.music : mutedMusic, cfg.sfx ? cfg.sfx : mutedSound, cfg.music > 0, cfg.sfx > 0);
}

void Session::menus() {
    if (mode == Mode::main) {
        hud.image("MAINMENU.MNU");
        hud.highlight("MAINMENU.MNU", 257, 99 + 20 * difficulty, 57, 16);
        if (selected != 3)
            hud.highlight("MAINMENU.MNU", selected == 4 ? 221 : 5, selected == 4 ? 178 : 40 + 25 * selected,
                          94, 16);
        hud.button("EXTRAS", 3, 178, 98, selected == 3);
        hud.label("F2 " + callsign, 52, 167, 0xffffffff, true);
    } else if (mode == Mode::extras) {
        hud.galleryBackground();
        hud.button("EXTRAS", 23, 17, 274, true);
        hud.button("CINEMATICS", 89, 80, 142, selected == 0);
        hud.button("BACK", 89, 108, 142, selected == 1);
        hud.label("ENTER SELECT    ESC BACK", 160, 189, 0xffffffff, true);
    } else if (mode == Mode::gallery) {
        gallery.draw(data, hud, renderer());
    } else if (mode == Mode::setup) {
        setupBackground();

        for (int i = 0; i < int(std::size(setup)); ++i) {
            const auto& b = setup[i];
            if (b.text)
                hud.button(b.text, b.x, b.y, b.w, selected == i);
            else if (selected == i)
                highlight(hud, i);
        }
    } else if (mode == Mode::slots) {
        setupBackground();

        highlight(hud, action == Action::save ? 1 : action == Action::load ? 2 : 4);
        const bool any = std::any_of(catalogue.begin(), catalogue.end(),
                                     [](const auto& row) { return row.title != "EMPTY"; });
        hud.files(any || action == Action::save);
        for (int i = 0; i < int(catalogue.size()); ++i) {
            const auto& row = catalogue[i];
            auto description = entry.slotTitle(i, row.title);
            if (row.level.empty() && row.title == "EMPTY" && description == "EMPTY") {
                if (i != slot) continue;
                if (action == Action::save) description.clear();
            }
            if (!row.level.empty() && description.empty()) description = row.title;
            hud.fileRow(i, description, row.level, row.score, i == slot);
        }
        const auto hint = action == Action::save ? "   F2 EDIT DESCRIPTION" : "";
        hud.label("SLOT " + std::to_string(slot + 1) + "/8" + hint, 160, 168, 0xffffffff, true);
    } else if (mode == Mode::settings) {
        optionsPage->draw(renderer(), cfg, warning);
        return;
    } else if (mode == Mode::score)
        hud.draw(*game, 3);
    else if (mode == Mode::dead) {
        hud.image("DEATHTX2.IMG");
        panel(15, 159, 290, 38);
        hud.text("ENTER TO RESTART", 59, 165);
        hud.text("L LOAD    ESC MENU", 59, 180);
    } else if (mode == Mode::music) {
        hud.image("MAINMENU.MNU");
        panel(40, 140, 240, 26);
        hud.text(options.music, 56, 149);
    } else if (mode == Mode::confirm) {
        hud.image("MAINMENU.MNU");
        panel(38, 72, 244, 56);
        hud.text(action == Action::quit    ? "QUIT GAME?"
                 : action == Action::leave ? "ABANDON GAME?"
                 : action == Action::erase ? "DELETE SAVE?"
                                           : "REPLACE SAVE?",
                 86, 83);
        hud.text("Y YES       N NO", 78, 107);
    }
    if (entry.active()) entry.draw(hud);
    if (!warning.empty()) hud.text(warning, 57, 188, 0xff8844ff);
}

} // namespace tr
