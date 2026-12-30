#pragma once

#include "ui/fonts.h"
#include <vortex/core/graphics/indexed_blit.h>
#include <vortex/core/graphics/indexed_material.h>
#include <vortex/core/graphics/pixel_canvas.h>
#include <vortex/platform/sdl_texture.h>
#include <SDL3/SDL.h>
#include <array>
#include <cstdint>
#include <stdexcept>
#include <string_view>
#include <vector>

namespace tr::ui {
// The same VGA page feeds the game and the offline review renderer.
class Plate {
    vortex::presentation::FrameTexture texture;
    std::vector<std::uint32_t> rgba;

public:
    using Rect = vortex::IndexedRect;
    using Map = std::array<std::uint8_t, 256>;
    Fonts font;
    Bytes indices;
    vortex::IndexedCanvas pen;

    explicit Plate(Art& art) : rgba(64000), font(art), indices(64000), pen({0, 0, 320, 200}, indices) {}
    Plate(const Plate&) = delete;
    Plate& operator=(const Plate&) = delete;

    void copy(const Image& source, Rect from, Rect to, int key = -1, const Map* map = nullptr) {
        vortex::IndexedTransform t;
        if (map) t.translation = map->data();
        if (!vortex::blitIndexed(source.pixels.data(), source.width, source.height, source.width, from,
                                 indices.data(), 320, 200, 320, to, key, t))
            throw std::runtime_error("Invalid menu artwork");
    }
    void text(std::string_view value, int x, int y, int ink, int scale = 1, bool small = false) {
        Map colors{};
        colors[1] = std::uint8_t(ink);
        font.run(value, small)
            .visit(float(x), float(y), float(scale), 8, [&](const Letter& glyph, float u, float v) {
                const auto& g = *glyph.image;
                copy(g, {0, 0, g.width, g.height}, {int(u), int(v), g.width * scale, g.height * scale}, 0,
                     &colors);
                return true;
            });
    }
    void center(std::string_view value, int x, int y, int ink, int scale = 1, bool small = false) {
        text(value, x - font.run(value, small).width() * scale / 2, y, ink, scale, small);
    }
    void draw(SDL_Renderer* renderer, const Palette& palette) {
        vortex::IndexedMaterial{indices.data(), 320, 200, palette.data()}.write(rgba.data(), 320);
        const SDL_FRect bounds{0, 0, 320, 200};
        if (!vortex::presentation::upload(texture, renderer, 320, 200, rgba) ||
            !SDL_RenderTexture(renderer, texture.get(), nullptr, &bounds))
            throw std::runtime_error(SDL_GetError());
    }
};
}
