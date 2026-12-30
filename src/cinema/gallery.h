#pragma once
#include "cinema/movie.h"
#include <array>
#include <SDL3/SDL_scancode.h>

namespace tr {
class Hud;
// Gallery state has no reference to a campaign, slot or progress flag.
class Gallery {
public:
    enum class Action { none, back, play, group, all, previous, next };
    static constexpr int count = 27;
    Action key(SDL_Scancode);
    Action click(int x, int y);
    void draw(const Data&, Hud&, SDL_Renderer*);
    void begin(Action action, Audio&);
    bool advance(Audio&);
    void step(int direction, Audio&);
    Sequence sequence() const;
    static std::string file(int index);
    std::string filename() const;
    int selection() const { return selected; }

private:
    int selected = 0, current = 0;
    Action playback = Action::none;
    std::array<vortex::presentation::FrameTexture, count> thumbnails;
    void category(int direction);
    void music(Audio&);
};
}
