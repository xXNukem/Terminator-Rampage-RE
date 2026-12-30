#include "ui/settings_menu.h"
#include "assets/flc.h"
#include "assets/packed_data.h"

#include <algorithm>
#include <array>
#include <iterator>
#include <numeric>
#include <utility>
#include <stdexcept>
#include <string_view>

namespace tr::ui {
namespace {
using Menu = SettingsMenu;
using Field = Menu::Field;
constexpr int keys = 4;
constexpr std::array<std::string_view, 4> names{"GRAPHICS", "SOUND", "CONTROLS", "GAMEPLAY"};
constexpr Field fields[][8] = {
    {Menu::resolution, Menu::fullscreen, Menu::renderer, Menu::aspect, Menu::sync, Menu::limit, Menu::fov, Menu::none},
    {Menu::musicSwitch, Menu::music, Menu::soundSwitch, Menu::sound, Menu::none},
    {Menu::sensitivity, Menu::invert, Menu::keyboard, Menu::none},
    {Menu::smooth, Menu::scale, Menu::movement, Menu::none}};
constexpr const char* actions[] = {"FORWARD", "BACK", "LEFT", "RIGHT", "USE", "RUN", "MAP"};
constexpr const char* labels[] = {"RESOLUTION", "FULLSCREEN", "VSYNC",       "RENDERER",    "ASPECT",
                                  "FOV",        "FPS LIMIT",  "MOUSE SPEED", "INVERT TURN", "SMOOTH VIEW",
                                  "HUD SCALE",  "MUSIC VOL.", "SOUND VOL.",  "KEYBOARD",    "DEFAULTS",
                                  "RETURN",     "MUSIC",      "SOUND FX",    "KEYBOARD",    "MOVEMENT"};
constexpr const char* help[] = {"WINDOW SIZE",   "FULL SCREEN",    "VERTICAL SYNC", "WORLD DISPLAY",
                                "SCREEN RATIO",  "DEFAULT 90 AT 4:3",  "FRAME LIMIT",   "TURN RATE",
                                "MOUSE AXIS",    "INTERPOLATION",  "DISPLAY SIZE",  "MUSIC LEVEL",
                                "EFFECTS LEVEL", "ASSIGN KEYS",    "RESET ALL",     "BACK TO SETUP",
                                "MUSIC SWITCH",  "EFFECTS SWITCH", "ASSIGN KEY",    "WALK AND RUN"};
constexpr const char* drivers[] = {"AUTO", "CPU", "GPU"};
constexpr const char* ratios[] = {"4:3", "AUTO", "16:9", "21:9", "32:9"};

// Translate a single original cel to the common MNU palette once, on entry.
Image cel(const Data& data, const Palette& palette, const char* file, int frame) {
    Film film(data.get(file));
    for (int i = 0; i <= frame; ++i)
        if (!film.next()) throw std::runtime_error("Missing options illustration");
    Plate::Map map{};
    for (unsigned i = 0; i < map.size(); ++i) {
        int best = 3 * 256 * 256;
        for (unsigned j = 0; j < palette.size(); ++j) {
            int error = 0;
            for (int shift : {24, 16, 8}) {
                const int delta = int((film.palette[i] >> shift) & 255) - int((palette[j] >> shift) & 255);
                error += delta * delta;
            }
            if (error < best) {
                best = error;
                map[i] = std::uint8_t(j);
            }
        }
    }
    for (auto& index : film.pixels)
        index = map[index];
    return {320, 200, 0, 0, std::move(film.pixels)};
}
std::string value(Field field, const Settings& s, int row) {
    const auto flag = [](bool on) {
        return on ? "ON" : "OFF";
    };
    switch (field) {
    case Menu::resolution:
        return std::to_string(s.width) + "X" + std::to_string(s.height);
    case Menu::fullscreen:
        return flag(s.fullscreen);
    case Menu::sync:
        return flag(s.sync);
    case Menu::renderer:
        return drivers[s.renderer];
    case Menu::aspect:
        return ratios[s.aspect];
    case Menu::fov:
        return std::to_string(s.fov);
    case Menu::limit:
        return s.limit ? std::to_string(s.limit) : "OFF";
    case Menu::sensitivity:
        return std::to_string(s.sensitivity);
    case Menu::invert:
        return flag(s.invert);
    case Menu::smooth:
        return flag(s.smooth);
    case Menu::movement:
        return s.movement == Movement::automatic ? "AUTO" : s.movement == Movement::dos ? "DOS" : "UNIFORM";
    case Menu::scale:
        return std::to_string(s.scale) + "%";
    case Menu::musicSwitch:
        return flag(s.music);
    case Menu::soundSwitch:
        return flag(s.sfx);
    case Menu::keyboard:
        return "CHANGE";
    case Menu::rebind: {
        auto name = upper(SDL_GetScancodeName(s.keys[row]));
        if (name.empty() || name.size() > 19) name = "KEY " + std::to_string(int(s.keys[row]));
        return name;
    }
    default:
        return {};
    }
}
}
SettingsMenu::SettingsMenu(Art& images, const Data& data)
    : art(images), plate(images), cursor(menuPointer(data)) {
    std::iota(highlight.begin(), highlight.end(), 0);
    for (int i = 0; i < 10; ++i)
        highlight[160 + i] = std::uint8_t(240 + i);
    const auto& palette = art.palette("SETUP.MNU");
    illustrations[0] = cel(data, palette, "CHEYENNE.FLC", 40);
    illustrations[1] = cel(data, palette, "NUKT800.FLC", 38);
}
void SettingsMenu::open() {
    tab = row = 0;
    binding = false;
    px = py = -1;
}
int SettingsMenu::count() const {
    if (tab == keys) return 7;
    const auto& list = fields[tab];
    return int(std::find(std::begin(list), std::end(list), none) - std::begin(list));
}
int SettingsMenu::top(int index) const {
    return 66 + index * (108 / count()) + (108 / count() - 14) / 2;
}
SettingsMenu::Field SettingsMenu::current() const {
    if (row >= count()) return row == count() ? defaults : leave;
    return tab == keys ? rebind : fields[tab][row];
}
SettingsMenu::Command SettingsMenu::changeTab(int next) {
    tab = next;
    row = 0;
    binding = false;
    return {none, 1, -1, "BEEP2"};
}
SettingsMenu::Command SettingsMenu::adjust(int direction) {
    const auto field = current();
    if (field == keyboard) return changeTab(keys);
    if (field == leave && tab == keys) {
        changeTab(2);
        row = 2;
        return {none, 1, -1, "BEEP2"};
    }
    if (field == rebind) {
        binding = true;
        return {none, 1, -1, "BEEP2"};
    }
    return {field, direction, -1, "CLICK"};
}
SettingsMenu::Command SettingsMenu::key(SDL_Scancode code, SDL_Keymod modifiers, Settings& s,
                                        std::string& warning) {
    px = py = -1;
    warning.clear();
    if (binding) {
        if (code != SDL_SCANCODE_ESCAPE) {
            if (!bindable(code)) {
                warning = "RESERVED KEY";
                return {none, 1, -1, "BEEP"};
            }
            for (auto& mapped : s.keys)
                if (mapped == code) mapped = s.keys[row];
            s.keys[row] = code;
        }
        binding = false;
        return {none, 1, -1, "BEEP2"};
    }
    if (code == SDL_SCANCODE_ESCAPE) {
        row = count() + 1;
        return adjust(1);
    }
    if (code == SDL_SCANCODE_TAB || code == SDL_SCANCODE_PAGEUP || code == SDL_SCANCODE_PAGEDOWN) {
        const int direction =
            code == SDL_SCANCODE_PAGEUP || (code == SDL_SCANCODE_TAB && (modifiers & SDL_KMOD_SHIFT)) ? -1
                                                                                                      : 1;
        return changeTab(((tab == keys ? 2 : tab) + direction + 4) % 4);
    }
    constexpr SDL_Scancode hot[] = {SDL_SCANCODE_G, SDL_SCANCODE_S, SDL_SCANCODE_C, SDL_SCANCODE_P};
    for (int i = 0; i < 4; ++i)
        if (code == hot[i]) return changeTab(i);
    if (code == SDL_SCANCODE_UP || code == SDL_SCANCODE_DOWN) {
        const int n = count() + 2;
        row = (row + (code == SDL_SCANCODE_UP ? -1 : 1) + n) % n;
        return {none, 1, -1, "BEEP"};
    }
    if (code == SDL_SCANCODE_LEFT || code == SDL_SCANCODE_RIGHT) {
        if (row >= count()) {
            row = count() + (row == count());
            return {none, 1, -1, "BEEP"};
        }
        if (current() != rebind) return adjust(code == SDL_SCANCODE_LEFT ? -1 : 1);
    }
    if (code == SDL_SCANCODE_RETURN || code == SDL_SCANCODE_SPACE || code == SDL_SCANCODE_KP_ENTER)
        return adjust(1);
    return {};
}
SettingsMenu::Command SettingsMenu::pointer(int x, int y, bool click) {
    px = x;
    py = y;
    if (x < 0 || x >= 320 || y < 0 || y >= 200) return {};
    if (binding && !click) return {};
    if (click && binding) {
        binding = false;
        return {none, 1, -1, "BEEP"};
    }
    if (y >= 39 && y < 59) return click ? changeTab(x / 80) : Command{};
    if (y >= 180 && (x < 80 || x >= 240)) {
        row = count() + (x >= 240);
        return click ? adjust(1) : Command{};
    }
    if (x < 7 || x >= 181) return {};
    for (int i = 0; i < count(); ++i) {
        if (y < top(i) || y >= top(i) + 14) continue;
        row = i;
        if (!click) return {};
        if ((current() == music || current() == sound) && x >= 97 && x < 167)
            return {current(), 1, 1 + (x - 97) / 7, "CLICK"};
        return adjust(x >= 83 && x < 115 ? -1 : 1);
    }
    return {};
}
void SettingsMenu::button(std::string_view title, int x, int y, bool selected) {
    const auto& image = art.get("MAINMENU.MNU");
    const auto* colors = selected ? &highlight : nullptr;
    plate.copy(image, {3, 38, 19, 20}, {x, y, 19, 20}, -1, colors);
    // Sample the central cobalt ramp above and below the baked lettering.
    plate.copy(image, {22, 38, 60, 7}, {x + 19, y, 42, 7}, -1, colors);
    plate.copy(image, {22, 44, 60, 1}, {x + 19, y + 7, 42, 6}, -1, colors);
    plate.copy(image, {22, 51, 60, 7}, {x + 19, y + 13, 42, 7}, -1, colors);
    plate.copy(image, {82, 38, 19, 20}, {x + 61, y, 19, 20}, -1, colors);
    const int left = x + 40 - plate.font.run(title, false).width() / 2;
    plate.text(title, left, y + 7, selected ? 110 : 19);
    plate.text(title.substr(0, 1), left, y + 7, selected ? 15 : 14);
}
void SettingsMenu::displayRow(int i, const Settings& s) {
    const bool active = row == i;
    const auto field = tab == keys ? rebind : fields[tab][i];
    const int y = top(i);
    const auto ink = active ? 15 : 17;
    if (active) plate.pen.fill(7, y, 174, 14, 249);
    const auto& setup = art.get("SETUP.MNU");
    plate.copy(setup, {11, 60, 8, 7}, {10, y + 3, 8, 7}, -1, active ? &highlight : nullptr);
    plate.text(tab == keys ? actions[i] : labels[field], 21, y + 4, ink);
    if (field != rebind && field != keyboard) {
        plate.text("<", 89, y + 4, active ? 14 : 19);
        plate.text(">", 173, y + 4, active ? 14 : 19);
    }
    if (field == music || field == sound) {
        const int amount = field == music ? s.music : s.sfx;
        for (int p = 0; p < 10; ++p)
            plate.copy(setup, {85, 178, 8, 7}, {97 + p * 7, y + 3, 7, 7}, -1,
                       p < amount ? &highlight : nullptr);
    } else {
        const std::string text = active && binding ? "PRESS KEY" : value(field, s, i);
        const bool small = plate.font.run(text, false).width() > 77;
        plate.center(text, 132, y + 4, active ? 14 : 16, 1, small);
    }
}
void SettingsMenu::draw(SDL_Renderer* out, const Settings& s, const std::string& warning) {
    auto& p = plate.pen;
    const auto& main = art.get("MAINMENU.MNU");
    const auto& setup = art.get("SETUP.MNU");
    const auto& load = art.get("LOADSAVE.MNU");
    // Continue the bare siding behind the former New Game button.
    plate.copy(main, {0, 0, 210, 39}, {0, 0, 210, 39});
    plate.copy(main, {0, 30, 102, 7}, {0, 37, 102, 2});
    plate.copy(main, {210, 0, 110, 48}, {210, 0, 110, 39});
    for (int i = 0; i < 4; ++i)
        button(names[i], i * 80, 39, i == (tab == keys ? 2 : tab));
    plate.copy(load, {36, 175, 195, 4}, {0, 59, 320, 141});
    plate.copy(load, {22, 36, 257, 139}, {5, 64, 178, 112});
    for (int i = 0; i < count(); ++i)
        displayRow(i, s);
    p.border({185, 64, 131, 112}, 105);
    p.border({186, 65, 129, 110}, 110);
    const Plate::Rect picture{187, 66, 127, 92};
    if (tab == 0)
        plate.copy(illustrations[0], {18, 34, 182, 132}, picture);
    else if (tab == 1)
        plate.copy(setup, {98, 54, 136, 99}, picture);
    else if (tab == 3)
        plate.copy(illustrations[1], {65, 46, 184, 134}, picture);
    else
        plate.copy(main, {112, 21, 111, 85}, picture);
    p.fill(187, 158, 127, 16, 169);
    const auto info = tab == keys && current() == leave ? "BACK TO CONTROLS" : help[current()];
    plate.center(info, 251, 163, 19);
    button("DEFAULTS", 0, 180, row == count());
    button("RETURN", 240, 180, row == count() + 1);
    plate.center(!warning.empty() ? warning
                 : binding        ? "ESC CANCEL"
                 : tab == keys    ? "ENTER CHANGE   ESC BACK"
                                  : "TAB PAGE   ARROWS CHANGE",
                 160, 187, warning.empty() ? 17 : 14, 1, true);
    if (!cursor.empty() && px >= 0 && py >= 0 && px < 320 && py < 200)
        p.image(cursor.data(), 16, 11, px - 1, py - 1, 0);
    plate.draw(out, art.palette("SETUP.MNU"));
}
}
