#pragma once

#include "ui/plate.h"
#include <array>
#include <cstdint>

namespace tr {
class Audio;
class Branding {
public:
    static constexpr int frames = 60;
    static constexpr int periodMs = 71;
    static constexpr double duration = frames * periodMs / 1000.;
    Branding(const Data&, Art&);
    bool advance(double seconds, Audio&);
    bool skip(Audio&);
    void draw(SDL_Renderer*);
    void render(SDL_Renderer*, int sequence, int frame);
    static const char* cue(int sequence, int frame);

private:
    ui::Plate page;
    Palette palette{};
    std::array<Image, 7> skull, letters;
    Image emblem;
    int part = 0, last = -1;
    double elapsed = 0;
    void identify(int frame);
    void engine(int frame);
    void mark(int x, int y, int w, int h, int size, int color);
    void scope(int x, int y, int r, int color);
    void waves(int x, int y, int w, int t);
};
}
