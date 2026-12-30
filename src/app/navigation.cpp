#include "app/session.h"

namespace tr {
void Session::confirm(Action op) {
    action = op;
    change(Mode::confirm);
}

void Session::back() {
    if (mode == Mode::settings) {
        options.persist();
        controls.configure(display.window(), cfg);
        change(Mode::setup);
        selected = 3;
    } else if (mode == Mode::confirm && (action == Action::overwrite || action == Action::erase)) {
        slots(action == Action::overwrite ? Action::save : Action::erase);
    } else if (mode == Mode::main)
        confirm(Action::quit);
    else if (mode == Mode::game)
        change(Mode::setup);
    else if (mode == Mode::dead || mode == Mode::score)
        menu();
    else if (mode == Mode::music)
        quit = true;
    else if (game && !game->state.player.health)
        change(Mode::dead);
    else
        change(game ? Mode::game : Mode::main);
}

void Session::enter() {
    switch (mode) {
    case Mode::main:
        if (!selected)
            start(1);
        else if (selected == 1)
            slots(Action::load);
        else if (selected == 2)
            change(Mode::setup);
        else if (selected == 3)
            change(Mode::extras);
        else
            confirm(Action::quit);
        break;
    case Mode::extras:
        if (selected == 0)
            change(Mode::gallery);
        else {
            change(Mode::main);
            selected = 3;
        }
        break;
    case Mode::setup:
        if (selected == 0)
            back();
        else if (selected == 1)
            slots(Action::save);
        else if (selected == 2)
            slots(Action::load);
        else if (selected == 3) {
            change(Mode::settings);
            audio.navigation("BEEP2");
        } else if (selected == 4)
            slots(Action::erase);
        else if (selected == 5) {
            if (game)
                confirm(Action::leave);
            else
                menu();
        } else
            confirm(Action::quit);
        break;
    case Mode::slots:
        execute();
        break;
    case Mode::confirm:
        execute(true);
        break;
    case Mode::dead:
        start(diagnostic ? options.level : 1, diagnostic);
        break;
    case Mode::score:
        menu();
        break;
    default:
        break;
    }
}

} // namespace tr
