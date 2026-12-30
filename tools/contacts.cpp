#include "assets/flc.h"
#include <SDL3/SDL.h>
#include <filesystem>
#include <iostream>
#include <memory>
#include <stdexcept>

// Diagnostic, never used for playback. Emit a summary plus one sheet per
// source movie. The adjacent 4:3 previews sample both endpoints inclusively.
int main(int argc, char** argv) try {
    if (argc != 3) throw std::runtime_error("tr_contacts DATA OUTPUT");
    namespace fs = std::filesystem;
    const auto source = fs::canonical(fs::u8path(argv[1]));
    const auto output = fs::weakly_canonical(fs::absolute(fs::u8path(argv[2])));
    for (auto path = output;; path = path.parent_path()) {
        if (fs::exists(path) && fs::equivalent(path, source))
            throw std::runtime_error("Choose a folder outside the game installation");
        if (path == path.root_path()) break;
    }
    tr::Data data(source);
    const auto files = data.names("FLC");
    if (files.size() != 27) throw std::runtime_error("Expected the complete set of 27 movies");
    fs::create_directories(output);
    if (!fs::is_empty(output)) throw std::runtime_error("Choose an empty output folder");
    constexpr int w = 128, h = 96, n = 12;
    std::vector<std::uint32_t> summary(w * 5 * h * files.size());
    auto write = [&](const std::string& name, auto& pixels, int width, int height) {
        std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)> s(
            SDL_CreateSurfaceFrom(width, height, SDL_PIXELFORMAT_RGBA8888, pixels.data(), 4 * width),
            SDL_DestroySurface);
        if (!s || !SDL_SavePNG(s.get(), (output / (name + ".png")).u8string().c_str()))
            throw std::runtime_error(SDL_GetError());
    };
    int row = 0;
    for (const auto& name : files) {
        tr::Film film(data.get(name));
        std::vector<std::uint32_t> sheet(w * 4 * h * 3);
        auto palette = film.palette;
        auto first = palette;
        tr::Bytes firstPlane;
        int changes = 0, repeat = 0;
        auto sample = [&](auto& pixels, int cols, int tile) {
            for (int y = 0; y < h; ++y)
                for (int x = 0; x < w; ++x)
                    pixels[((tile / cols) * h + y) * w * cols + tile % cols * w + x] =
                        film.palette[film.pixels[(y * 200 / h) * 320 + x * 320 / w]];
        };
        while (film.next()) {
            const int frame = film.current() - 1;
            if (!frame) {
                firstPlane = film.pixels;
                first = film.palette;
            } else if (palette != film.palette)
                ++changes;
            palette = film.palette;
            for (int i = 0; i < n; ++i)
                if (i * (film.frames() - 1) / (n - 1) == frame) sample(sheet, 4, i);
            for (int i = 0; i < 5; ++i)
                if (i * (film.frames() - 1) / 4 == frame) sample(summary, 5, row * 5 + i);
        }
        for (int i = 0; i < 64000; ++i)
            repeat += first[firstPlane[i]] == palette[film.pixels[i]];
        if (!film.ring() || film.pixels != firstPlane || film.palette != first)
            throw std::runtime_error("Bad ring: " + name);
        write(name, sheet, w * 4, h * 3);
        std::cout << ++row << " " << name << " " << film.frames() << " " << film.delay() << " " << changes
                  << " " << repeat << "\n";
    }
    write("all", summary, w * 5, h * row);
} catch (const std::exception& e) {
    std::cerr << e.what() << "\n";
    return 1;
}
