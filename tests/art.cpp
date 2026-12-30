#include "assets/art.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <stdexcept>
#include <string>

namespace tr {
namespace {
void check(bool valid, const std::string& message) {
    if (!valid) throw std::runtime_error("art: " + message);
}

void reject(const std::string& name, const Bytes& bad) {
    try {
        Art::decode(name, bad);
    } catch (const std::exception&) {
        return;
    }
    throw std::runtime_error("art: accepted damaged " + name);
}

// Stable regression marker over decoded indices, including transparent pixels.
std::uint32_t marker(const Image& image) {
    std::uint32_t value = 2166136261u;
    for (auto index : image.pixels)
        value = (value ^ index) * 16777619u;
    return value;
}
} // namespace

void testArt(const Data& data) {
    Art art(data);
    const auto& base = art.palette();
    check(base[0] == 0x000000ff && base[1] == 0x0000aaff && base[4] == 0xaa0000ff && base[15] == 0xffffffff,
          "BITENG RGB channel order");
    const auto& file = data.get("BITENG.COL");
    for (unsigned i = 0; i < 768; ++i) {
        const unsigned dac = file.at(8 + i) >> 2;
        check(((base[i / 3] >> (24 - 8 * (i % 3))) & 255) == (dac * 255 + 31) / 63, "BITENG DAC conversion");
    }
    check(art.palette("INTXT01.IMG") != base, "embedded palette");
    check(art.palette("MAINMENU.MNU")[17] == 0xc2d2e3ffu, "VGA channel rounding");
    check(&art.palette("MUZBERTA.CFA") == &base, "global palette");
    check(&art.get("muzberta.cfa") == &art.get("MUZBERTA.CFA"), "case-folded cache");

    struct Group {
        const char* extension;
        std::size_t files;
        int frames;
        std::size_t pixels;
        std::uint64_t markers;
    };
    constexpr Group groups[] = {
        {"IMG", 759, 855, 3664495, 1856767341944ull}, {"SET", 91, 360, 1474560, 769625425690ull},
        {"CFA", 75, 750, 8331758, 1620848116662ull},  {"DFA", 43, 530, 3544672, 1148431085615ull},
        {"CIF", 1, 9, 576, 20433249334ull},           {"MNU", 5, 5, 320000, 15774929734ull},
        {"DAT", 1, 95, 3619, 206171921714ull},
    };
    for (const auto& group : groups) {
        const auto names = data.names(group.extension);
        check(names.size() == group.files, group.extension);
        int frames = 0;
        std::size_t pixels = 0;
        std::uint64_t markers = 0;
        for (const auto& name : names) {
            const auto count = art.frames(name);
            check(count > 0, name);
            frames += count;
            for (int i = 0; i < count; ++i) {
                const auto& image = art.get(name, i);
                check(image.width > 0 && image.height > 0 &&
                          image.pixels.size() == std::size_t(image.width) * image.height,
                      name);
                pixels += image.pixels.size();
                markers += marker(image);
            }
        }
        check(frames == group.frames && pixels == group.pixels && markers == group.markers,
              std::string("decoded ") + group.extension);
    }

    const auto& gun = art.get("MUZBERTA.CFA");
    check(gun.x == 101 && gun.y == 94 && gun.width == 138 && gun.height == 106, "CFA placement");
    check(marker(gun) == 1490197081u && marker(art.get("MUZBERTA.CFA", 1)) == 3558290654u,
          "rest vs muzzle flash");
    const auto& spark = art.get("SPARK02.DFA", 1);
    check(spark.pixels.at(1) == 0x74 && spark.pixels.at(21) == 0x22 &&
              art.get("SPARK02.DFA").pixels.at(1) == 0,
          "DFA patches");
    check(art.glyph('A').width == 6 && art.smallGlyph('A').width == 4, "font advances");
    check(std::count(art.smallGlyph('A').pixels.begin(), art.smallGlyph('A').pixels.end(), 1) == 12,
          "small font bit order");
    check(&art.glyph('\n') == &art.glyph('?'), "fallback character");
    check(art.loaded() == 976, "graphic resource count");

    for (const auto* name :
         {"T8001.CFA", "SKIMMER.CFA", "BORG01.DFA", "SPARK02.DFA", "MAINMENU.MNU", "INTXT01.IMG", "GYM03.IMG",
          "WHL01.SET", "PART8X8.CIF", "FONT.DAT", "SMTXT.IMG", "TSD01L14.IMG", "TT02L25.IMG"}) {
        auto bytes = data.get(name);
        bytes.pop_back();
        reject(name, bytes);
        bytes.resize(1);
        reject(name, bytes);
        reject(name, {});
    }
    auto bytes = data.get("SPARK02.DFA");
    bytes[34] = 80; // First delta outside the 8x10 image.
    reject("SPARK02.DFA", bytes);
    bytes = data.get("T8001.CFA");
    bytes[14] = bytes[12];
    bytes[15] = bytes[13];
    reject("T8001.CFA", bytes);
    for (const auto* name : {"TT02L25.IMG", "CREDIT.IMG", "TARGET.IMG"}) {
        bytes = data.get(name);
        bytes.resize(4096);
        reject(name, bytes);
    }
    bytes = data.get("CREDIT.IMG");
    bytes[12] = 1;
    reject("CREDIT.IMG", bytes);
    bytes = data.get("MAINMENU.MNU");
    bytes.back() = 255;
    reject("MAINMENU.MNU", bytes);
    std::cout << "Art: 976 resources including palette, both fonts and 1280 CFA/DFA frames\n";
}
} // namespace tr
