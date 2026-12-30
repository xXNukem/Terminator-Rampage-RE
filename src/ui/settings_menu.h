#pragma once

#include "ui/plate.h"
#include "ui/settings.h"
#include <array>
#include <string>

namespace tr::ui {
class SettingsMenu {
public:
    enum Field {
        resolution,
        fullscreen,
        sync,
        renderer,
        aspect,
        fov,
        limit,
        sensitivity,
        invert,
        smooth,
        scale,
        music,
        sound,
        keyboard,
        defaults,
        leave,
        musicSwitch,
        soundSwitch,
        rebind,
        movement,
        none
    };
    struct Command {
        Field field = none;
        int direction = 1;
        int value = -1;
        const char* cue = nullptr;
    };
    SettingsMenu(Art&, const Data&);
    void open();
    Command key(SDL_Scancode, SDL_Keymod, Settings&, std::string& warning);
    Command pointer(int x, int y, bool click);
    void draw(SDL_Renderer*, const Settings&, const std::string& warning);
    bool listening() const { return binding; }
    bool hasCursor() const { return !cursor.empty(); }

private:
    Art& art;
    Plate plate;
    Plate::Map highlight{};
    Bytes cursor;
    std::array<Image, 2> illustrations;
    int tab = 0, row = 0, px = -1, py = -1;
    bool binding = false;
    int count() const;
    int top(int index) const;
    Field current() const;
    Command changeTab(int next);
    Command adjust(int direction);
    void button(std::string_view, int x, int y, bool selected);
    void displayRow(int, const Settings&);
};
}
