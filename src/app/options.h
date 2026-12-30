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
    bool explicitData = false, actionBench = false, fixedBench = false;
    bool highDpi = false, help = false, original = false, browse = false;
    Options(int argc, char** argv, std::filesystem::path profile = {});
    void persist() const;
    using Picker = std::function<std::filesystem::path(const std::string&)>;
    bool locate(const Picker& picker = {}, std::filesystem::path base = {});
    static std::filesystem::path besideApp(std::filesystem::path base);
};
// Observe a completed frame before presentation. The renderer is borrowed.
using FrameObserver = std::function<void(int, SDL_Renderer*)>;
int play(const Options&, const FrameObserver& observer = {});
}
