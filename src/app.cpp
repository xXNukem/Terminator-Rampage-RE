#include <vortex/core/math/constants.h>
#include "options.h"
#include "benchmark.h"
#include "scene.h"
#include "audio.h"
#include "hud.h"
#include "movie.h"
#include "cinema/gallery.h"
#include "cinema/branding.h"
#include "ui/entry.h"
#include "ui/settings_menu.h"
#include "ui/notices.h"
#include <vortex/core/frame_sequence.h>
#include <vortex/input/sdl_input.h>
#ifdef TR_GPU
#include <vortex/gpu/presenter.h>
#endif
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <iostream>
#include <stdexcept>
#include <utility>

namespace tr {
namespace {
namespace video = vortex::presentation;
constexpr const char* title = "The Terminator: Rampage RE";
std::uint32_t localBiosSeed() {
    SDL_Time now{};
    SDL_DateTime local{};
    if (!SDL_GetCurrentTime(&now) || !SDL_TimeToDateTime(now, &local, true)) return dosRandom::seed;
    const auto seconds = static_cast<std::uint64_t>(local.hour) * 3600 + local.minute * 60 + local.second;
    return dosRandom::biosSeed(seconds * 1000000 + local.nanosecond / 1000);
}
void check(bool success) {
    if (!success) throw std::runtime_error(SDL_GetError());
}
struct Screen {
    SDL_Renderer* renderer;
    int w = 0, h = 0;
    SDL_Rect panel{};
    void clear() {
        check(SDL_SetRenderScale(renderer, 1, 1));
        check(SDL_SetRenderViewport(renderer, nullptr));
        check(SDL_GetCurrentRenderOutputSize(renderer, &w, &h));
        check(SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255));
        check(SDL_RenderClear(renderer));
        panel = fit(4. / 3);
    }
    SDL_Rect fit(double aspect) const {
        const int width = std::min(w, int(std::round(h * aspect)));
        const int height = std::min(h, int(std::round(w / aspect)));
        return {(w - width) / 2, (h - height) / 2, width, height};
    }
    std::pair<int, int> point(float x, float y) const {
        if (!panel.w || !panel.h) return {-1, -1};
        return {int(std::floor((x - panel.x) * 320 / panel.w)),
                int(std::floor((y - panel.y) * 200 / panel.h))};
    }
    void ui() {
        const float sx = panel.w / 320.f, sy = panel.h / 200.f;
        check(SDL_SetRenderScale(renderer, sx, sy));
        const SDL_Rect logical{int(std::lround(panel.x / sx)), int(std::lround(panel.y / sy)), 320, 200};
        check(SDL_SetRenderViewport(renderer, &logical));
    }
    void reset() {
        check(SDL_SetRenderScale(renderer, 1, 1));
        check(SDL_SetRenderViewport(renderer, nullptr));
    }
};
void open(video::Display& display, const Options& options) {
    const auto& s = options.settings;
    if (options.headless) {
        check(display.openSurface(s.width, s.height));
        return;
    }
    SDL_WindowFlags flags = SDL_WINDOW_RESIZABLE;
    if (options.highDpi) flags |= SDL_WINDOW_HIGH_PIXEL_DENSITY;
    const video::WindowOptions window{title, s.width, s.height, flags};
#ifdef TR_GPU
    if (!display.open(window, [](SDL_Window* w) {
#ifdef __APPLE__
            return vortex::gpu::createPresenter(w, SDL_GPU_SHADERFORMAT_MSL);
#else
        return vortex::gpu::createPresenter(w,SDL_GPU_SHADERFORMAT_SPIRV|SDL_GPU_SHADERFORMAT_DXIL);
#endif
        })) {
        std::cerr << "GPU presenter unavailable: " << SDL_GetError() << '\n';
        check(display.open(window));
    }
#else
    check(display.open(window));
#endif
    if (s.fullscreen) check(SDL_SetWindowFullscreen(display.window(), true));
    if (options.highDpi)
        std::cout << "SDL pixel density " << SDL_GetWindowPixelDensity(display.window()) << "\n";
    if (!SDL_SetRenderVSync(display.renderer(), options.benchmark && !options.limited ? 0 : int(s.sync)))
        std::cerr << "VSync: " << SDL_GetError() << '\n';
}
void capture(SDL_Renderer* renderer, const std::filesystem::path& path) {
    const auto frame = video::readFrame(renderer);
    check(frame && SDL_SavePNG(frame.get(), path.u8string().c_str()));
}
enum class Mode { main, extras, gallery, game, setup, settings, slots, confirm, dead, score, music };
enum class Action { load, save, erase, quit, overwrite, leave };
constexpr int resolutions[][2] = {{640, 480},   {960, 720},   {1280, 720}, {1440, 900},
                                  {1920, 1080}, {2560, 1440}, {3440, 1440}};
constexpr SDL_Scancode numbers[] = {SDL_SCANCODE_1, SDL_SCANCODE_2, SDL_SCANCODE_3, SDL_SCANCODE_4,
                                    SDL_SCANCODE_5, SDL_SCANCODE_6, SDL_SCANCODE_7, SDL_SCANCODE_8};

class Session {
    Options options;
    Settings& cfg;
    const Data& data;
    const std::vector<Level>& levels;
    video::Display& display;
    Screen screen;
    Art art;
    Audio audio;
    Hud hud;
    std::unique_ptr<ui::SettingsMenu> optionsPage;
    bool hidCursor = false;
    Scene scene;
    std::unique_ptr<vortex::input::SDLInput> input;
    std::unique_ptr<Game> game;
    std::unique_ptr<Movie> movie;
    std::unique_ptr<Branding> branding;
    Gallery gallery;
    Entry entry;
    std::string callsign = "PLAYER";
    std::uint32_t sessionSeed = 0;
    bool firstFrame = false, expandedInventory = false;
    int mutedMusic = 0, mutedSound = 0;
    Mode mode = Mode::main;
    Action action = Action::load;
    int selected = 0, page = 0, difficulty = 1, slot = 0, combatTrack = 0, trackLevel = 0;
    bool quit = false, codes = false, diagnostic = false;
    Input pending;
    std::string warning;
    vortex::FixedFrameClock clock;
    double phase = 0;
    int worldW = 0, worldH = 0;
    std::uint64_t simNs = 0, steps = 0;
    SDL_Renderer* renderer() const { return display.renderer(); }
    bool active() const { return mode == Mode::game && !movie && !page; }
    struct Slot {
        std::string title = "EMPTY", level, score;
    };
    std::array<Slot, 8> catalogue;
    std::filesystem::path file(int index) const {
        return options.home / ((diagnostic ? "diagnostic-" : "slot-") + std::to_string(index + 1) + ".sav");
    }
    void change(Mode next) {
        mode = next;
        selected = 0;
        page = 0;
        if (next == Mode::settings) {
            if (!optionsPage) optionsPage = std::make_unique<ui::SettingsMenu>(art, data);
            optionsPage->open();
            if (display.window() && optionsPage->hasCursor() && SDL_CursorVisible())
                hidCursor = SDL_HideCursor();
        } else if (hidCursor) {
            SDL_ShowCursor();
            hidCursor = false;
        }
        turnAge = keyboardTurn = previousTurn = 0;
        pending = {};
        warning.clear();
        if (input) input->invalidateContext();
        audio.pause(game && mode != Mode::main && mode != Mode::game && !movie);
    }
    void sequence(Sequence type, const std::string& name = {}) {
        audio.pause(false);
        firstFrame = mode == Mode::gallery;
        movie = std::make_unique<Movie>(data, audio, hud, renderer(), type, name);
        pending = {};
        if (input) input->invalidateContext();
    }
    void music() {
        if (!game || !active()) return;
        const int number = game->state.number;
        const bool cue = audio.takeMusicCue();
        if (number != trackLevel || (combatTrack && cue && !game->state.combat)) {
            combatTrack = 0;
            trackLevel = number;
            audio.music("WALK_" + std::to_string(number == 32 ? 7 : 1 + (number - 1) % 6));
        }
        if (!combatTrack && game->state.combat) {
            combatTrack = 4 - int((game->state.random >> 8) % 4);
            audio.music("COMBAT_" + std::to_string(combatTrack));
        }
    }
    void galleryAction(Gallery::Action next) {
        using Choice = Gallery::Action;
        if (next == Choice::none) return;
        if (next == Choice::back) {
            if (movie) {
                movie->pause(false);
                movie.reset();
                audio.stopSound();
                audio.resumeMenuMusic();
            } else
                change(Mode::extras);
            return;
        }
        if (movie) movie->pause(false);
        if (next == Choice::previous || next == Choice::next)
            gallery.step(next == Choice::previous ? -1 : 1, audio);
        else
            gallery.begin(next, audio);
        sequence(gallery.sequence(), gallery.filename());
    }
    void beginOriginal() {
        branding.reset();
        sequence(Sequence::intro);
        firstFrame = true;
    }
    void interruptBranding() {
        if (!branding->skip(audio)) beginOriginal();
    }
    void finishMovie() {
        if (mode == Mode::gallery) {
            if (gallery.advance(audio))
                sequence(gallery.sequence(), gallery.filename());
            else
                galleryAction(Gallery::Action::back);
            return;
        }
        const auto kind = movie->type();
        movie.reset();
        switch (kind) {
        case Sequence::single:
        case Sequence::credits:
            quit = true;
            break;
        case Sequence::death:
            change(Mode::dead);
            break;
        case Sequence::win:
            change(Mode::score);
            break;
        case Sequence::intro:
            sessionSeed = localBiosSeed();
            change(Mode::main);
            audio.music("INTRO");
            // 4CF8h prompts once, on entry from the introduction.
            entry.begin(display.window(), -1, callsign);
            break;
        default:
            change(Mode::game);
            music();
            break;
        }
    }
    void start(int level, bool direct = false) {
        game = std::make_unique<Game>(levels, level, difficulty);
        if (!direct && !options.headless) {
            if (!sessionSeed) sessionSeed = localBiosSeed();
            game->state.startRandom(sessionSeed);
        }
        game->state.callsign = callsign;
        // First campaign entry plays UPBERTA frames 0..4, including zero.
        if (!direct) game->state.player.raise = weapons[0].lift * cycleTicks;
        diagnostic = direct;
        trackLevel = 0;
        combatTrack = 0;
        change(Mode::game);
        notices::scan(*game);
        if (direct || options.skip)
            music();
        else
            sequence(Sequence::mission);
    }
    void menu() {
        game.reset();
        trackLevel = combatTrack = 0;
        diagnostic = false;
        change(Mode::main);
        audio.music("INTRO");
    }
    void slots(Action op) {
        if (op == Action::save && !game) {
            warning = "NO GAME TO SAVE";
            return;
        }
        action = op;
        entry.clearSlots();
        change(Mode::slots);
        // Keep disk access out of the rendering loop. Validate each save in
        // isolation and never mutate the player's game while listing slots.
        for (int i = 0; i < int(catalogue.size()); ++i) {
            auto& row = catalogue[i];
            row = {};
            try {
                if (!std::filesystem::exists(file(i))) continue;
                Game preview(levels);
                load(preview, file(i));
                auto name = preview.level().name;
                const auto prefix = name.find(": ");
                if (prefix != name.npos) name.erase(0, prefix + 2);
                row.title =
                    preview.state.description.empty() ? upper(name.substr(0, 16)) : preview.state.description;
                entry.existing(i, preview.state.description);
                row.level = std::to_string(preview.state.number);
                row.score = std::to_string(preview.state.player.score);
            } catch (const std::exception&) {
                row.title = "INVALID";
            }
        }
    }
    void execute(bool confirmed = false) {
        try {
            if (action == Action::quit) {
                sequence(Sequence::credits);
                return;
            }
            if (action == Action::leave) {
                menu();
                return;
            }
            if (action == Action::erase || action == Action::save || action == Action::overwrite) {
                if (!confirmed && std::filesystem::exists(file(slot))) {
                    if (action == Action::save) action = Action::overwrite;
                    change(Mode::confirm);
                    return;
                }
                if (action == Action::erase) {
                    if (confirmed) std::filesystem::remove(file(slot));
                    slots(Action::erase);
                    return;
                }
                if (!game) return;
                entry.saveSlot(*game, file(slot), slot);
                game->say("GAME SAVED");
            } else {
                if (!std::filesystem::exists(file(slot))) {
                    warning = "EMPTY SLOT";
                    return;
                }
                auto restored = std::make_unique<Game>(levels);
                load(*restored, file(slot));
                game = std::move(restored);
                trackLevel = 0;
                difficulty = game->state.difficulty;
                callsign = game->state.callsign;
                notices::scan(*game);
            }
            change(Mode::game);
            music();
        } catch (const std::exception& e) {
            warning = "FILE ERROR";
            std::cerr << e.what() << '\n';
        }
    }
    void confirm(Action op) {
        action = op;
        change(Mode::confirm);
    }
    void back() {
        if (mode == Mode::settings) {
            options.persist();
            configureInput();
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
    void configureInput() {
        if (auto* w = display.window())
            input = std::make_unique<vortex::input::SDLInput>(
                w,
                std::initializer_list<SDL_Scancode>{cfg.keys[0], cfg.keys[1], cfg.keys[2], cfg.keys[3],
                                                    cfg.keys[4], cfg.keys[5], cfg.keys[6],
                                                    SDL_SCANCODE_RETURN},
                SDL_BUTTON_LEFT);
    }
    void toggleVolume(bool musicRow) {
        auto& volume = musicRow ? cfg.music : cfg.sfx;
        auto& muted = musicRow ? mutedMusic : mutedSound;
        muted = volume ? volume : (muted ? muted : 8);
        volume = volume ? 0 : muted;
    }
    void settings(ui::SettingsMenu::Command command) {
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
            while (i < 6 && resolutions[i][0] != cfg.width)
                ++i;
            i = cycle(i, 7);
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
            cfg.aspect = cycle(cfg.aspect, 4);
            break;
        case Menu::fov:
            cfg.fov = std::clamp(cfg.fov + direction * 2, 45, 120);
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
            if ((field == Menu::sync || field == Menu::defaults) && !SDL_SetRenderVSync(renderer(), int(cfg.sync))) {
                int actual = 0;
                SDL_GetRenderVSync(renderer(), &actual);
                cfg.sync = actual != 0;
                warning = "VSYNC UNAVAILABLE";
            }
        }
    }
    void enter() {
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
            }
            else if (selected == 4)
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
    void key(SDL_Scancode k, SDL_Keymod mod) {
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
        if (mode==Mode::settings && (k!=SDL_SCANCODE_F11 || optionsPage->listening())) {
            settings(optionsPage->key(k,mod,cfg,warning));
            return;
        }
        if ((mode==Mode::main || mode==Mode::setup) && k==SDL_SCANCODE_O) {
            change(Mode::settings);
            audio.navigation("BEEP2");
            return;
        }
        if (k == SDL_SCANCODE_F11) {
            cfg.fullscreen = !cfg.fullscreen;
            if (display.window() && !SDL_SetWindowFullscreen(display.window(), cfg.fullscreen)) {
                cfg.fullscreen = bool(SDL_GetWindowFlags(display.window()) & SDL_WINDOW_FULLSCREEN);
                std::cerr << "Fullscreen: " << SDL_GetError() << '\n';
            }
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
        if (page) {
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
            return;
        }
        if (k == SDL_SCANCODE_ESCAPE) {
            back();
            return;
        }
        if (mode == Mode::game) {
            auto& p = game->state.player;
            if (k == cfg.keys[6] || k == SDL_SCANCODE_V || k == SDL_SCANCODE_I || k == SDL_SCANCODE_F9) {
                page = k == cfg.keys[6] ? 1 : k == SDL_SCANCODE_F9 ? 3 : 2;
                if (page == 1) hud.navigateMap(*game);
                expandedInventory = k == SDL_SCANCODE_I;
                pending = {};
                audio.pause(true);
                return;
            }
            if (k == cfg.keys[4] || k == SDL_SCANCODE_SPACE) pending.use = true;
            if (k == SDL_SCANCODE_RETURN) pending.fire = true;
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
            for (int i = 0; i < 8; ++i)
                if (k == numbers[i] || k == SDL_SCANCODE_F1 + i) {
                    if (codes && (mod & SDL_KMOD_CTRL) && i < 5)
                        game->cheat(i + 1);
                    else
                        pending.weapon = i;
                }
            return;
        }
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
        const int rows = mode == Mode::main       ? 5
                         : mode == Mode::extras   ? 2
                         : mode == Mode::slots    ? 8
                                                  : 7;
        row = (row + (k == SDL_SCANCODE_UP ? -1 : 1) + rows) % rows;
    }
    void click(float px, float py) {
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
        const auto [x,y]=screen.point(px,py);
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
            if (y >= 3 && y < 23) {
                if (x >= 2 && x < 74)
                    selected = 2;
                else if (x >= 78 && x < 151)
                    selected = 1;
                else if (x >= 155 && x < 228)
                    selected = 4;
                else if (x >= 246 && x < 319)
                    selected = 0;
                else
                    return;
            } else if (y >= 180 && y < 196 && x >= 236 && x < 314)
                selected = 6;
            else if (y >= 155 && y < 200 && x < 203) {
                const bool musicRow = y < 166 || (y >= 177 && y < 188);
                auto& volume = musicRow ? cfg.music : cfg.sfx;

                if (y < 177) {
                    if (x >= 82) return;
                    toggleVolume(musicRow);
                } else {
                    if (x < 86 || x > 199 || (x - 86) % 12 >= 6) return;
                    volume = 1 + (x - 86) / 12;
                }
                audio.volume(cfg.music * .1f, cfg.sfx * .1f);
                return;
            } else if (x >= 166 && x < 266 && y >= 128 && y < 148)
                selected = 5;
            else if ((x >= 54 && x < 154 && y >= 128 && y < 148) || (y >= 38 && y < 114))
                selected = 3;
            else
                return;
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
    void poll() {
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            if (input) input->handleEvent(e, active());
            if (e.type == SDL_EVENT_QUIT || e.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED) quit = true;
            if (e.type == SDL_EVENT_TEXT_INPUT && entry.active()) entry.text(e.text.text);
            if (e.type == SDL_EVENT_KEY_DOWN && !e.key.repeat) key(e.key.scancode, e.key.mod);
            if (mode == Mode::settings && e.type == SDL_EVENT_MOUSE_MOTION &&
                SDL_ConvertEventToRenderCoordinates(renderer(), &e)) {
                const auto [x, y] = screen.point(e.motion.x, e.motion.y);
                optionsPage->pointer(x, y, false);
            }
            if (e.type == SDL_EVENT_MOUSE_BUTTON_DOWN && (e.button.button == SDL_BUTTON_LEFT || branding) && !active()) {
                if (SDL_ConvertEventToRenderCoordinates(renderer(), &e)) click(e.button.x, e.button.y);
            }
            if (e.type == SDL_EVENT_MOUSE_WHEEL && page == 1 && e.wheel.y)
                hud.navigateMap(*game, 0, 0, e.wheel.y > 0 ? 1 : -1);
            if (e.type == SDL_EVENT_MOUSE_WHEEL && active()) {
                const auto& p = game->state.player;
                for (int i = 1; i <= 8; ++i) {
                    const int w = (p.weapon + (e.wheel.y > 0 ? i : -i) + 8) % 8;
                    if (p.owned & (1 << w)) {
                        pending.weapon = w;
                        break;
                    }
                }
            }
        }
        if (!input) return;
        const auto sample = input->updateSampled(active());
        if (sample.status == vortex::input::SDLInput::CaptureStatus::Failed && active()) {
            std::cerr << "Mouse capture: " << SDL_GetError() << '\n';
            change(Mode::setup);
            warning = "MOUSE CAPTURE FAILED";
        }
        if (!active() || !input->ready()) {
            pending = {};
            keyboardTurn = 0;
            return;
        }
        const auto down = [&](SDL_Scancode code) {
            return int(input->keyDown(code));
        };
        if (down(SDL_SCANCODE_R) && down(SDL_SCANCODE_G) && down(SDL_SCANCODE_K) && down(SDL_SCANCODE_O))
            codes = true;
        const bool alt = down(SDL_SCANCODE_LALT) || down(SDL_SCANCODE_RALT);
        const int turn = down(SDL_SCANCODE_LEFT) - down(SDL_SCANCODE_RIGHT);
        const bool run = down(cfg.keys[5]) || down(SDL_SCANCODE_LCTRL);
        pending.forward = (down(cfg.keys[0]) || down(SDL_SCANCODE_UP) ||
                           (SDL_GetMouseState(nullptr, nullptr) & SDL_BUTTON_RMASK)) -
                          (down(cfg.keys[1]) || down(SDL_SCANCODE_DOWN));
        pending.right = std::clamp(down(cfg.keys[3]) - down(cfg.keys[2]) - (alt ? turn : 0), -1, 1);
        pending.run = run;
        pending.uniformMovement = cfg.uniformMovement(options.original);
        pending.turn += sample.dx * .00048 * cfg.sensitivity * (cfg.invert ? 1 : -1);
        const auto button = input->takeButton();
        if (button.pressed && game->facingDoor()) pending.use = true;
        pending.fire |= !pending.use && (button.pressed || (game->state.player.automatic() &&
                                                            (button.held || down(SDL_SCANCODE_RETURN))));
        keyboardTurn = alt ? 0 : turn;
    }
    int keyboardTurn = 0, previousTurn = 0, turnAge = 0;
    double turnStep() {
        if (!keyboardTurn || previousTurn != keyboardTurn) turnAge = 0;
        previousTurn = keyboardTurn;
        if (!keyboardTurn) return 0;
        // The DOS left-key trace starts 2,4,4,8,8,8,8 then alternates
        // 16 and 8 angle units. Distribute this over the simulation ticks.
        constexpr int initial[] = {2, 4, 4, 8, 8, 8, 8};
        const int cycle = turnAge / cycleTicks;
        const double units = cycle < 7 ? initial[cycle] : 12.;
        if (cycle < 7) ++turnAge;
        return keyboardTurn * units * (2 * vortex::math::pi / 512) / cycleTicks;
    }
    void update(double dt) {
        if (branding) {
            if (!branding->advance(dt, audio)) beginOriginal();
            return;
        }
        if (movie) {
            if (firstFrame)
                firstFrame = false;
            else if (!movie->advance(dt))
                finishMovie();
            return;
        }
        if (!active() || (!options.benchmark && input && !input->focused())) return;
        const auto begin = SDL_GetTicksNS();
        const auto count = clock.take(dt, 1. / tickRate);
        phase = std::clamp(phase + dt * tickRate - double(count), 0., 1.);
        for (std::uint64_t t = 0; t < count && active(); ++t) {
            const bool had = game->state.player.parts == allParts;
            auto cmd = pending;
            cmd.turn += turnStep();
            if (options.benchmark) cmd.turn = .025;
            const int floor = game->state.number;
            game->tick(cmd);
            ++steps;
            pending.turn = 0;
            pending.use = false;
            pending.weapon = -1;
            if (!game->state.player.automatic()) pending.fire = false;
            for (std::size_t i = 0; i < game->sounds.size(); ++i) {
                const auto& name = game->sounds[i];
                if (int(i) == game->shotIndex)
                    audio.shot(name);
                else if (name != "VTECDONE")
                    audio.sound(name);
            }
            if (!game->state.player.health)
                sequence(Sequence::death);
            else if (game->state.won)
                sequence(Sequence::win);
            else if (!had && game->state.player.parts == allParts)
                sequence(Sequence::assembly);
            else if (game->state.number != floor) {
                pending = {};
                if (game->scoreOnArrival) {
                    page = 3;
                    audio.pause(true);
                }
            }
        }
        if (count) pending.fire = false;
        if (count) simNs += SDL_GetTicksNS() - begin;
        music();
    }
    void panel(float x, float y, float width, float height) {
        SDL_FRect r{x, y, width, height};
        SDL_SetRenderDrawColor(renderer(), 10, 12, 24, 255);
        SDL_RenderFillRect(renderer(), &r);
        SDL_SetRenderDrawColor(renderer(), 83, 91, 121, 255);
        SDL_RenderRect(renderer(), &r);
    }
    void setupBackground() {
        // The DOS mute switches leave DS:2701h/2703h (selected levels) intact.
        hud.setup(cfg.music ? cfg.music : mutedMusic, cfg.sfx ? cfg.sfx : mutedSound, cfg.music > 0,
                  cfg.sfx > 0);
    }
    void menus() {
        if (mode == Mode::main) {
            hud.image("MAINMENU.MNU");
            hud.highlight("MAINMENU.MNU", 257, 99 + 20 * difficulty, 57, 16);
            if (selected != 3)
                hud.highlight("MAINMENU.MNU", selected == 4 ? 221 : 5,
                              selected == 4 ? 178 : 40 + 25 * selected, 94, 16);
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
            if (selected == 0) hud.highlight("SETUP.MNU", 246, 3, 73, 20);
            if (selected == 1) hud.highlight("SETUP.MNU", 78, 3, 73, 20);
            if (selected == 2) hud.highlight("SETUP.MNU", 2, 3, 72, 20);
            if (selected == 4) hud.highlight("SETUP.MNU", 155, 3, 73, 20);
            if (selected == 6) hud.highlight("SETUP.MNU", 236, 180, 78, 16);
            hud.button("OPTIONS", 54, 128, 100, selected == 3);
            hud.button("MAIN MENU", 166, 128, 100, selected == 5);
        } else if (mode == Mode::slots) {
            setupBackground();
            if (action == Action::save) hud.highlight("SETUP.MNU", 78, 3, 73, 20);
            if (action == Action::load) hud.highlight("SETUP.MNU", 2, 3, 72, 20);
            if (action == Action::erase) hud.highlight("SETUP.MNU", 155, 3, 73, 20);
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
    void draw() {
        screen.clear();
        if (active() || (mode == Mode::game && !movie && (page == 2 || page == 4 || page == 5))) {
            // The desktop may constrain a requested window. Benchmark the
            // actual requested world surface, even on a smaller desktop.
            auto target = screen;
            if (options.benchmark) {
                target.w = cfg.width;
                target.h = cfg.height;
            }
            const double aspect = cfg.aspect == 0   ? 4. / 3
                                  : cfg.aspect == 2 ? 16. / 9
                                  : cfg.aspect == 3 ? 21. / 9
                                                    : std::max(4. / 3, double(target.w) / target.h);
            const auto dst = screen.fit(aspect);
            const auto source = target.fit(aspect);
            const SDL_FRect bounds{float(dst.x), float(dst.y), float(dst.w), float(dst.h)};
            if (options.benchmark) screen.panel = Screen{renderer(), dst.w, dst.h}.fit(4. / 3);
            if (options.benchmark) {
                screen.panel.x += dst.x;
                screen.panel.y += dst.y;
            }
            worldW = options.original ? 320 : source.w;
            worldH = options.original ? 200 : source.h;
            auto* world = scene.draw(*game, game->camera(cfg.smooth && !options.benchmark ? phase : 1.),
                                     worldW, worldH, cfg.fov, video::Backend(cfg.renderer));
            if (!world || world->w != worldW || world->h != worldH)
                throw std::runtime_error("Unexpected world texture size");
            check(SDL_RenderTexture(renderer(), world, nullptr, &bounds));
        }
        screen.ui();
        if (branding)
            branding->draw(renderer());
        else if (movie) {
            movie->draw();
            if (movie->paused()) hud.button("PAUSED", 112, 90, 96, true);
        } else if (mode == Mode::game)
            hud.draw(*game, page, cfg.scale / 100.);
        else
            menus();
        screen.reset();
    }
    void validateScenes() {
        for (int i = 1; i <= 32; ++i) {
            start(i, true);
            draw();
            const auto frame = video::readFrame(renderer());
            check(bool(frame));
            SDL_Color first{}, pixel{};
            check(SDL_ReadSurfacePixel(frame.get(), screen.w / 2, screen.h / 2, &first.r, &first.g, &first.b,
                                       &first.a));
            int varied = 0;
            for (int y = 1; y < 8; ++y)
                for (int x = 1; x < 8; ++x) {
                    check(SDL_ReadSurfacePixel(frame.get(), x * screen.w / 8, y * screen.h / 8, &pixel.r,
                                               &pixel.g, &pixel.b, &pixel.a));
                    varied += first.r != pixel.r || first.g != pixel.g || first.b != pixel.b;
                }
            if (varied < 5) throw std::runtime_error("Blank frame at " + std::to_string(i));
            std::cout << "Rendered " << i << " " << game->level().name << " varied " << varied << "/49\n";
            check(SDL_RenderPresent(renderer()));
        }
    }

public:
    Session(const Options& o, const Data& assets, const std::vector<Level>& maps, video::Display& d)
        : options(o), cfg(options.settings), data(assets), levels(maps), display(d), screen{d.renderer()},
          art(data), audio(data), hud(art, d.renderer()), scene(data, art, d.renderer()) {
        if (!audio.ready()) std::cerr << "Audio unavailable: " << SDL_GetError() << '\n';
        audio.volume(cfg.music * .1f, cfg.sfx * .1f);
        configureInput();
        if (!o.film.empty())
            sequence(Sequence::single, o.film);
        else if (!o.music.empty()) {
            change(Mode::music);
            check(audio.music(o.music));
        } else if (o.level || o.benchmark || o.scenes || (o.headless && !o.frames && !o.skip))
            start(o.level ? o.level : 1, true);
        else if (o.skip)
            menu();
        else
            branding = std::make_unique<Branding>(data, art);
    }
    ~Session() {
        if (hidCursor) SDL_ShowCursor();
    }
    void run(const FrameObserver& observer) {
        if (options.scenes) {
            validateScenes();
            return;
        }
        const bool bench = options.benchmark;
        const int limit = options.frames                             ? options.frames
                          : bench                                    ? 300
                          : options.headless && options.film.empty() ? 1
                                                                     : 0;
        std::uint64_t previous = SDL_GetTicksNS(), startTime = previous;
        int count = 0;
        BenchmarkTarget target(renderer(), options.offscreen, cfg.width, cfg.height);
        BenchmarkStats stats;
        if (bench) stats.timings.reserve(limit);
        if (bench) {
            int vsync = 0;
            SDL_GetRenderVSync(renderer(), &vsync);
            std::cout << "Frame cap " << (options.limited && !options.headless ? cfg.limit : 0) << " VSync "
                      << vsync << "\n";
            for (int i = 0; i < 15; ++i) {
                draw();
                check(target.finish());
            }
            std::cout << "Verified world texture " << worldW << "x" << worldH << ", SDL output " << screen.w
                      << "x" << screen.h << "\n";
            previous = startTime = SDL_GetTicksNS();
        }
        while (!quit) {
            const auto begin = SDL_GetTicksNS();
            poll();
            if (quit) break;
            update(options.headless ? 1. / 60. : std::min(.2, double(begin - previous) / 1e9));
            previous = begin;
            if (quit) break;
            const auto renderStart = bench ? SDL_GetTicksNS() : 0;
            draw();
            const auto renderEnd = bench ? SDL_GetTicksNS() : 0;
            ++count;
            if (observer) observer(count, renderer());
            if (!options.capture.empty() && (count == limit || (!limit && count == 1)))
                capture(renderer(), options.capture);
            check(target.finish());
            const auto presentEnd = bench ? SDL_GetTicksNS() : 0;
            if ((!bench || options.limited) && !options.headless && cfg.limit) {
                const auto budget = 1000000000ull / unsigned(cfg.limit);
                const auto used = SDL_GetTicksNS() - begin;
                if (budget > used) SDL_DelayPrecise(budget - used);
            }
            if (bench) stats.record(begin, renderStart, renderEnd, presentEnd);
            if (limit && count >= limit) break;
        }
        const double seconds = double(SDL_GetTicksNS() - startTime) / 1e9;
        if (bench) stats.report(seconds, scene.device(), worldW, worldH, cfg.fov, steps, simNs);
        std::cout << "Art cache: " << art.loaded() << " resources\n";
        options.persist();
    }
};
}
int play(const Options& o, const FrameObserver& observer) {
    if (o.headless) {
        SDL_SetHint(SDL_HINT_VIDEO_DRIVER, "dummy");
        SDL_SetHint(SDL_HINT_AUDIO_DRIVER, "dummy");
    }
    check(SDL_Init(SDL_INIT_VIDEO | SDL_INIT_EVENTS));
    const Data data(o.data);
    const auto levels = loadLevels(data);
    video::Display display;
    open(display, o);
    Session session(o, data, levels, display);
    session.run(observer);
    return 0;
}
}
