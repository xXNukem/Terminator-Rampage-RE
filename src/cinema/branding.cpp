#include "cinema/branding.h"
#include "audio/audio.h"
#include "assets/flc.h"
#include "vortex_logo.h"

#include <vortex/core/graphics/indexed_palette.h>
#include <vortex/core/math/constants.h>
#include <algorithm>
#include <cmath>
#include <memory>
#include <stdexcept>
#include <string>
#include <string_view>

namespace tr {
namespace {
constexpr double tau = 2 * vortex::math::pi;
constexpr int dark = 9, mid = 26, red = 47, hot = 56, white = 63;
constexpr int width = 132, height = 110;
constexpr int cx = 160, cy = 78;
constexpr std::string_view signature = "xXNukem";
int clamp(int x, int high) {
    return std::clamp(x, 0, high);
}
std::string digits(int x) {
    return std::to_string(1000 + x % 1000).substr(1);
}
std::string_view type(std::string_view line, int count) {
    return line.substr(0, std::max(0, count));
}
// Preserve fine arcs at VGA resolution by accumulating ink coverage for
// each non-square pixel. Angle is a reveal mask, never a logo deformation.
Image logo() {
    using Surface = std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)>;
    Surface png(SDL_LoadPNG_IO(SDL_IOFromConstMem(vortexPng, sizeof vortexPng), true), SDL_DestroySurface);
    if (!png || png->w != png->h) throw std::runtime_error("Invalid Vortex artwork");
    Surface rgb(SDL_ConvertSurface(png.get(), SDL_PIXELFORMAT_RGB24), SDL_DestroySurface);
    if (!rgb) throw std::runtime_error(SDL_GetError());
    Image result{width, height, 0, 0, Bytes(width * height)};
    for (int y = 0; y < height; ++y)
        for (int x = 0; x < width; ++x) {
            unsigned light = 0;
            for (int v = y * rgb->h / height; v < (y + 1) * rgb->h / height; ++v) {
                const auto* row = static_cast<const Uint8*>(rgb->pixels) + v * rgb->pitch;
                for (int u = x * rgb->w / width; u < (x + 1) * rgb->w / width; ++u)
                    light += row[3 * u + 1];
            }
            if (light < 360) continue;
            const double a = std::atan2((x + .5) / width - .5, .5 - (y + .5) / height);
            const int angle = clamp(int((a < 0 ? a + tau : a) * 63 / tau), 62);
            result.pixels[y * width + x] =
                std::uint8_t(1 + angle * 4 + (light > 1700) + (light > 4000) + (light > 9000));
        }
    return result;
}
}

Branding::Branding(const Data& data, Art& art) : page(art), emblem(logo()) {
    // Lowercase codes in both DOS faces are duplicates of their capitals.
    // Keep the original x, X, N and stems. Cut a lower-case shoulder,
    // bowl and crossbar on the same six-pixel grid for the remaining name.
    for (int i = 0; i < 7; ++i) {
        auto& glyph = letters[i];
        glyph = art.glyph(signature[i]);
        if (glyph.width != 6 || glyph.height < 6) throw std::runtime_error("Invalid title glyph");
        const auto line = [&](int row, int bits) {
            for (int col = 0; col < 5; ++col)
                glyph.pixels[row * glyph.width + col] = (bits >> (4 - col)) & 1;
        };
        if (i == 3) {
            line(0, 0b00000);
            line(4, 0b10011);
            line(5, 0b01101);
        }
        if (i == 4) {
            line(0, 0b10000);
            line(1, 0b10000);
            line(2, 0b10010);
            line(3, 0b11100);
            line(4, 0b10010);
        }
        if (i == 5) {
            line(0, 0b00000);
            line(1, 0b01110);
            line(2, 0b10001);
            line(3, 0b11111);
            line(5, 0b01111);
        }
        if (i == 6) {
            line(0, 0b00000);
            line(1, 0b11010);
            line(4, 0b10101);
            line(5, 0b10101);
        }
    }
    // Limit the camera to the untreated approach, before the DOS text.
    Film film(data.get("NUKT800.FLC"));
    for (int i = 0; i <= 38; ++i) {
        if (!film.next()) throw std::runtime_error("Incomplete identification reel");
        if (i < 32) continue;
        ui::Plate::Map ramp{};
        for (int j = 0; j < 256; ++j) {
            const auto c = film.palette[j];
            const int r = c >> 24, g = (c >> 16) & 255, b = (c >> 8) & 255;
            ramp[j] = std::uint8_t(r > g + 70 ? 58 : clamp(((r * 3 + g * 5 + b * 2) / 10 - 15) / 4, 54));
        }
        auto& cel = skull[i - 32];
        cel = {320, 200, 0, 0, film.pixels};
        for (auto& ink : cel.pixels)
            ink = ramp[ink];
    }
}
const char* Branding::cue(int sequence, int frame) {
    struct Cue {
        int frame;
        const char* file;
    };
    static constexpr Cue scan[] = {{1, "HELMET1"}, {10, "BEEP"},  {16, "BEEP"},   {22, "BEEP2"},
                                   {28, "TARGET"}, {40, "BEEP2"}, {53, "HELMET2"}};
    static constexpr Cue power[] = {{1, "LIGHTS"},  {14, "BEEP"},  {20, "BEEP"},   {26, "BEEP2"},
                                    {31, "TARGET"}, {45, "BEEP2"}, {53, "HELMET2"}};
    const auto& list = sequence ? power : scan;
    for (const auto& item : list)
        if (item.frame == frame) return item.file;
    return nullptr;
}
bool Branding::skip(Audio& audio) {
    audio.stopSound();
    elapsed = 0;
    last = -1;
    return ++part < 2;
}
bool Branding::advance(double seconds, Audio& audio) {
    elapsed += seconds;
    if (elapsed + 1e-8 >= duration) {
        const double carry = std::max(0., elapsed - duration);
        if (!skip(audio)) return false;
        elapsed = carry;
    }
    const int next = clamp(int((elapsed * 1000 + 1e-6) / periodMs), frames - 1);
    while (last < next)
        if (const auto* sound = cue(part, ++last)) audio.sound(sound);
    return true;
}
void Branding::draw(SDL_Renderer* renderer) {
    render(renderer, part, std::max(0, last));
}
void Branding::mark(int x, int y, int w, int h, int size, int color) {
    auto& p = page.pen;
    for (int i : {-1, 1})
        for (int j : {-1, 1}) {
            p.line(x + i * w, y + j * h, x + i * (w - size), y + j * h, color);
            p.line(x + i * w, y + j * h, x + i * w, y + j * (h - size), color);
        }
}
void Branding::scope(int x, int y, int r, int color) {
    auto& p = page.pen;
    const int h = 5 * r / 6;
    mark(x, y, r, h, 4, color);
    for (int d : {-1, 1}) {
        p.line(x + d * (r + 4), y, x + d * 4, y, color);
        p.line(x, y + d * (h + 3), x, y + d * 4, color);
    }
    p.dot(x, y, white);
}
void Branding::waves(int x, int y, int w, int t) {
    auto& p = page.pen;
    p.stroke({x, y}, {x + w, y}, mid, 2);
    int prior = y;
    for (int i = 0; i < w; ++i) {
        const int step = (i + t * 3) % 37;
        constexpr int pulse[] = {0, 1, 1, 0, 0, -1, -3, 4, 10, 5, -4, -7, -1, 1, 0, 0, 1, 2, 2, 1};
        const int v = y - (step < 20 ? pulse[step] : 0);
        if (i) p.line(x + i - 1, prior, x + i, v, step > 5 && step < 12 ? hot : red);
        prior = v;
    }
}

void Branding::identify(int f) {
    auto& p = page.pen;
    const int scan = clamp((f - 1) * 11, 200);
    const int left = clamp((f - 9) * 7, 76);
    const int eye = 120 - left;
    // The FLC evolves behind the scan. The field then traverses to park the
    // left eye under the optical tracker and make room for the ID readout.
    const int right = 320 - 2 * left;
    if (scan) {
        const auto& cel = skull[clamp((f - 1) / 2, 6)];
        ui::Plate::Map lines{};
        for (int i = 0; i < 64; ++i)
            lines[i] = std::uint8_t(i * 2 / 3);
        page.copy(cel, {left, 0, right, scan}, {0, 0, right, scan});
        for (int y = 1; y < scan; y += 2)
            page.copy(cel, {left, y, right, 1}, {0, y, right, 1}, -1, &lines);
        if (scan < 200) {
            p.fill(0, scan, right, 1, white);
            p.fill(0, scan + 1, right, 2, red);
        }
    }
    if (f < 20) {
        for (int x = 0; x < 320; x += 20)
            p.stroke({x, scan + 4}, {x, 199}, dark, 1);
        for (int y = scan + 14; y < 200; y += 16)
            p.stroke({0, y}, {319, y}, dark, 1);
    }
    p.fill(0, 0, 320, 13, 0);
    p.fill(0, 187, 320, 13, 0);
    p.fill(0, 12, 320, 1, mid);
    p.fill(0, 187, 320, 1, mid);
    page.text("OPTICAL LINK", 5, 3, hot, 1, true);
    page.text("CH 01", 141, 3, red, 1, true);
    page.text("TGT " + digits(70 + f), 275, 3, hot, 1, true);
    for (int i = 0; i < 37; ++i)
        p.fill(4 + i * 4, 191, 3, 5, i < clamp(f, 37) ? red : dark);
    page.text("SYS.  101     01/02", 237, 191, red, 1, true);
    if (f >= 5) {
        const int range = clamp(22 - f, 18);
        const int x = eye + range * 5, y = 114 - range * 3;
        mark(83 + 76 - left, 101, 77, 80, 10, hot);
        scope(x, y, 12 + range * 2, f >= 22 ? white : hot);
        if (f >= 22) {
            scope(193 - left, 114, 10, hot);
            p.line(eye + 12, 104, eye + 36, 80, hot);
            p.line(eye + 36, 80, 167, 80, hot);
            p.fill(164, 78, 4, 5, white);
        }
    }
    if (f < 18) return;
    const int a = f - 18;
    p.fill(168, 13, 152, 174, 0);
    p.fill(168, 13, 1, 174, mid);
    for (int i = 0; i < 17; ++i)
        p.fill(169, 17 + i * 10, i % 4 == 0 ? 6 : 2, 1, red);
    page.text(type("NEURAL SCAN", a * 2), 181, 26, red);
    page.text(a < 10 ? digits(a * 11) + "%" : "100%", 280, 26, hot);
    for (int i = 0; i < 31; ++i)
        p.fill(181 + 4 * i, 37, 3, 4, i < a * 3 ? red : dark);
    if (a >= 5) waves(181, 56, 123, f);
    if (a < 9) return;
    p.fill(174, 74, 141, 13, hot);
    page.center("A SOURCE PORT BY", 245, 77, 0);
    int x = 176;
    for (int i = 0; i < 7 && i < a - 9; ++i) {
        const int size = signature[i] >= 'a' ? 3 : 4;
        const int y = 123 - 6 * size;
        const int ink = (a == 10 + i || a == 20 + i) ? white : hot;
        const auto& glyph = letters[i];
        ui::Plate::Map colors{};
        for (int pass : {1, 0}) {
            colors[1] = std::uint8_t(pass ? mid : ink);
            page.copy(glyph, {0, 0, 6, 6}, {x + pass, y + 2 * pass, 6 * size, 6 * size}, 0, &colors);
        }
        x += 6 * size;
    }
    if (a >= 17) {
        p.fill(179, 135, 130, 1, red);
        page.text(type("IDENTITY VERIFIED", 2 * (a - 17)), 182, 143, hot);
        page.text("ID  0" + digits(930), 182, 162, red, 1, true);
        if ((f / 4) % 2) page.text("LOCK", 282, 162, white, 1, true);
    }
}

void Branding::engine(int f) {
    auto& p = page.pen;
    // Vector sweep, sector by sector. The final mark is the supplied PNG.
    const int reach = clamp((f - 2) * 3, 67);
    for (int x = 0; x < 320; x += 16)
        p.stroke({x, 14}, {x, 141}, dark, 1);
    for (int y = 18; y < 140; y += 12)
        p.stroke({0, y}, {319, y}, dark, 1);
    for (int i = 0; i < 72; ++i) {
        const auto a = i * tau / 72;
        const auto point = [&](int r) {
            return vortex::PixelPoint{cx + int(std::lround(r * std::sin(a))),
                                      cy - int(std::lround(r * std::cos(a) * 5 / 6))};
        };
        const int r = 71 + clamp(15 - f, 15);
        p.stroke(point(r), point(r + (i % 6 ? 2 : 6)), i <= reach * 72 / 63 ? red : mid);
    }
    if (f > 2) {
        ui::Plate::Map ink{};
        for (int i = 1; i <= 252; ++i) {
            const int age = reach - (i - 1) / 4;
            if (age >= 0)
                ink[i] = std::uint8_t(age < 3 ? white : std::array<int, 4>{31, 45, 51, 60}[(i - 1) % 4]);
        }
        page.copy(emblem, {0, 0, width, height}, {cx - width / 2, cy - height / 2, width, height}, 0, &ink);
        if (reach < 63) {
            const auto a = reach * tau / 63;
            p.line(cx, cy, cx + int(70 * std::sin(a)), cy - int(58 * std::cos(a)), hot);
        }
    }
    const int slide = clamp(40 - f * 3, 40);
    mark(cx, cy, 81 + slide, 61, 8, hot);
    for (int x : {4, 253}) {
        const bool right = x > 160;
        const int origin = right ? x + slide : x - slide;
        p.fill(origin, 29, 63, 11, mid);
        page.center(right ? "SYNC BUS" : "VECTOR", origin + 32, 31, white);
        for (int i = 0; i < 6; ++i) {
            const int y = 46 + i * 6;
            p.fill(origin, y, 63, 3, 0);
            const int level = clamp((f * 4 - i * 5) + (right ? i : 0), 57);
            p.fill(origin, y, level, 3, i == f % 6 ? hot : mid);
            p.fill(origin + level + 1, y, 2, 3, red);
        }
        waves(origin, 99, 62, f + (right ? 4 : 0));
        page.text(right ? "SYS. 02" : "LINK 01", origin, 118, hot, 1, true);
        page.text(f < 26 ? digits(f * 4) + "%" : "100%", origin + 46, 118, red, 1, true);
    }
    p.fill(0, 0, 320, 12, 0);
    p.fill(0, 11, 320, 1, mid);
    page.text("CYBERDYNE SYSTEMS", 5, 3, hot, 1, true);
    page.text("02/02", 295, 3, red, 1, true);
    if (f >= 24) page.center("ONLINE", 160, 3, white, 1, true);
    if (f < 16) return;
    const int span = clamp((f - 16) * 20, 160);
    p.fill(cx - span, 145, 2 * span, 1, red);
    p.fill(cx - span, 194, 2 * span, 1, red);
    if (f >= 21) {
        page.center("POWERED BY", 160, 150, hot);
        for (int x : {50, 205})
            for (int i = 0; i < 11; ++i)
                p.fill(x + i * 6, 151, 4, 4, (i + f) % 11 == 0 ? hot : mid);
    }
    if (f < 26) return;
    constexpr std::string_view title = "VORTEX ENGINE";
    const auto shown = type(title, (f - 25) * 2);
    const int x = 160 - page.font.run(title, false).width() * 3 / 2;
    page.text(shown, x + 1, 167, mid, 3);
    page.text(shown, x, 165, f == 32 ? white : hot, 3);
    if (f >= 33 && f < 46) {
        const int index = f - 33;
        const int pen = x + page.font.run(title.substr(0, index), false).width() * 3;
        page.text(title.substr(index, 1), pen, 165, white, 3);
    }
}
void Branding::render(SDL_Renderer* out, int which, int f) {
    page.pen.fill(0, 0, 320, 200, 0);
    if (which)
        engine(f);
    else
        identify(f);
    // Five palette steps to black, with the original 6-bit channel expansion.
    const int gain = std::min({(f + 1) * 2, 5, 59 - f});
    palette = vortex::palette::generate(vortex::ChannelEncoding::upperSixBits,
                                        [&](unsigned index, unsigned channel) {
                                            const int i = std::min(63, int(index));
                                            const int level = channel == 0   ? std::min(63, i * 4 / 3)
                                                              : channel == 1 ? std::max(0, i - 46) * 3
                                                                             : std::max(0, i - 49) * 3;
                                            return level * gain / 5;
                                        });
    page.draw(out, palette);
}
}
