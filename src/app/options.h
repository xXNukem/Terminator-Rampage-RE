#pragma once
#include <SDL3/SDL.h>
#include "ui/settings.h"
#include <functional>
#include <filesystem>
#include <string>

namespace tr {
struct Options {
    Settings settings;
    std::filesystem::path home, data, capture;
    std::string film, music, voice;
    int level = 0, frames = 0;
    bool headless = false, inspect = false, assets = false, levels = false, scenes = false, skip = false,
         benchmark = false, limited = false, offscreen = false;
    bool highDpi = false, help = false, original = false, browse = false;
    Options(int argc, char** argv, std::filesystem::path profile = {});
    void persist() const;
    void locate();
};
// Observe a completed frame before presentation. The renderer is borrowed.
using FrameObserver = std::function<void(int, SDL_Renderer*)>;
int play(const Options&, const FrameObserver& observer = {});
}
