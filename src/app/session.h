#pragma once
#include "app/entry.h"
#include "app/options.h"
#include "app/screen.h"
#include "app/controls.h"
#include "audio/audio.h"
#include "cinema/branding.h"
#include "cinema/gallery.h"
#include "cinema/movie.h"
#include "render/scene.h"
#include "ui/hud.h"
#include "ui/settings_menu.h"
#include <vortex/core/frame_sequence.h>
#include <vortex/platform/sdl_presentation.h>
#include <array>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace tr {
namespace video = vortex::presentation;
enum class Mode { main, extras, gallery, game, setup, settings, slots, confirm, dead, score, music };
enum class Action { load, save, erase, quit, overwrite, leave };

// A session borrows the installation and display. Destroy all renderer-local
// resources before closing the display, and the audio streams before SDL_Quit.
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
    Controls controls;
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
    bool quit = false, diagnostic = false;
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

    void change(Mode next);
    void start(int level, bool direct = false);
    void menu();
    void back();
    void enter();
    void confirm(Action op);
    void slots(Action op);
    void execute(bool confirmed = false);
    std::filesystem::path file(int index) const;

    void sequence(Sequence type, const std::string& name = {});
    void galleryAction(Gallery::Action next);
    void beginOriginal();
    void interruptBranding();
    void finishMovie();
    void music();

    void poll();
    void key(SDL_Scancode k, SDL_Keymod mod);
    void gameKey(SDL_Scancode k, SDL_Keymod mod);
    void pageKey(SDL_Scancode k);
    void menuKey(SDL_Scancode k);
    void click(float px, float py);
    void toggleVolume(bool musicRow);
    void settings(ui::SettingsMenu::Command command);
    void update(double dt);

    void panel(float x, float y, float width, float height);
    void setupBackground();
    void menus();
    void draw();
    void validateScenes();

public:
    Session(const Options&, const Data&, const std::vector<Level>&, video::Display&);
    ~Session();
    Session(const Session&) = delete;
    Session& operator=(const Session&) = delete;
    void run(const FrameObserver&);
};
} // namespace tr
