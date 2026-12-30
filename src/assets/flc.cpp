#include "assets/flc.h"
#include <vortex/core/graphics/indexed_palette.h>
#include <algorithm>
#include <iostream>
#include <stdexcept>

namespace tr {
namespace {
void require(bool valid) {
    if (!valid) throw std::runtime_error("Invalid FLC stream");
}
struct Reader {
    const Bytes& b;
    std::size_t pos, end;
    int byte() {
        require(pos < end);
        return b[pos++];
    }
    int signedByte() {
        int c = byte();
        return c < 128 ? c : c - 256;
    }
    int word() {
        const int l = byte();
        return l + 256 * byte();
    }
    unsigned dword() {
        const unsigned l = word();
        return l + 65536u * word();
    }
    Reader chunk(int& kind) {
        const auto start = pos;
        const auto length = dword();
        require(length >= 6 && length <= end - start);
        kind = word();
        Reader payload{b, pos, start + length};
        pos = payload.end;
        return payload;
    }
};

void colors(Reader& r, Film& film) {
    int index = 0;
    for (int n = r.word(); n > 0; --n) {
        index += r.byte();
        int count = r.byte();
        if (!count) count = 256;
        require(index + count <= 256);
        // The DOS player sends the top six bits of COLOR_256 to the VGA DAC.
        vortex::palette::update(
            film.palette, index, count, vortex::ChannelEncoding::upperSixBits, [&](std::size_t) {
                return vortex::palette::Color{std::uint8_t(r.byte() >> 2), std::uint8_t(r.byte() >> 2),
                                              std::uint8_t(r.byte() >> 2)};
            });
        index += count;
    }
}
void brun(Reader& r, Bytes& pixels) {
    for (int y = 0; y < 200; ++y) {
        r.byte(); // Animator's count is unreliable. Width terminates a scanline.
        for (int x = 0; x < 320;) {
            const int size = r.signedByte();
            require(size != 0 && x + std::abs(size) <= 320);
            auto first = pixels.begin() + 320 * y + x;
            if (size > 0)
                std::fill_n(first, size, r.byte());
            else
                for (int i = 0; i < -size; ++i)
                    first[i] = r.byte();
            x += std::abs(size);
        }
    }
}
void delta(Reader& r, Bytes& pixels, Film::Playback playback) {
    int y = 0;
    for (int lines = r.word(); lines > 0; --lines, ++y) {
        int packets = r.word();
        while (packets >= 0x8000) {
            if (packets >= 0xc000)
                y += 65536 - packets;
            else {
                require(y < 200);
                pixels[320 * y + 319] = packets & 255;
            }
            require(y < 200);
            packets = r.word();
        }
        require(y < 200 && packets < 0x4000);
        int x = 0;
        while (packets--) {
            x += r.byte();
            const int count = r.signedByte();
            require(x + 2 * std::abs(count) <= 320);
            if (count < 0) {
                const auto lo = r.byte(), hi = r.byte();
                // 7175h calls 852Ah with AX = (hi << 8) | lo. An odd
                // destination consumes AL, then STOSD repeats AX twice.
                // The final STOSB repeats AL even for a two-byte tail.
                const int end = x - 2 * count;
                const bool dos = playback == Film::Playback::dos;
                if (dos && (x & 1)) pixels[320 * y + x++] = lo;
                const int pairsEnd = dos ? end - (end - x) % 4 : end;
                while (x < pairsEnd) {
                    pixels[320 * y + x++] = lo;
                    pixels[320 * y + x++] = hi;
                }
                while (x < end)
                    pixels[320 * y + x++] = lo;
            } else
                for (int i = 0; i < 2 * count; ++i)
                    pixels[320 * y + x++] = r.byte();
        }
    }
}
}
Film::Film(const Bytes& input, Playback mode) : pixels(64000), file(input), playback(mode) {
    Reader r{input, 0, input.size()};
    require(input.size() >= 128 && r.dword() == input.size() && r.word() == 0xaf12);
    count = r.word();
    require(count > 0 && r.word() == 320 && r.word() == 200 && r.word() == 8);
    r.word();
    const auto speed = r.dword();
    require(speed > 0 && speed <= 60000);
    ms = int(speed);
    palette.fill(255);
}
void Film::decode() {
    Reader r{file, offset, file.size()};
    int type = 0;
    auto f = r.chunk(type);
    if (type == 0xf100 && frame == 0) {
        offset = r.pos;
        int nextType = 0;
        auto nextFrame = r.chunk(nextType);
        require(nextType == 0xf1fa);
        f.pos = nextFrame.pos;
        f.end = nextFrame.end;
    } else
        require(type == 0xf1fa);
    const int chunks = f.word();
    require(f.end - f.pos >= 8);
    f.pos += 8;
    for (int i = 0; i < chunks; ++i) {
        auto body = f.chunk(type);
        switch (type) {
        case 18:
            break; // Postage stamp.
        case 4:
            colors(body, *this);
            break;
        case 15:
            brun(body, pixels);
            break;
        case 7:
            delta(body, pixels, playback);
            break;
        default:
            throw std::runtime_error("FLC chunk " + std::to_string(type));
        }
    }
    offset = r.pos;
    ++frame;
}
bool Film::next() {
    if (frame >= count) return false;
    decode();
    return true;
}
bool Film::ring() {
    if (frame != count || offset >= file.size()) return false;
    decode();
    require(offset == file.size());
    return true;
}
void validateFilms(const Data& data) {
    const auto names = data.names("FLC");
    require(names.size() == 27);
    int total = 0;
    for (const auto& name : names) {
        try {
            Film film(data.get(name));
            require(film.next());
            auto initial = film.pixels;
            auto colors = film.palette;
            bool varied = false;
            while (film.next())
                varied |= film.pixels != initial || film.palette != colors;
            require(varied && film.current() == film.frames() && film.ring() && initial == film.pixels &&
                    colors == film.palette);
            std::cout << name << " " << film.frames() << " frames x " << film.delay() << " ms, ring match "
                      << (initial == film.pixels && colors == film.palette) << "\n";
            total += film.frames();
        } catch (const std::exception& e) {
            throw std::runtime_error(name + ": " + e.what());
        }
    }
    std::cout << total << " frames + " << names.size() << " ring frames\n";
}
}
