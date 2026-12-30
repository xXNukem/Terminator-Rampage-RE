#include "gallery.h"
#include "audio.h"
#include "hud.h"
#include <vortex/core/graphics/indexed_material.h>
#include <vortex/platform/sdl_texture.h>
#include <stdexcept>

namespace tr {
namespace {
struct Clip {
    const char* file;
    const char* title;
    const char* music;
};
constexpr Clip clips[] = {{"LOGO1", "BETHESDA", "LOGO"},
                          {"LOGO2", "SOFTWORKS", "LOGO"},
                          {"DESERT", "GOBI DESERT", "INTRO"},
                          {"HAND", "THE HAND", "INTRO"},
                          {"CHEYENNE", "CHEYENNE", "INTRO"},
                          {"MORPH", "ARRIVAL", "INTRO"},
                          {"VTEC", "V-TEC ASSEMBLY", ""},
                          {"PCDEATH", "FALLEN", "INTRO"},
                          {"NUKE1", "DETONATION", "INTRO"},
                          {"NUKE2", "SHOCK WAVE", "INTRO"},
                          {"NUKTED", "INCINERATION", "INTRO"},
                          {"NUKT800", "THE MACHINES", "INTRO"},
                          {"METDEATH", "META-NODE", "WIN"},
                          {"RUNELEV", "THE ELEVATOR", "WIN"},
                          {"SEQ", "THE HELMET", "WIN"},
                          {"GETCAR", "THE GARAGE", "WIN"},
                          {"CTEST", "BREAKOUT", "WIN"},
                          {"TUNNEL", "THE TUNNEL", "WIN"},
                          {"CYBOR", "CYBERDYNE", "WIN"},
                          {"ENDFLC", "EPILOGUE", "WIN"},
                          {"HANDWIN", "AFTERMATH", "WIN"},
                          {"PAN_DOWN", "IN ORBIT", ""},
                          {"SKYNET", "SKYNET", ""},
                          {"AWAY", "LAUNCH", ""},
                          {"RENTRY", "RE-ENTRY", ""},
                          {"TIMEDIS", "DISPLACEMENT", ""},
                          {"BOMB", "COUNTDOWN", ""}};
static_assert(std::size(clips) == Gallery::count);
struct Category {
    const char* title;
    int first, end;
    Sequence sequence;
};
constexpr Category groups[] = {{"INTRODUCTION", 0, 6, Sequence::intro},
                               {"IN-GAME SEQUENCES", 6, 7, Sequence::assembly},
                               {"DEATH SEQUENCES", 7, 12, Sequence::death},
                               {"ENDINGS", 12, 21, Sequence::win},
                               {"ADDITIONAL FOOTAGE", 21, 27, Sequence::single}};
int section(int index) {
    for (int i = 0; i < int(std::size(groups)); ++i)
        if (index < groups[i].end) return i;
    throw std::logic_error("Invalid category");
}
constexpr std::uint32_t white = 0xe0e8ffff, ice = 0x789cffff, amber = 0xffac38ff;
}
void Gallery::category(int direction) {
    constexpr int n = int(std::size(groups));
    selected = groups[(section(selected) + n + direction) % n].first;
}
Gallery::Action Gallery::key(SDL_Scancode key) {
    switch (key) {
    case SDL_SCANCODE_ESCAPE:
        return Action::back;
    case SDL_SCANCODE_LEFT:
        category(-1);
        break;
    case SDL_SCANCODE_RIGHT:
        category(1);
        break;
    case SDL_SCANCODE_UP:
        selected = (selected + count - 1) % count;
        break;
    case SDL_SCANCODE_DOWN:
        selected = (selected + 1) % count;
        break;
    case SDL_SCANCODE_HOME:
        selected = 0;
        break;
    case SDL_SCANCODE_END:
        selected = count - 1;
        break;
    case SDL_SCANCODE_SPACE:
    case SDL_SCANCODE_RETURN:
        return Action::play;
    case SDL_SCANCODE_S:
        if (groups[section(selected)].sequence != Sequence::single) return Action::group;
        break;
    case SDL_SCANCODE_A:
        return Action::all;
    default:
        break;
    }
    return Action::none;
}
Gallery::Action Gallery::click(int x, int y) {
    const auto& group = groups[section(selected)];
    if (y >= 17 && y < 37) {
        if (x >= 23 && x < 62) category(-1);
        if (x >= 258 && x < 297) category(1);
    } else if (y >= 43 && y < 143 && x >= 135 && x < 295)
        return Action::play;
    else if (x >= 23 && x < 134 && y >= 42 && y < 42 + 12 * (group.end - group.first)) {
        const int row = group.first + (y - 42) / 12;
        if (selected == row) return Action::play;
        selected = row;
    } else if (y >= 161 && y < 181) {
        if (x >= 22 && (x < 82 || (x < 170 && group.sequence == Sequence::single))) return Action::play;
        if (x >= 84 && x < 170 && group.sequence != Sequence::single) return Action::group;
        if (x >= 172 && x < 242) return Action::all;
        if (x >= 244 && x < 298) return Action::back;
    }
    return Action::none;
}
void Gallery::draw(const Data& data, Hud& hud, SDL_Renderer* renderer) {
    const auto& group = groups[section(selected)];
    const auto& clip = clips[selected];
    const auto file = std::string(clip.file) + ".FLC";
    hud.galleryBackground();
    hud.label("EXTRAS   /   CINEMATICS", 160, 6, white);
    hud.button("<", 23, 17, 39);
    hud.button(group.title, 62, 17, 196, true);
    hud.button(">", 258, 17, 39);
    for (int i = group.first; i < group.end; ++i) {
        const int y = 44 + 12 * (i - group.first);
        hud.label(clips[i].title, 79, y, i == selected ? amber : ice);
    }
    // Thumbnails borrow original indexed frames. Decode once per visited movie.
    auto& thumbnail = thumbnails[selected];
    if (!thumbnail) {
        Film film(data.get(file));
        for (int i = 0; i <= film.frames() / 2; ++i)
            if (!film.next()) throw std::runtime_error("Missing thumbnail: " + file);
        std::vector<std::uint32_t> rgba(64000);
        vortex::IndexedMaterial{film.pixels.data(), 320, 200, film.palette.data()}.write(rgba.data(), 320);
        if (!vortex::presentation::upload(thumbnail, renderer, 320, 200, rgba))
            throw std::runtime_error(SDL_GetError());
    }
    const SDL_FRect preview{135, 43, 160, 100};
    if (!SDL_RenderTexture(renderer, thumbnail.get(), nullptr, &preview))
        throw std::runtime_error(SDL_GetError());
    hud.label(std::to_string(selected + 1) + " / 27", 79, 150, white, true);
    hud.label(file, 215, 150, white, true);
    if (group.sequence != Sequence::single) {
        hud.button("PLAY", 22, 161, 60, true);
        hud.button("SEQUENCE", 84, 161, 86);
    } else
        hud.button("PLAY CLIP", 22, 161, 148, true);
    hud.button("PLAY ALL", 172, 161, 70);
    hud.button("BACK", 244, 161, 54);
    const auto hint = group.sequence == Sequence::single ? "ENTER PLAY   A ALL   ESC BACK"
                                                         : "ENTER PLAY   S SEQUENCE   A ALL   ESC BACK";
    hud.label(hint, 160, 189, white, true);
}
void Gallery::music(Audio& audio) {
    audio.stopSound();
    audio.music(clips[current].music);
}
void Gallery::begin(Action action, Audio& audio) {
    playback = action;
    current = action == Action::all ? 0 : selected;
    audio.suspendMenuMusic();
    music(audio);
}
void Gallery::step(int direction, Audio& audio) {
    current = (current + count + direction) % count;
    if (playback != Action::all) playback = Action::play;
    music(audio);
}
bool Gallery::advance(Audio& audio) {
    if (playback != Action::all || current + 1 == count) return false;
    step(1, audio);
    return true;
}
Sequence Gallery::sequence() const {
    return playback == Action::group ? groups[section(current)].sequence : Sequence::single;
}
std::string Gallery::filename() const {
    return clips[current].file;
}
}
