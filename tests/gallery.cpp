#include "cinema/gallery.h"
#include "audio.h"
#include "game.h"
#include "hud.h"
#include "options.h"
#include <SDL3/SDL.h>
#if defined(TR_GPU) && defined(__APPLE__)
#include <vortex/gpu/presenter.h>
#endif
#include <chrono>
#include <iostream>
#include <fstream>
#include <set>
#include <stdexcept>

namespace tr {
namespace {
namespace fs = std::filesystem;
namespace v = vortex::presentation;
void expect(bool pass, const std::string& reason) {
    if (!pass) throw std::runtime_error(reason);
}

void checkIntroMusic(const Data& data, Audio& audio, Hud& hud, SDL_Renderer* out) {
    Movie movie(data, audio, hud, out, Sequence::intro);
    // Pause just the audio device. A track change resets the source clock.
    const auto freeze = [&] {
        const auto limit = SDL_GetTicks() + 3000;
        while (audio.musicTicks() < 5 && SDL_GetTicks() < limit)
            SDL_Delay(4);
        audio.pause(true);
        expect(audio.musicTicks() >= 5, "Music playback during logos");
        return audio.musicTicks();
    };
    const auto logo = freeze();
    for (int i = 0; i < 558; ++i)
        expect(movie.advance(1. / 60), "Logo duration");
    expect(movie.file() == "LOGO2" && audio.musicTicks() == logo, "Early INTRO");
    expect(movie.advance(1. / 60) && movie.file() == "LOGO2" && !audio.musicTicks(),
           "Expected INTRO before the title card");
    audio.pause(false);
    const auto intro = freeze();
    for (int i = 559; i < 579; ++i)
        expect(movie.advance(1. / 60), "Logo transition");
    expect(movie.file() == "INTXT01.IMG" && audio.musicTicks() == intro, "INTRO restarted");
    audio.pause(false);
    audio.music("");
}

void testFilms(const Data& data) {
    v::Display display;
#if defined(TR_GPU) && defined(__APPLE__)
    if (std::getenv("TR_GALLERY_METAL")) {
        expect(display.open(
                   {"Cinematic verification", 320, 200, 0},
                   [](SDL_Window* w) { return vortex::gpu::createPresenter(w, SDL_GPU_SHADERFORMAT_MSL); }),
               SDL_GetError());
        std::cout << "SDL renderer " << SDL_GetRendererName(display.renderer()) << " / Metal presenter\n";
    } else
#endif
        expect(display.openSurface(320, 200), "Surface");
    auto* out = display.renderer();
    Art art(data);
    Hud hud(art, out);
    Audio audio(data);
    checkIntroMusic(data, audio, hud, out);
    Gallery gallery;
    gallery.key(SDL_SCANCODE_END);
    gallery.begin(Gallery::Action::all, audio);
    std::set<std::string> files;
    int total = 0;
    do {
        const auto name = gallery.filename();
        expect(files.insert(name).second, "Playlist repeats " + name);
        Movie movie(data, audio, hud, out, gallery.sequence(), name);
        Film reference(data.get(name + ".FLC"));
        int n = 0;
        while (reference.next()) {
            ++n;
            expect(movie.frame() == n && movie.file() == name, "Playback timing " + name);
            if (n == 1 || n == reference.frames() / 2 || n == reference.frames()) {
                movie.pause(true);
                expect(movie.advance(15) && movie.frame() == n && movie.paused(), "Pause " + name);
                movie.pause(false);
            }
            movie.draw();
            const auto view = v::readFrame(out);
            expect(view && view->w == 320 && view->h == 200, "Movie render size");
            // Compare every pixel, including all delta frames and changed palettes.
            auto rgba = std::vector<Uint32>(64000);
            expect(SDL_ConvertPixels(320, 200, view->format, view->pixels, view->pitch,
                                     SDL_PIXELFORMAT_RGBA8888, rgba.data(), 1280),
                   "Readback");
            for (int i = 0; i < 64000; ++i)
                if (rgba[i] != reference.palette[reference.pixels[i]])
                    throw std::runtime_error("Movie pixel mismatch " + name + " frame " + std::to_string(n));
            expect(SDL_RenderPresent(out), "Present");
            ++total;
            expect(movie.advance(reference.delay() * .001 + 1e-10) == (n < reference.frames()),
                   "Film boundary " + name);
        }
        expect(reference.ring() && !movie.advance(1), "Unexpected loop");
        std::cout << name << " " << n << " full frames verified\n";
    } while (gallery.advance(audio));
    expect(total == 1355 && files.size() == 27 && gallery.selection() == 26, "Play all / selection");
    for (int start : {0, 6, 7, 12}) {
        gallery.key(SDL_SCANCODE_HOME);
        for (int i = 0; i < start; ++i)
            gallery.key(SDL_SCANCODE_DOWN);
        gallery.begin(Gallery::Action::group, audio);
        Movie movie(data, audio, hud, out, gallery.sequence());
        std::set<std::string> parts;
        std::vector<std::string> order;
        // First visible VGA retrace of each film, relative to METDEATH in W5.
        constexpr int arrivals[] = {0, 852, 998, 1079, 1575, 1614, 1922, 2141, 3042};
        constexpr int control[] = {0, 853, 999, 1080, 1577, 1616, 1923, 2143, 3043};
        int ticks = 0;
        unsigned hash = 2166136261u;
        int previous = 0, decoded = 0;
        std::ofstream dump;
        const auto* path = std::getenv("TR_DOS_FRAMES");
        if (path) fs::create_directories(path);
        do {
            if (parts.insert(movie.file()).second) {
                if (start == 12) {
                    expect(order.size() < std::size(arrivals) &&
                               std::abs(ticks - arrivals[order.size()]) <= 2 &&
                               std::abs(ticks - control[order.size()]) <= 2,
                           "Victory cut drift " + movie.file());
                    std::cout << movie.file() << " retrace " << ticks << " DOS " << arrivals[order.size()]
                              << "\n";
                }
                order.push_back(movie.file());
                previous = 0;
                if (path && start && movie.frame()) {
                    dump = std::ofstream(fs::path(path) / (movie.file() + ".rgb"), std::ios::binary);
                    expect(bool(dump), "Cannot write comparison frame");
                }
            }
            if (start && movie.frame() && previous != movie.frame()) {
                expect(movie.frame() == ++previous, "Skipped DOS frame");
                movie.draw();
                const auto view = v::readFrame(out);
                std::vector<Uint8> rgb(64000 * 3);
                expect(view && SDL_ConvertPixels(320, 200, view->format, view->pixels, view->pitch,
                                                 SDL_PIXELFORMAT_RGB24, rgb.data(), 960),
                       "Montage readback");
                for (auto byte : rgb)
                    hash = (hash ^ byte) * 16777619u;
                if (path) dump.write(reinterpret_cast<const char*>(rgb.data()), std::streamsize(rgb.size()));
                ++decoded;
            }
            if (++ticks > 12000) throw std::runtime_error("Loop in sequence");
        } while (movie.advance(1. / 70.086));
        // FNV-1a over concatenated RGB24 from the full-size W5, D10
        // and QUIET4 matches. No sampling of alternate pixels or rows.
        if (start == 6) expect(decoded == 38 && hash == 0x6b4bce2fu, "Assembly DOS pixels");
        if (start == 7) expect(decoded == 200 && hash == 0xacf58336u, "Death DOS pixels");
        if (start == 12) expect(decoded == 276 && hash == 0xfbacc468u, "Victory DOS pixels");
        if (start == 12)
            expect(order == std::vector<std::string>{"METDEATH", "RUNELEV", "SEQ", "GETCAR", "CTEST",
                                                     "TUNNEL", "CYBOR", "ENDFLC", "HANDWIN"},
                   "Victory order");
        expect(parts.size() == std::size_t(start == 0   ? 11
                                           : start == 6 ? 1
                                           : start == 7 ? 7
                                                        : 9),
               "Incomplete montage");
    }
}
void push(SDL_Event& e) {
    expect(SDL_PushEvent(&e), SDL_GetError());
}
void tap(SDL_Scancode code) {
    SDL_Event e{};
    e.key.scancode = code;
    e.type = SDL_EVENT_KEY_DOWN;
    e.key.down = true;
    push(e);
    e.type = SDL_EVENT_KEY_UP;
    e.key.down = false;
    push(e);
}
void type(const char* value) {
    SDL_Event e{};
    e.type = SDL_EVENT_TEXT_INPUT;
    e.text.text = value;
    push(e);
}
void click(float x, float y) {
    SDL_Event e{};
    e.type = SDL_EVENT_MOUSE_BUTTON_DOWN;
    e.button.button = SDL_BUTTON_LEFT;
    e.button.x = x + 120;
    e.button.y = y * 1.2f;
    push(e);
}
}
void testGallery(const Data& data, const char* dir) {
    struct Profile {
        fs::path home =
            fs::temp_directory_path() /
            ("tr-gallery-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
        ~Profile() {
            std::error_code ec;
            fs::remove(home / "slot-1.sav", ec);
            fs::remove(home, ec);
            SDL_Quit();
        }
    } profile;
    expect(fs::create_directory(profile.home), "Private profile");
    expect(SDL_Init(SDL_INIT_VIDEO), "SDL init");
    testFilms(data);
    Options options(0, nullptr, profile.home);
    options.data = fs::u8path(dir);
    options.skip = true;
    options.headless = true;
    options.frames = 181;
    options.settings.width = 560;
    options.settings.height = 240;
    std::map<std::string, std::vector<Uint32>> pages;
    play(options, [&](int frame, SDL_Renderer* out) {
        auto record = [&](const std::string& name) {
            const auto view = v::readFrame(out);
            expect(view && view->w == 560 && view->h == 240, "Wide gallery viewport");
            std::vector<Uint32> pixels(560 * 240);
            expect(SDL_ConvertPixels(560, 240, view->format, view->pixels, view->pitch,
                                     SDL_PIXELFORMAT_RGBA8888, pixels.data(), 560 * 4),
                   "Screen readback");
            for (int y = 0; y < 240; ++y)
                for (int x = 0; x < 120; ++x)
                    expect(pixels[y * 560 + x] == 255 && pixels[y * 560 + 559 - x] == 255, "Pillarbox");
            if (pages.count(name))
                expect(pages[name] == pixels, "Return mismatch " + name);
            else {
                for (const auto& [prior, image] : pages)
                    expect(image != pixels, "Did not leave " + prior + " for " + name);
                pages.emplace(name, pixels);
                if (auto* path = std::getenv("TR_GALLERY_DIR"))
                    expect(SDL_SavePNG(view.get(), (fs::u8path(path) / (name + ".png")).u8string().c_str()),
                           "Capture");
            }
        };
        switch (frame) {
        case 1:
            record("menu");
            click(50, 185);
            break;
        case 2:
            record("extras");
            click(150, 90);
            break;
        case 3:
            record("intro");
            click(40, 25);
            break;
        case 4:
            record("additional");
            click(70, 71);
            break;
        case 5:
            record("away");
            click(200, 100);
            break;
        case 6:
            record("playing");
            tap(SDL_SCANCODE_SPACE);
            break;
        case 7:
            record("paused");
            break;
        case 19:
            record("paused");
            tap(SDL_SCANCODE_SPACE);
            break;
        case 40:
            record("resumed");
            tap(SDL_SCANCODE_ESCAPE);
            break;
        case 41:
            record("away");
            tap(SDL_SCANCODE_A);
            break;
        case 42:
            record("logo");
            tap(SDL_SCANCODE_ESCAPE);
            break;
        case 43:
            record("away");
            tap(SDL_SCANCODE_LEFT);
            break;
        case 44:
            record("endings");
            tap(SDL_SCANCODE_S);
            break;
        case 45:
            record("win");
            break;
        case 52:
            tap(SDL_SCANCODE_ESCAPE);
            break;
        case 53:
            record("endings");
            tap(SDL_SCANCODE_END);
            tap(SDL_SCANCODE_RETURN);
            break;
        case 54:
            record("bomb");
            break;
        case 139:
            record("last");
            tap(SDL_SCANCODE_ESCAPE);
            break;
        case 140:
            record("extras");
            tap(SDL_SCANCODE_ESCAPE);
            break;
        case 141:
            record("returned");
            expect(fs::is_empty(profile.home), "Extras wrote a slot");
            tap(SDL_SCANCODE_F2);
            type("kyle");
            tap(SDL_SCANCODE_RETURN);
            break;
        case 142:
            record("named");
            tap(SDL_SCANCODE_N);
            break;
        case 145:
            tap(SDL_SCANCODE_ESCAPE);
            tap(SDL_SCANCODE_S);
            tap(SDL_SCANCODE_F2);
            type("first mission");
            break;
        case 146:
            record("description");
            tap(SDL_SCANCODE_RETURN);
            break;
        case 147:
            record("slot");
            tap(SDL_SCANCODE_RETURN);
            break;
        }
    });
    auto levels = loadLevels(data);
    Game restored(levels);
    load(restored, profile.home / "slot-1.sav");
    expect(restored.state.callsign == "KYLE" && restored.state.description == "FIRST MISSION",
           "Name and description");
}
}
