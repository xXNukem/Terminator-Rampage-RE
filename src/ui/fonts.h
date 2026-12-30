#pragma once

#include "assets/art.h"
#include <vortex/core/graphics/indexed_text.h>
#include <array>
#include <cstddef>
#include <string_view>

namespace tr {
struct Letter : vortex::GlyphMetrics {
    const Image* image = nullptr;
};

struct Fonts {
    std::array<std::array<const Image*, 95>, 2> glyphs{};
    Palette mask{};
    explicit Fonts(Art& art) {
        mask[1] = 0xffffffffu;
        for (int i = 0; i < 95; ++i) {
            glyphs[0][i] = &art.glyph(char(i + ' '));
            glyphs[1][i] = &art.smallGlyph(char(i + ' '));
        }
    }
    auto run(std::string_view text, bool small) const {
        return vortex::GlyphRun(text, [this, small](std::string_view line, std::size_t offset) {
            const char ch = line[offset];
            const auto* image = glyphs[small][((ch >= ' ' && ch <= '~') ? ch : '?') - ' '];
            const auto kind = ch == '\n'  ? vortex::GlyphKind::line
                              : ch == ' ' ? vortex::GlyphKind::gap
                                          : vortex::GlyphKind::glyph;
            return Letter{{image->width, 1, kind}, image};
        });
    }
};

}
