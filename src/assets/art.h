#pragma once

#include "assets/data.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <vector>

namespace tr {
using Palette = std::array<std::uint32_t, 256>; // 0xRRGGBBFF

struct Image {
    int width = 0, height = 0;
    int x = 0, y = 0; // Original IMG/CFA/DFA offsets in the 320 x 200 coordinate space.
    Bytes pixels;     // Row-major indices. The consumer selects whether 0 is transparent.
};

// Single-threaded lazy decoder. Data must outlive Art. References are stable until destruction.
class Art {
public:
    explicit Art(const Data& data);
    const Image& get(std::string name, int frame = 0);
    int frames(std::string name);
    const Palette& palette() const { return base; }
    const Palette& palette(std::string name); // Local palette if present, otherwise BITENG.COL.
    const Image& glyph(char ascii);           // FONT.DAT, 0 background, 1 ink. Width includes advance.
    const Image& smallGlyph(char ascii);      // SMTXT.IMG, 4 x 6, same convention.
    std::size_t loaded() const { return cache.size() + 1; } // Includes BITENG.COL.

    struct Sequence {
        std::vector<Image> images;
        std::optional<Palette> local;
    };
    // Uncached inspection. Borrows bytes during the call. Malformed files throw.
    static Sequence decode(std::string name, const Bytes& bytes);

private:
    const Sequence& load(std::string name);
    const Data& data;
    Palette base{};
    std::map<std::string, Sequence> cache;
};
}
