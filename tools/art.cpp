#include "assets/art.h"

#include <charconv>
#include <cstdio>
#include <exception>
#include <filesystem>
#include <iostream>
#include <string_view>

#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#endif

int main(int argc, char** argv) {
    if (argc != 3 && argc != 4) {
        std::cerr << "usage: tr_art DATA-DIR RESOURCE [FRAME] > image.ppm\n";
        return 2;
    }
    int frame = 0;
    if (argc == 4) {
        const std::string_view text(argv[3]);
        const auto* end = text.data() + text.size();
        auto parsed = std::from_chars(text.data(), end, frame);
        if (parsed.ec != std::errc{} || parsed.ptr != end || frame < 0) {
            std::cerr << "Expected a zero-based frame number\n";
            return 2;
        }
    }
    try {
        const tr::Data data(std::filesystem::u8path(argv[1]));
        tr::Art art(data);
        const auto name = tr::upper(argv[2]);
        const auto& image = art.get(name, frame);
        auto palette = art.palette(name);
        if (name == "FONT.DAT" || name == "SMTXT.IMG") palette[1] = 0xffffffffu;
        std::cerr << name << " frame " << frame << " of " << art.frames(name) << " at (" << image.x << ", "
                  << image.y << ")\n";
#ifdef _WIN32
        if (_setmode(_fileno(stdout), _O_BINARY) < 0) return 1;
#endif
        std::cout << "P6\n" << image.width << ' ' << image.height << "\n255\n";
        for (const auto index : image.pixels) {
            const auto rgb = palette[index];
            for (const int shift : {24, 16, 8})
                std::cout.put(static_cast<char>((rgb >> shift) & 255));
        }
        return std::cout.flush() ? 0 : 1;
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
