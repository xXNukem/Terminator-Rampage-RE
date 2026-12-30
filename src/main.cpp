#include "app/options.h"
#include "assets/art.h"
#include "audio/audio.h"
#include "assets/flc.h"
#include "simulation/levels.h"
#include <SDL3/SDL_main.h>
#include <algorithm>
#include <iostream>
#include <map>
#include <stdexcept>

namespace tr {
namespace {
void inspect(const Data& data) {
    std::map<std::string, int> counts;
    for (const auto& name : data.names(""))
        ++counts[name.substr(name.find_last_of('.') + 1)];
    std::cout << "GLOBAL.BSA " << data.count() << " resources, GAME.MIF " << data.get("GAME.MIF").size()
              << " bytes\n";
    for (auto& row : counts)
        std::cout << row.first << " " << row.second << '\n';
    std::cout << "FLC " << data.names("FLC").size() << "\n";
}
void validate(const Data& data) {
    if (data.count() != 1119 || data.get("GLOBAL.BSA").size() != 8796434)
        throw std::runtime_error("Different BSA distribution");
    Art art(data);
    for (const auto* ext : {"IMG", "CFA", "DFA", "SET", "CIF", "MNU"}) {
        int count = 0;
        for (const auto& name : data.names(ext)) {
            const int frames = art.frames(name);
            for (int i = 0; i < frames; ++i) {
                const auto& img = art.get(name, i);
                if (img.width <= 0 || img.height <= 0 ||
                    img.pixels.size() != std::size_t(img.width) * img.height)
                    throw std::runtime_error("Bad image: " + name);
            }
            count += frames;
        }
        std::cout << ext << " " << data.names(ext).size() << " files, " << count << " images\n";
    }
    for (int c = 32; c <= 126; ++c)
        art.glyph(char(c));
    std::cout << "Decoded graphical resources " << art.loaded() << "\n";
    validateFilms(data);
    validateAudio(data);
}
}
int run(Options& o) {
    if (o.help) {
        std::cout
            << "TerminatorRampageRE [--data-dir DIR | --browse] [--level 1..32] [--skip-intro]\n"
               "--renderer auto|cpu|gpu --width W --height H --aspect auto|4:3|16:9|21:9|32:9 --fov N --original\n"
               "--windowed --fullscreen --hidpi --vsync --no-vsync --fps N --benchmark --benchmark-action\n"
               "--benchmark-action-fixed --benchmark-offscreen --benchmark-limited --frames "
               "N --capture NEW.png\n"
               "--inspect-data --validate-assets --validate-levels --validate-scenes --headless --play-flc "
               "NAME --play-music NAME --play-voc NAME\n";
        return 0;
    }
    if (!o.locate()) return 0;
    if (!o.voice.empty()) {
        const Data data(o.data);
        if (o.headless) SDL_SetHint(SDL_HINT_AUDIO_DRIVER, "dummy");
        Audio audio(data);
        if (!audio.ready()) throw std::runtime_error(SDL_GetError());
        if (!audio.sound(o.voice)) throw std::runtime_error("Cannot play " + o.voice);
        const auto start = SDL_GetTicks();
        while (audio.playing(o.voice)) {
            if (SDL_GetTicks() - start > 30000) throw std::runtime_error("VOC timeout");
            SDL_Delay(5);
        }
        // Allow already mixed samples to reach the output device.
        SDL_Delay(100);
        std::cout << o.voice << " completed\n";
        return 0;
    }
    if (o.assets || o.inspect || o.levels || (o.headless && !o.music.empty())) {
        const Data data(o.data);
        if (o.inspect) inspect(data);
        if (o.assets) validate(data);
        if (o.levels) {
            for (const auto& m : loadLevels(data)) {
                std::cout << m.number << " " << m.name << " " << m.info << " " << m.width << "x" << m.height
                          << " actors/props " << m.entities.size() << " start " << m.startX << "," << m.startY
                          << "\n";
            }
        }
        if (o.headless && !o.music.empty()) {
            const auto track = probeMusic(data, o.music);
            std::cout << o.music << " " << track.notes << " notes, peak " << track.peak << '\n';
            if (track.peak <= 0) return 1;
        }
        if (!o.scenes && !o.benchmark && o.film.empty() && !o.level) return 0;
    }
    return play(o);
}
}
int main(int argc, char** argv) {
    struct Context {
        ~Context() { SDL_Quit(); }
    } context;
    try {
        tr::Options options(argc, argv);
        return tr::run(options);
    } catch (const std::exception& e) {
        std::cerr << "Rampage: " << e.what() << '\n';
        if (argc == 1)
            SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "The Terminator: Rampage RE", e.what(), nullptr);
        return 1;
    }
}
