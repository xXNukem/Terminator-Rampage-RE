#include "persistence/save.h"
#include "assets/art.h"
#include "assets/flc.h"
#include "simulation/game.h"
#include "app/options.h"
#include "visual.h"
#include <vortex/platform/sdl_presentation.h>

#include <chrono>
#include <filesystem>
#include <iostream>
#include <stdexcept>

namespace tr {
namespace {
namespace fs = std::filesystem;
struct Profile {
    fs::path directory =
        fs::temp_directory_path() /
        ("tr-session-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    Profile() {
        if (!fs::create_directory(directory)) throw std::runtime_error("Temporary profile");
    }
    ~Profile() {
        std::error_code ec;
        for (int i = 1; i <= 3; ++i)
            fs::remove(directory / ("slot-" + std::to_string(i) + ".sav"), ec);
        fs::remove(directory, ec);
        SDL_Quit();
    }
};
void tap(SDL_Scancode code) {
    SDL_Event e{};
    e.key.scancode = code;
    for (auto type : {SDL_EVENT_KEY_DOWN, SDL_EVENT_KEY_UP}) {
        e.type = type;
        e.key.down = type == SDL_EVENT_KEY_DOWN;
        if (!SDL_PushEvent(&e)) throw std::runtime_error(SDL_GetError());
    }
}
void clickMenu(float x, float y) {
    SDL_Event e{};
    e.type = SDL_EVENT_MOUSE_BUTTON_DOWN;
    e.button.button = SDL_BUTTON_LEFT;
    e.button.x = x;
    e.button.y = y * 1.2f;
    if (!SDL_PushEvent(&e)) throw std::runtime_error(SDL_GetError());
}
void wheel(float steps) {
    SDL_Event e{};
    e.type = SDL_EVENT_MOUSE_WHEEL;
    e.wheel.y = steps;
    if (!SDL_PushEvent(&e)) throw std::runtime_error(SDL_GetError());
}

void checkInterface(const Data& data, const char* directory) {
    Profile profile;
    Options options(0, nullptr);
    options.home = profile.directory;
    options.data = fs::u8path(directory);
    options.headless = true;
    options.skip = true;
    options.frames = 32;
    options.settings = Settings{};
    options.settings.width = 320;
    options.settings.height = 240;
    options.settings.renderer = 1;
    options.settings.sfx = 10;
    Art art(data);
    auto slot = profile.directory / "slot-1.sav";
    auto levels = loadLevels(data);
    Game restored(levels);
    std::uint32_t normal = 0, zoom = 0, pan = 0, setup = 0, saveMenu = 0;
    play(options, [&](int frame, SDL_Renderer* renderer) {
        auto surface = vortex::presentation::readFrame(renderer);
        if (!surface) throw std::runtime_error(SDL_GetError());
        const auto verify = [&](int x, int y, int index) {
            SDL_Color c{};
            if (!SDL_ReadSurfacePixel(surface.get(), x, (y * 6 + 3) / 5, &c.r, &c.g, &c.b, &c.a) ||
                art.palette("SETUP.MNU")[index] >> 8 != unsigned((c.r << 16) | (c.g << 8) | c.b))
                throw std::runtime_error("Menu state at frame " + std::to_string(frame));
        };
        auto hash = [&] {
            std::uint32_t sum = 2166136261u;
            const auto* p = static_cast<const std::uint8_t*>(surface->pixels);
            for (int i = 0; i < surface->pitch * surface->h; ++i)
                sum = (sum ^ p[i]) * 16777619u;
            return sum;
        };
        switch (frame) {
        case 1:
            tap(SDL_SCANCODE_N);
            break;
        case 2:
            tap(SDL_SCANCODE_TAB);
            break;
        case 3:
            normal = hash();
            wheel(1);
            break;
        case 4:
            zoom = hash();
            tap(SDL_SCANCODE_LEFT);
            break;
        case 5:
            pan = hash();
            tap(SDL_SCANCODE_HOME);
            break;
        case 6:
            if (zoom != hash() || normal == zoom || zoom == pan) throw std::runtime_error("Map keys");
            tap(SDL_SCANCODE_MINUS);
            break;
        case 7:
            if (normal != hash()) throw std::runtime_error("Map wheel return");
            tap(SDL_SCANCODE_TAB);
            tap(SDL_SCANCODE_ESCAPE);
            break;
        case 8:
            setup = hash();
            verify(13, 159, 240);
            clickMenu(88, 181);
            break;
        case 9:
            verify(86, 179, 240);
            verify(98, 179, 160);
            clickMenu(16, 161);
            break;
        case 10:
            verify(13, 159, 160);
            verify(86, 179, 240);
            clickMenu(16, 161);
            break;
        case 11:
            verify(13, 159, 240);
            verify(98, 179, 160);
            clickMenu(196, 181);
            break;
        case 12:
            verify(194, 179, 240);
            clickMenu(88, 192);
            break;
        case 13:
            verify(98, 190, 160);
            clickMenu(16, 171);
            break;
        case 14:
            verify(13, 169, 160);
            verify(86, 190, 240);
            clickMenu(16, 171);
            break;
        case 15:
            verify(13, 169, 240);
            verify(98, 190, 160);
            clickMenu(96, 10);
            break;
        case 16:
            if (hash() == setup) throw std::runtime_error("Save button");
            saveMenu = hash();
            verify(25, 39, 249);
            tap(SDL_SCANCODE_F2);
            break;
        case 17: {
            SDL_Event e{};
            e.type = SDL_EVENT_TEXT_INPUT;
            e.text.text = "test 42";
            if (!SDL_PushEvent(&e)) throw std::runtime_error(SDL_GetError());
            break;
        }
        case 18:
            verify(50, 50, 32);
            tap(SDL_SCANCODE_RETURN);
            break;
        case 19:
            if (hash() == saveMenu) throw std::runtime_error("Slot description");
            clickMenu(40, 42);
            break;
        case 20:
            load(restored, slot);
            if (restored.state.description != "TEST 42" || restored.state.ticks > 2 ||
                restored.state.player.raise != weapons[0].lift * cycleTicks - int(restored.state.ticks))
                throw std::runtime_error("Paused map, menu or opening weapon");
            tap(SDL_SCANCODE_ESCAPE);
            tap(SDL_SCANCODE_S);
            tap(SDL_SCANCODE_RETURN);
            break;
        case 21:
            tap(SDL_SCANCODE_N);
            break;
        case 22:
            verify(25, 39, 249);
            tap(SDL_SCANCODE_ESCAPE);
            tap(SDL_SCANCODE_ESCAPE);
            tap(SDL_SCANCODE_D);
            break;
        case 23:
            verify(25, 39, 249);
            tap(SDL_SCANCODE_RETURN);
            break;
        case 24:
            tap(SDL_SCANCODE_N);
            break;
        case 25:
            if (!fs::exists(slot)) throw std::runtime_error("Delete cancellation");
            tap(SDL_SCANCODE_RETURN);
            break;
        case 26:
            tap(SDL_SCANCODE_Y);
            break;
        case 27:
            if (fs::exists(slot)) throw std::runtime_error("Delete confirmation");
            tap(SDL_SCANCODE_ESCAPE);
            tap(SDL_SCANCODE_V);
            break;
        case 28:
            tap(SDL_SCANCODE_F1);
            break;
        case 29:
            verify(30, 20, 32);
            tap(SDL_SCANCODE_F1);
            tap(SDL_SCANCODE_ESCAPE);
            tap(SDL_SCANCODE_I);
            break;
        case 30:
            tap(SDL_SCANCODE_F1);
            break;
        case 31:
            verify(30, 20, 32);
            verify(201, 60, 32);
            tap(SDL_SCANCODE_ESCAPE);
            break;
        }
    });
    std::cout << "Map, options, volume, file prompts and V-TEC input verified\n";
}
void match(SDL_Renderer* renderer, const Bytes& pixels, const Palette& palette, const char* name,
           int threshold) {
    const auto frame = vortex::presentation::readFrame(renderer);
    if (!frame || frame->w != 320 || frame->h != 240) throw std::runtime_error("Invalid session surface");
    int same = 0, total = 0;
    for (int y = 2; y < 198; y += 5)
        for (int x = 1; x < 320; x += 4) {
            SDL_Color rgb{};
            if (!SDL_ReadSurfacePixel(frame.get(), x, (y * 6 + 3) / 5, &rgb.r, &rgb.g, &rgb.b, &rgb.a))
                throw std::runtime_error(SDL_GetError());
            const auto color = palette.at(pixels.at(y * 320 + x));
            if ((color >> 8) == unsigned((rgb.r << 16) | (rgb.g << 8) | rgb.b)) ++same;
            ++total;
        }
    std::cout << name << " " << same << "/" << total << " matching screen samples\n";
    if (same * 100 < total * threshold) throw std::runtime_error(std::string("Wrong page ") + name);
}
}
void testSession(const Data& data, const char* directory) {
    checkInterface(data, directory);
    Profile profile;
    const auto win = profile.directory / "slot-1.sav";
    const auto death = profile.directory / "slot-2.sav";
    // Capture the last ready-to-fire state through the normal save path.
    observeCampaign(data, [&](const Game& g) {
        const auto& p = g.state.player;
        if (g.state.number == 32 && p.weapon == 7 && p.power == 4 && !p.raise && p.cooldown <= 1 &&
            p.energy >= 200 && !g.state.won &&
            std::any_of(g.floor().actors.begin(), g.floor().actors.end(),
                        [](const auto& a) { return a.item == 18 && a.hp >= 0 && a.hp < 55; }))
            save(g, win);
    });
    const auto maps = loadLevels(data);
    Game branch(maps);
    load(branch, win);
    Input last;
    last.fire = true;
    branch.tick(last);
    if (!branch.state.won) throw std::runtime_error("Last shot did not win");
    load(branch, win);
    int wait = 0;
    while (branch.state.player.health > 0 && wait < 3600) {
        branch.tick({});
        ++wait;
    }
    if (branch.state.player.health > 0) throw std::runtime_error("Boss did not retaliate");
    load(branch, win);
    for (int i = 1; i < wait; ++i)
        branch.tick({});
    save(branch, death);
    Options options(0, nullptr);
    options.home = profile.directory;
    options.data = fs::u8path(directory);
    options.headless = true;
    options.skip = false;
    // Two 60-frame, 71 ms credit reels precede the unchanged DOS sequence.
    constexpr int originalStart = 512;
    constexpr int opening = 5600 + originalStart;
    options.frames = opening + 5650;
    options.settings = Settings{};
    options.settings.width = 320;
    options.settings.height = 240;
    options.settings.renderer = 1;
    Art art(data);
    bool reachedCredits = false;
    for (bool mouseFirst : {true,false}) {
        auto skip=options;
        skip.frames=3;
        play(skip,[&](int n,SDL_Renderer* renderer){
            if(n==3) {
                Film logo(data.get("LOGO1.FLC"));
                if(!logo.next())throw std::runtime_error("Missing DOS logo");
                match(renderer,logo.pixels,logo.palette,"Skipped credits",97);
            } else if((n==1)==mouseFirst) clickMenu(160,100);
            else tap(SDL_SCANCODE_SPACE);
        });
    }
    play(options, [&](int frame, SDL_Renderer* renderer) {
        auto first = [&](const char* name) {
            Film film(data.get(name));
            if (!film.next()) throw std::runtime_error("Missing movie");
            match(renderer, film.pixels, film.palette, name, 97);
        };
        auto page = [&](const char* name, int threshold) {
            auto palette = art.palette(name);
            const std::string file(name);
            if (file == "CREDIT.IMG" || file == "INTXT03.IMG") {
                // Cutscenes use replicated VGA DAC bits, in-game menus the
                // nearest 8-bit colour. Check the actual 8-bit result.
                for (auto& c : palette)
                    c = (c & 0xfcfcfc00u) | ((c >> 6) & 0x03030300u) | 255u;
            }
            auto pixels = art.get(name, 0).pixels;
            if (file == "LOADSAVE.MNU") {
                // In DOS, index zero preserves the menu below the file list.
                const auto& setup = art.get("SETUP.MNU").pixels;
                for (std::size_t i = 0; i < pixels.size(); ++i)
                    if (!pixels[i]) pixels[i] = setup[i];
            }
            match(renderer, pixels, palette, name, threshold);
        };
        if (frame == originalStart) first("LOGO1.FLC");
        switch (frame - opening) {
        case 0:
            // Accept the proposed callsign after the DOS intro.
            tap(SDL_SCANCODE_RETURN);
            break;
        case 1:
            page("MAINMENU.MNU", 92);
            tap(SDL_SCANCODE_L);
            break;
        case 2:
            page("LOADSAVE.MNU", 90);
            tap(SDL_SCANCODE_RETURN);
            tap(SDL_SCANCODE_RETURN);
            break;
        case 4: // Two 60 Hz presentations cover the first simulation step.
            first("METDEATH.FLC");
            break;
        case 3000:
            page("SCORE.MNU", 80);
            tap(SDL_SCANCODE_RETURN);
            break;
        case 3001:
            page("MAINMENU.MNU", 92);
            tap(SDL_SCANCODE_L);
            tap(SDL_SCANCODE_DOWN);
            tap(SDL_SCANCODE_RETURN);
            break;
        case 3003:
            first("PCDEATH.FLC");
            break;
        case 5300:
            page("DEATHTX2.IMG", 72);
            tap(SDL_SCANCODE_RETURN);
            break;
        case 5360:
            page("INTXT03.IMG", 95);
            tap(SDL_SCANCODE_RETURN);
            break;
        case 5361:
            tap(SDL_SCANCODE_ESCAPE);
            tap(SDL_SCANCODE_S);
            tap(SDL_SCANCODE_DOWN);
            tap(SDL_SCANCODE_RETURN);
            break;
        case 5362:
            tap(SDL_SCANCODE_ESCAPE);
            tap(SDL_SCANCODE_UP);
            tap(SDL_SCANCODE_RETURN);
            tap(SDL_SCANCODE_Y);
            break;
        case 5422:
            page("CREDIT.IMG", 95);
            reachedCredits = true;
            break;
        }
    });
    if (!reachedCredits) throw std::runtime_error("Missing credits");
    load(branch, profile.directory / "slot-3.sav");
    if (branch.state.number != 1 || branch.state.player.health != 100 || branch.state.player.parts ||
        branch.state.player.shots || branch.state.player.owned != 1 || branch.state.ticks > 5)
        throw std::runtime_error("Restart did not reset the campaign");

    // Isolated UI fixture, separate from the unmodified input-only campaign.
    // DOS arrival4 starts facing the east panel on floor one. Its score
    // screen must block updates until dismissed, then resume on floor two.
    Game approach(maps);
    approach.state.player.pose = {{12476. / 128., 7752. / 128.}, 0};
    approach.state.player.weapon = 1;
    approach.state.player.owned = 3;
    approach.state.player.invulnerable = true;
    save(approach, win);
    options.skip = true;
    options.frames = 20;
    play(options, [&](int frame, SDL_Renderer* out) {
        switch (frame) {
        case 1:
            tap(SDL_SCANCODE_L);
            tap(SDL_SCANCODE_RETURN);
            break;
        case 2:
            tap(SDL_SCANCODE_E);
            break;
        case 3:
        case 14:
            match(out, art.get("SCORE.MNU", 0).pixels, art.palette("SCORE.MNU"), "SCORE.MNU", 94);
            if (frame == 14) tap(SDL_SCANCODE_RETURN);
            break;
        case 15:
            tap(SDL_SCANCODE_D);
            break;
        case 16:
            tap(SDL_SCANCODE_ESCAPE);
            tap(SDL_SCANCODE_S);
            tap(SDL_SCANCODE_DOWN);
            tap(SDL_SCANCODE_RETURN);
            tap(SDL_SCANCODE_Y);
            break;
        }
    });
    load(branch, death);
    const auto& player = branch.state.player;
    if (branch.state.number != 2 || branch.state.ticks > 5 || player.weapon != 1 || player.owned != 3 ||
        player.pose.pos.x != 12476. / 128. || std::abs(player.pose.angle) < 3.14)
        throw std::runtime_error("Lift screen, direction or weapon state");
}
}
