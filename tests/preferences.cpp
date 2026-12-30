#include "app/options.h"
#include <chrono>
#include <fstream>
#include <stdexcept>
namespace tr {
namespace {
namespace fs = std::filesystem;
struct Profile {
    fs::path home =
        fs::temp_directory_path() /
        ("tr-options-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    Profile() {
        if (!fs::create_directory(home)) throw std::runtime_error("Cannot create preferences fixture");
    }
    ~Profile() {
        std::error_code ec;
        fs::remove(home / "options.txt", ec);
        fs::remove(home, ec);
    }
};
}
void testPreferences() {
    Profile temp;
    char program[] = "rampage", fixed[] = "--benchmark-action-fixed", action[] = "--benchmark-action";
    char* args[] = {program, fixed, action};
    const Options repeatable(2, args, temp.home);
    const Options realtime(3, args, temp.home);
    if (!repeatable.benchmark || !repeatable.actionBench || !repeatable.fixedBench ||
        !realtime.benchmark || !realtime.actionBench || realtime.fixedBench)
        throw std::runtime_error("Action benchmark time step");
    Options write(0, nullptr, temp.home);
    write.data = temp.home / fs::u8path(u8"Instalación con espacios 日本");
    auto& config = write.settings;
    if (!config.uniformMovement(false) || config.uniformMovement(true))
        throw std::runtime_error("Automatic movement profile");
    config.movement = Movement::uniform;
    config.width = 3440;
    config.height = 1440;
    config.aspect = 4;
    config.fov = 98;
    config.fullscreen = true;
    config.sync = false;
    config.smooth = false;
    config.renderer = 1;
    config.limit = 144;
    config.sensitivity = 14;
    config.scale = 125;
    config.music = 3;
    config.sfx = 2;
    config.invert = true;
    config.keys[0] = SDL_SCANCODE_Z;
    write.persist();
    const Options read(0, nullptr, temp.home);
    const auto& s = read.settings;
    if (read.data != write.data || s.width != 3440 || s.height != 1440 || s.aspect != 4 || s.fov != 98 ||
        !s.fullscreen || s.sync || s.smooth || s.renderer != 1 || s.limit != 144 || s.sensitivity != 14 ||
        s.scale != 125 || s.music != 3 || s.sfx != 2 || !s.invert || s.keys != config.keys ||
        !s.uniformMovement(true))
        throw std::runtime_error("Profile lost an option");
    const auto file = temp.home / "options.txt";
    fs::resize_file(file, fs::file_size(file) - 2);
    const Options legacy(0, nullptr, temp.home);
    if (legacy.settings.keys != config.keys || legacy.settings.movement != Movement::automatic)
        throw std::runtime_error("Legacy bindings or default movement lost");
    config = Settings{};
    write.persist();
    const Options reset(0, nullptr, temp.home);
    if (reset.settings.fov != 90 || reset.settings.keys != Settings{}.keys || reset.settings.invert)
        throw std::runtime_error("Profile defaults");
    write.headless = true;
    config.fov = 60;
    write.persist();
    if (Options(0, nullptr, temp.home).settings.fov != 90)
        throw std::runtime_error("Diagnostics modified profile");
    if (bindable(SDL_SCANCODE_1) || bindable(SDL_SCANCODE_ESCAPE) || bindable(SDL_SCANCODE_T) ||
        !bindable(SDL_SCANCODE_X))
        throw std::runtime_error("Invalid action binding");
    std::ofstream(temp.home / "options.txt") << "truncated 640";
    if (Options(0, nullptr, temp.home).settings.width != Settings{}.width)
        throw std::runtime_error("Truncated profile accepted");
}
}

namespace tr {
// Drive the same settings screens as the visible application. Isolate all
// settings writes in a private profile and let a new session read them.
void testSettingsMenu(const char* directory) {
    Profile profile;
    {
        Profile isolated;
        Options launch(0, nullptr, isolated.home);
        const auto root = fs::canonical(fs::u8path(directory));
        if (Options::besideApp(root / "Game.app/Contents/Resources/") != root)
            throw std::runtime_error("Bundle lookup");
        int calls = 0;
        auto choose = [&](const std::string& message) {
            if (++calls == 1) {
                if (message.find("requires the original") == std::string::npos) throw std::runtime_error("Prompt");
                return isolated.home;
            }
            if (calls > 2 || message.find("RAMPAGE.EXE") == std::string::npos)
                throw std::runtime_error("Incomplete folder");
            return root;
        };
        if (!launch.locate(choose, isolated.home) || calls != 2) throw std::runtime_error("Retry");
        Options saved(0, nullptr, isolated.home);
        if (!saved.locate(choose, isolated.home) || saved.data != root) throw std::runtime_error("Saved path");
        saved.data = isolated.home;
        if (!saved.locate(choose, root) || saved.data != root) throw std::runtime_error("Adjacent path");
        saved.explicitData = true;
        saved.data = isolated.home;
        if (saved.locate([](const auto&) { return fs::path{}; }, root)) throw std::runtime_error("Cancel");
    }
    SDL_SetHint(SDL_HINT_VIDEO_DRIVER, "dummy");
    SDL_SetHint(SDL_HINT_AUDIO_DRIVER, "dummy");
    for (bool defaults : {false, true}) {
        Options options(0, nullptr, profile.home);
        options.data = fs::u8path(directory);
        options.skip = true;
        const auto key = [](SDL_Scancode code) {
            SDL_Event e{};
            e.key.scancode = code;
            for (auto type : {SDL_EVENT_KEY_DOWN, SDL_EVENT_KEY_UP}) {
                e.type = type;
                e.key.down = type == SDL_EVENT_KEY_DOWN;
                if (!SDL_PushEvent(&e)) throw std::runtime_error(SDL_GetError());
            }
        };
        play(options, [&](int frame, SDL_Renderer*) {
            if (frame == 1) {
                key(SDL_SCANCODE_DOWN);
                key(SDL_SCANCODE_DOWN);
                key(SDL_SCANCODE_RETURN);
                for (int i = 0; i < 3; ++i)
                    key(SDL_SCANCODE_DOWN);
                key(SDL_SCANCODE_RETURN);
            } else if (frame == 2) {
                if (defaults) {
                    key(SDL_SCANCODE_UP);
                    key(SDL_SCANCODE_UP);
                    key(SDL_SCANCODE_RETURN);
                } else {
                    const auto change = [&] {
                        key(SDL_SCANCODE_RIGHT);
                        key(SDL_SCANCODE_DOWN);
                    };
                    change();               // Resolution
                    key(SDL_SCANCODE_DOWN); // Fullscreen
                    change();               // Renderer
                    change();               // Aspect
                    key(SDL_SCANCODE_DOWN); // VSync
                    change();               // Frame limit
                    change(); // Field of view
                    key(SDL_SCANCODE_TAB);
                    key(SDL_SCANCODE_DOWN);
                    change(); // Music
                    key(SDL_SCANCODE_DOWN);
                    change(); // Effects
                    key(SDL_SCANCODE_TAB);
                    change();                 // Speed
                    change();                 // Invert
                    key(SDL_SCANCODE_RETURN); // Keyboard
                    key(SDL_SCANCODE_RETURN); // Capture
                    key(SDL_SCANCODE_F1);
                    key(SDL_SCANCODE_Z);
                    key(SDL_SCANCODE_ESCAPE);
                    key(SDL_SCANCODE_TAB);
                    change(); // Interpolation
                    change(); // HUD
                    change(); // Movement
                }
            } else {
                key(SDL_SCANCODE_ESCAPE);
                SDL_Event quit{};
                quit.type = SDL_EVENT_QUIT;
                if (!SDL_PushEvent(&quit) || frame > 5) throw std::runtime_error("Menu did not exit");
            }
        });
        const Options restored(0, nullptr, profile.home);
        const auto& s = restored.settings;
        if (!defaults &&
            (s.fov != 95 || s.renderer != 1 || s.aspect != 2 || s.width != 1440 || s.height != 900 ||
             s.sensitivity != 6 || s.limit != 150 || s.smooth || !s.invert || s.music != 8 || s.sfx != 10 ||
             s.scale != 125 || s.keys[0] != SDL_SCANCODE_Z || s.uniformMovement(false)))
            throw std::runtime_error("Menu settings did not survive restart");
        if (defaults && (s.keys != Settings{}.keys || s.fov != 90 || s.width != 1280 || s.music != 7 ||
                         s.sfx != 9 || !s.smooth || s.invert || s.movement != Movement::automatic))
            throw std::runtime_error("Defaults did not survive restart");
    }
    for (bool wide : {false, true}) {
        Options options(0, nullptr, profile.home);
        options.data = fs::u8path(directory);
        options.skip = true;
        options.original = !wide;
        options.settings.width = wide ? 3440 : 320;
        options.settings.height = wide ? 1440 : 240;
        const float h = float(options.settings.height), w = h * 4 / 3;
        const float left = (options.settings.width - w) / 2;
        play(options, [&](int frame, SDL_Renderer*) {
            const auto click = [&](int x, int y) {
                SDL_Event event{};
                event.type = SDL_EVENT_MOUSE_BUTTON_DOWN;
                event.button.button = SDL_BUTTON_LEFT;
                event.button.x = left + (x + .5f) * w / 320;
                event.button.y = (y + .5f) * h / 200;
                if (!SDL_PushEvent(&event)) throw std::runtime_error(SDL_GetError());
            };
            switch (frame) {
            case 1:
                click(50, 96);
                break; // Setup
            case 2:
                click(96, 138);
                break;
            case 3:
                click(120, 49);
                break; // Sound
            case 4:
                click(118, 105); // Fourth step
                click(146, 159); // Eighth step
                click(201, 49);
                break;
            case 5:
                click(90, 83);
                click(35, 51);
                break; // Decrease sensitivity, graphics
            case 6:
                click(173, 163);
                click(270, 51);
                click(173, 160);
                click(272, 188);
                break;
            default: {
                SDL_Event quit{};
                quit.type = SDL_EVENT_QUIT;
                if (!SDL_PushEvent(&quit) || frame > 8) throw std::runtime_error("Options mouse navigation");
            }
            }
        });
        const Options read(0, nullptr, profile.home);
        const auto& s = read.settings;
        const int steps = wide ? 2 : 1;
        if (s.music != 4 || s.sfx != 8 || s.sensitivity != 5 - steps || s.fov != 90 + 5 * steps ||
            s.movement != (wide ? Movement::uniform : Movement::dos))
            throw std::runtime_error("Mouse scaling or persistence at " + std::to_string(s.width));
    }
    SDL_Quit();
}
}
