#include "ui/hud_view.h"
#include "render/indexed_texture.h"

#include <algorithm>
#include <utility>
#include <vector>

namespace tr {
using hud::checked;
using hud::drawTexture;
Hud::View::View(Art& source, SDL_Renderer* output) : art(source), renderer(output), fonts(source) {
    if (!renderer) throw std::invalid_argument("HUD needs a renderer");
    // 170A..1737 writes colour 4 on alternate VGA pixels. Upload
    // once and leave the intervening pixels transparent.
    std::vector<std::uint32_t> flash(320 * 200);
    for (int y = 0; y < 200; ++y)
        for (int x = 1 - (y & 1); x < 320; x += 2)
            flash[y * 320 + x] = art.palette()[4];
    checked(vortex::presentation::upload(damageFlash, renderer, 320, 200, flash));
    checked(SDL_SetTextureBlendMode(damageFlash.get(), SDL_BLENDMODE_BLEND));
    // The DOS display routine clears all 320 bytes of scanline 199.
    checked(vortex::presentation::upload(lastRow, renderer, 320, 1,
                                         std::vector<std::uint32_t>(320, art.palette()[0])));
}

// Art holds immutable source images at stable addresses. The renderer is
// fixed for this view. The optional key is part of texture identity.
SDL_Texture* Hud::View::texture(const Image& picture, const Palette& colors, bool masked, bool pressed) {
    auto& handle = textures[&picture][pressed ? 2 : int(masked)];
    if (!handle) {
        Palette selected;
        if (pressed) {
            // In MAINMENU the blue ramp 160..169 becomes orange 240..249.
            // The text changes from index 19 to 110 on the same frame.
            selected = colors;
            std::copy_n(colors.begin() + 240, 10, selected.begin() + 160);
            selected[19] = colors[110];
        }
        std::vector<std::uint32_t> pixels;
        FrameTexture next;
        uploadIndexed(next, renderer, picture.pixels, pressed ? selected : colors, pixels, picture.width,
                      picture.height, masked ? 0 : -1);
        checked(SDL_SetTextureBlendMode(next.get(), masked ? SDL_BLENDMODE_BLEND : SDL_BLENDMODE_NONE));
        handle = std::move(next);
    }
    return handle.get();
}

void Hud::View::picture(const std::string& name, float x, float y, int frame, bool transparent, float scale) {
    const auto& source = art.get(name, frame);
    drawTexture(renderer, texture(source, art.palette(name), transparent), x, y, scale);
}

void Hud::View::overlay(const std::string& name, int frame, int dx, int dy) {
    const auto& source = art.get(name, frame);
    picture(name, float(source.x + dx), float(source.y + dy), frame, true);
}

void Hud::View::write(std::string_view value, float x, float y, std::uint32_t color, bool small, float scale,
                      bool shadow) {
    const auto line = fonts.run(value, small);
    const auto draw = [&](std::uint32_t tint, float left, float top) {
        checked(line.visit(left, top, scale, small ? 6.f : 8.f, [&](const Letter& letter, float u, float v) {
            auto* glyph = texture(*letter.image, fonts.mask, true);
            if (!SDL_SetTextureColorMod(glyph, Uint8(tint >> 24), Uint8(tint >> 16), Uint8(tint >> 8)) ||
                !SDL_SetTextureAlphaMod(glyph, Uint8(tint)))
                return false;
            drawTexture(renderer, glyph, u, v, scale);
            return true;
        }));
    };
    if (small && shadow) draw(0x000000ffu, x - scale, y + scale);
    draw(color, x, y);
}

void Hud::image(const std::string& name, int x, int y, int frame, bool transparent) {
    view->picture(name, float(x), float(y), frame, transparent);
}

void Hud::label(const std::string& value, int center, int y, std::uint32_t color, bool small) {
    const auto width = view->fonts.run(value, small).width();
    const int left = center - width / 2;
    view->write(value, float(left), float(y), color, small);
}

void Hud::setup(int music, int sound, bool musicOn, bool soundOn) {
    // DS:3B6C. Ten detail steps, lighting, both planes and the keyboard
    // are the active controls in the original full-detail profile.
    image("SETUP.MNU");
    auto check = [&](int x, int y) {
        highlight("SETUP.MNU", x, y, 6, 5);
    };
    check(12, 61);
    check(12, 86);
    check(240, 61);
    if (musicOn) check(13, 159);
    if (soundOn) check(13, 169);
    for (int i = 0; i < 10; ++i) {
        check(107 + 12 * i, 44);
        if (i < music) check(86 + 12 * i, 179);
        if (i < sound) check(86 + 12 * i, 190);
    }
}

void Hud::files(bool scroll) {
    image("LOADSAVE.MNU", 0, 0, 0, true);
    if (scroll) {
        // Eight native saves fit in the 19 DOS rows. The thumb occupies
        // the entire track when a list fits.
        view->fill(281, 51, 8, 109, 169);
        view->fill(281, 51, 8, 1, 160);
        view->fill(288, 51, 1, 108, 160);
        view->fill(282, 52, 6, 107, 165);
    }
}

void Hud::fileRow(int index, const std::string& title, const std::string& level, const std::string& score,
                  bool selected) {
    const auto& colors = view->art.palette("LOADSAVE.MNU");
    const auto ink = colors[selected ? 15 : 19];
    const int top = 39 + 7 * index;
    if (selected) view->fill(25, top, 251, 7, 249);
    if (title.empty()) {
        label("<< NEW FILE >>", 155, top + 1, ink);
        return;
    }
    const bool small = view->fonts.run(title, false).width() > 154;
    view->write(title, 26, top + 1, ink, small, 1, false);
    label(level, 206, top + 1, ink);
    view->write(score, 276 - view->fonts.run(score, false).width(), top + 1, ink);
}

void Hud::prompt(bool callsign, const std::string& draft, bool cursor) {
    const int x = callsign ? 130 : 50, y = callsign ? 120 : 50;
    const int width = callsign ? 152 : 192;
    const auto ink = view->art.palette("SETUP.MNU")[16];
    view->box(x, y, width, 24);
    text(callsign ? "ENTER YOUR CALLSIGN (NAME)" : "ENTER A DESCRIPTION FOR THIS FILE", x + 3, y + 4, ink);
    const auto advance = view->fonts.run(draft, false).width();
    const bool small = advance > width - 10;
    view->write(draft, x + 3, y + 14, ink, small, 1, false);
    if (cursor) {
        const int pen = view->fonts.run(draft, small).width();
        view->fill(x + 3 + pen, y + 14, 4, 6, 107 ^ 16);
    }
}

void Hud::galleryBackground() {
    // Reuse the save list's steel surround without its scrollbar and footer.
    const std::string file = "LOADSAVE.MNU";
    const auto& base = view->art.get(file);
    auto* texture = view->texture(base, view->art.palette(file), false);
    auto strip = [&](float x, float width, float left, float span) {
        const SDL_FRect src{x, 0, width, 181}, dst{left, 0, span, 181};
        checked(SDL_RenderTexture(view->renderer, texture, &src, &dst));
    };
    strip(0, 23, 0, 23);
    strip(23, 256, 23, 274);
    strip(292, 28, 297, 23);
}

void Hud::button(const std::string& value, int x, int y, int width, bool selected) {
    // Stretch just the blank part of NEW GAME. Keep both steel end caps.
    const std::string menu = "MAINMENU.MNU";
    const auto& palette = view->art.palette(menu);
    auto* texture = view->texture(view->art.get(menu), palette, false, selected);
    const auto slice = [&](float source, float count, float left, float span) {
        const SDL_FRect src{source, 38, count, 20}, dst{left, float(y), span, 20};
        checked(SDL_RenderTexture(view->renderer, texture, &src, &dst));
    };
    slice(3, 3, float(x), 3);
    const int side = std::min(17, (width - 8) / 2);
    slice(6, 16, float(x + 3), float(side));
    slice(21, 2, float(x + 3 + side), float(width - 6 - 2 * side));
    slice(82, 16, float(x + width - 3 - side), float(side));
    slice(98, 3, float(x + width - 3), 3);
    label(value, x + width / 2, y + 7, palette[selected ? 110 : 19]);
}

void Hud::highlight(const std::string& name, int x, int y, int width, int height) {
    const auto& picture = view->art.get(name);
    if (x < 0 || y < 0 || width < 1 || height < 1 || x > picture.width - width || y > picture.height - height)
        throw std::invalid_argument("Button outside menu");
    const SDL_FRect area{float(x), float(y), float(width), float(height)};
    auto* texture = view->texture(picture, view->art.palette(name), false, true);
    checked(SDL_RenderTexture(view->renderer, texture, &area, &area));
}

void Hud::text(const std::string& value, int x, int y, std::uint32_t color) {
    view->write(value, float(x), float(y), color);
}

} // namespace tr
