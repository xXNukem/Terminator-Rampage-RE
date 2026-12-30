#include "movie.h"
#include "audio.h"
#include <vortex/core/frame_sequence.h>
#include <vortex/core/graphics/indexed_material.h>
#include <vortex/core/graphics/indexed_palette.h>
#include <vortex/platform/sdl_texture.h>
#include <algorithm>
#include <stdexcept>

namespace tr {
namespace {
// VGA mode 13h. A8B4h waits for retrace at three points per DAC update.
constexpr double retrace = 1. / 70.086;
constexpr double paletteStep = 3 * retrace;
constexpr double biosTick = 65536. / 1193182.;
constexpr double logoPause = 120 * retrace;
// Zero-based frame callbacks read from the DOS sequence tables. 221Ah
// consumes only one matching entry. RUNELEV's second frame-1 cue cannot fire.
struct Cue {
    const char* clip;
    int frame;
    const char* sound;
};
constexpr Cue cues[] = {
    {"DESERT", 53, "THUNDER"},    {"DESERT", 57, "THUNDER"},    {"DESERT", 63, "THUNDER"},
    {"DESERT", 95, "TERMX"},      {"HAND", 1, "SPARK1"},        {"MORPH", 23, "SPARK2"},
    {"PCDEATH", 1, "AK47"},       {"PCDEATH", 3, "CSM2T800"},   {"PCDEATH", 7, "AK47"},
    {"PCDEATH", 10, "AK47"},      {"NUKE1", 1, "EXP1"},         {"NUKE1", 33, "FLASHOLD"},
    {"NUKE2", 1, "EXP1"},         {"NUKTED", 1, "TED"},         {"NUKTED", 6, "FLAME1"},
    {"NUKTED", 8, "FLASHOLD"},    {"NUKT800", 1, "LASER2"},     {"NUKT800", 10, "LASER2"},
    {"NUKT800", 8, "LASER1"},     {"NUKT800", 15, "LASER1"},    {"NUKT800", 25, "LASER1"},
    {"NUKT800", 42, "BEEP"},      {"NUKT800", 46, "BEEP"},      {"NUKT800", 50, "BEEP"},
    {"NUKT800", 54, "BEEP"},      {"NUKT800", 58, "BEEP"},      {"NUKT800", 62, "BEEP2"},
    {"NUKT800", 64, "BEEP2"},     {"NUKT800", 66, "BEEP2"},     {"METDEATH", 0, "SPARK1"},
    {"METDEATH", 3, "VTEC"},      {"METDEATH", 7, "VTEC"},      {"METDEATH", 11, "VTEC"},
    {"METDEATH", 5, "EXP1"},      {"METDEATH", 16, "EXP1"},     {"METDEATH", 9, "SEEKERX"},
    {"METDEATH", 21, "SEEKERX"},  {"METDEATH", 14, "EXPLODE5"}, {"METDEATH", 54, "EXPLODE5"},
    {"METDEATH", 68, "EXPLODE5"}, {"METDEATH", 28, "SPARK2"},   {"METDEATH", 33, "EXPLODE3"},
    {"METDEATH", 46, "EXPLODE1"}, {"METDEATH", 58, "EXPLODE6"}, {"RUNELEV", 1, "SEEKERX"},
    {"SEQ", 0, "HELMET1"},        {"SEQ", 6, "HELMET2"},        {"GETCAR", 12, "LIGHTS"},
    {"GETCAR", 23, "START"},      {"GETCAR", 26, "DRIVE"},      {"CTEST", 0, "DRVFAST"},
    {"TUNNEL", 0, "DRVFAST"},     {"TUNNEL", 28, "EXPLODE3"},   {"CYBOR", 3, "EXPLODE5"},
    {"ENDFLC", 0, "FIRESOFT"},    {"HANDWIN", 0, "FIRELOUD"},   {"VTEC", 0, "VTECDONE"}};
}
Movie::Movie(const Data& d, Audio& a, Hud&, SDL_Renderer* r, Sequence s, std::string name)
    : data(d), audio(a), renderer(r), kind(s), pixels(64000) {
    switch (s) {
    case Sequence::intro:
        parts = {{"LOGO1", 2},
                 {"LOGO2", 3, 1, 8},
                 {"INTXT01.IMG", 6, 1, 3},
                 {"INTXT02.IMG", 3, 1},
                 {"DESERT"},
                 {"HAND", 0, 1},
                 {"INTXT06.IMG", 12, 2, 5},
                 {"INTXT07.IMG", 12, 2, 5},
                 {"INTXT08.IMG", 12, 1},
                 {"CHEYENNE"},
                 {"MORPH", 0, 1}};
        audio.music("LOGO");
        break;
    case Sequence::mission:
        parts = {{"INTXT03.IMG", 11, 2}, {"INTXT04.IMG", 11, 2}, {"INTXT05.IMG", 5, 1}};
        break;
    case Sequence::death:
        parts = {{"PCDEATH", 0, 1}, {"DEATHTX1.IMG", 2, 1}, {"NUKE1"},         {"NUKE2"},
                 {"NUKTED", 0, 1},  {"DEATHTX2.IMG", 2, 1}, {"NUKT800", 12, 1}};
        audio.music("INTRO");
        break;
    case Sequence::win:
        parts = {{"METDEATH"}, {"RUNELEV"}, {"SEQ"},       {"GETCAR"},       {"CTEST"},
                 {"TUNNEL"},   {"CYBOR"},   {"ENDFLC", 8}, {"HANDWIN", 0, 1}};
        // The DOS counter starts at 72E7h, before decoding and loading
        // the first palette. In the victory trace it already reads one
        // at the first displayed image (826). Keep that phase only once.
        elapsed = biosTick;
        audio.music("WIN");
        break;
    case Sequence::assembly:
        parts = {{"VTEC", 0, 1}};
        break;
    case Sequence::credits:
        parts = {{"CREDIT.IMG", 5}};
        break;
    case Sequence::single:
        name = upper(name);
        if (name.size() >= 4 && name.substr(name.size() - 4) == ".FLC") name.resize(name.size() - 4);
        if (!data.has(name + ".FLC")) throw std::runtime_error("Missing movie: " + name);
        parts = {{name}};
        break;
    }
    start();
}
void Movie::start() {
    uploaded = -1;
    lastBrightness = -1;
    brightness = 12;
    still.reset();
    const auto& file = parts[part].file;
    // Interrupting a logo skips the usual music transition in advance().
    // music() leaves an already playing INTRO at its current position.
    if (file == "INTXT01.IMG") audio.music("INTRO");
    if (file.find('.') == file.npos) {
        const auto mode = kind == Sequence::single ? Film::Playback::archive : Film::Playback::dos;
        film = std::make_unique<Film>(data.get(file + ".FLC"), mode);
        next();
    } else {
        film.reset();
        still.emplace(Art::decode(file, data.get(file)));
        if (!still->local || still->images.size() != 1 || still->images[0].width != 320 ||
            still->images[0].height != 200)
            throw std::runtime_error("Invalid title card: " + file);
        brightness = 0;
    }
}
void Movie::next() {
    const int frame = film->current();
    if (!film->next()) throw std::runtime_error("Unexpected film end");
    for (const auto& cue : cues)
        if (cue.frame == frame && parts[part].file == cue.clip) {
            audio.sound(cue.sound);
            break;
        }
}
bool Movie::interrupt() {
    if (part >= parts.size()) return false;
    if (kind == Sequence::assembly) audio.stopSound();
    if (kind == Sequence::intro && part < 2) {
        part = 2; // The logo routine returns to the separate introduction.
    } else if (kind == Sequence::win) {
        if (++part == parts.size()) return false;
    } else {
        return false;
    }
    elapsed = 0;
    start();
    return true;
}

void Movie::pause(bool value) {
    stopped = value;
    audio.pause(value);
}

bool Movie::advance(double seconds) {
    if (stopped) return true;
    if (part >= parts.size()) return false;
    elapsed += seconds;
    const auto& clip = parts[part];
    double duration = clip.hold * 18 * biosTick;
    if (film) {
        const double period =
            kind == Sequence::single ? film->delay() * .001 : std::max(1, film->delay() / 55) * biosTick;
        const vortex::TimedFrames timeline{unsigned(film->frames()), unsigned(period * 1000000), 1000000};
        const auto frame = timeline.sample(elapsed);
        // Preserve the last fully lit picture even when one delayed
        // present crosses the cut. Keep the time debt for the next update.
        const bool reachedEnd = film->current() == film->frames();
        while (unsigned(film->current()) <= frame.frame) {
            next();
            // The archival path presents every frame, even after a stall.
            // Retain elapsed time to catch up on subsequent presentations.
            if (kind == Sequence::single) return true;
        }
        if (!reachedEnd && film->current() == film->frames()) return true;
        // 7377h waits only between frames. The continuous victory
        // routine at 23DEh cuts immediately (DOS trace W5). The end-frame
        // check above preserves the final picture without adding a retrace
        // to the clock at each cut. Other groups keep the TR-002 timing.
        duration += timeline.duration();
        if (kind != Sequence::single) duration += (kind == Sequence::win ? 0. : retrace) - period;
    } else {
        // Every INTXT, DEATHTX and CREDIT image uses flag 20h at 6537h.
        // Leave three palette updates for the DOS page transition.
        duration += 15 * paletteStep;
        brightness = std::clamp(int(elapsed / paletteStep) - 2, 0, 12);
    }
    if (clip.fades && elapsed >= duration) {
        const auto step = std::min(5, 1 + int((elapsed - duration) / paletteStep));
        brightness = -step;
    }
    duration += clip.fades * 5 * paletteStep;
    if (kind == Sequence::intro && part == 1) {
        // The music driver reduces volume over 2000 ms while 78F2h waits.
        if (elapsed >= duration && !fadingMusic) {
            audio.fadeMusic();
            fadingMusic = true;
        }
        // 4872h starts INTRO after the 120-retrace wait. The VOC load
        // and five-step fade at 2268h happen while INTRO is playing.
        const double musicStart = duration + logoPause;
        if (elapsed >= musicStart && elapsed - seconds < musicStart) audio.music("INTRO");
        duration += logoPause + 5 * paletteStep;
    }
    // Blank intervals calibrated against the reference ZMBV capture.
    duration += clip.gap * retrace;
    if (elapsed < duration) return true;
    // 2499h stops VTECDONE explicitly after the assembly fade.
    if (kind == Sequence::assembly) audio.stopSound();
    if (++part == parts.size()) return false;
    elapsed -= duration;
    start();
    return true;
}

void Movie::draw() {
    const auto frame = film ? film->current() : 0;
    if (uploaded != frame || lastBrightness != brightness) {
        const auto& source = film ? film->palette : *still->local;
        const auto& indices = film ? film->pixels : still->images.front().pixels;
        // 6BC0h uses signed 8.8 increments. The final step writes the
        // destination directly, avoiding accumulated truncation.
        const auto palette = vortex::palette::generate(
            vortex::ChannelEncoding::upperSixBits, [&](unsigned index, unsigned channel) {
                const auto level = int((source[index] >> (26 - 8 * channel)) & 63);
                if (brightness == 12) return level;
                if (brightness == -5) return 0;
                const auto units = level * 256;
                if (brightness < 0) return (units + (units / 5) * brightness) / 256;
                return (units / 12) * brightness / 256;
            });
        vortex::IndexedMaterial{indices.data(), 320, 200, palette.data()}.write(pixels.data(), 320);
        if (!vortex::presentation::upload(texture, renderer, 320, 200, pixels))
            throw std::runtime_error(SDL_GetError());
        uploaded = frame;
        lastBrightness = brightness;
    }
    const SDL_FRect bounds{0, 0, 320, 200};
    if (!SDL_RenderTexture(renderer, texture.get(), nullptr, &bounds))
        throw std::runtime_error(SDL_GetError());
}
}
