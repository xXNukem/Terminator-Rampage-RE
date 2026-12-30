#include "assets/art.h"

#include "assets/codec.h"

#include <vortex/core/graphics/indexed_palette.h>

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace tr {
namespace {
using Frames = std::vector<Image>;

void require(bool valid, const char* message) {
    if (!valid) throw std::runtime_error(message);
}

class Reader {
public:
    explicit Reader(const Bytes& bytes) : ptr(bytes.data()), left(bytes.size()) {}
    std::size_t remaining() const { return left; }
    const std::uint8_t* take(std::size_t count) {
        require(count <= left, "truncated graphic");
        const auto* start = ptr;
        if (count) ptr += count;
        left -= count;
        return start;
    }
    std::uint8_t byte() { return *take(1); }
    std::uint16_t word() {
        const auto* p = take(2);
        return static_cast<std::uint16_t>(p[0] | (p[1] << 8));
    }
    Reader section(std::size_t count) { return Reader(take(count), count); }

private:
    Reader(const std::uint8_t* start, std::size_t length) : ptr(start), left(length) {}
    const std::uint8_t* ptr;
    std::size_t left;
};

std::size_t area(int width, int height) {
    require(width > 0 && width <= 320 && height > 0 && height <= 200, "invalid dimensions");
    return static_cast<std::size_t>(width) * static_cast<std::size_t>(height);
}

Palette readPalette(Reader& input, vortex::ChannelEncoding encoding) {
    constexpr std::size_t rgbBytes = 256 * 3;
    return vortex::palette::pack(vortex::palette::decode(input.take(rgbBytes), rgbBytes, encoding));
}

Frames readTiles(Reader& input, int width, int height) {
    const auto size = area(width, height);
    require(input.remaining() > 0 && input.remaining() % size == 0, "partial tile");
    Frames images;
    while (input.remaining()) {
        const auto* tile = input.take(size);
        images.push_back({width, height, 0, 0, Bytes(tile, tile + size)});
    }
    return images;
}

// Do not mistake a truncated headered image for a raw tile. Among the
// 411 tiles of this release none has a plausible 320x200 IMG header.
bool rawTile(const Bytes& bytes) {
    if (bytes.size() != 4096) return false;
    Reader header(bytes);
    header.take(4);
    const auto width = header.word();
    const auto height = header.word();
    const auto flags = header.word();
    return !width || width > 320 || !height || height > 200 || (flags & ~0x090cu);
}

// Bethesda type 4 uses a 4 KiB circular window. Offsets into the window
// are absolute and an overlapping copy sees the bytes it has just written.
Bytes decodeType4(Reader packed, std::size_t expected) {
    std::array<std::uint8_t, 4096> history;
    history.fill(0x20);
    std::size_t cursor = history.size() - 18;
    Bytes result;
    result.reserve(expected);
    const auto emit = [&](std::uint8_t pixel) {
        history[cursor] = pixel;
        cursor = (cursor + 1) % history.size();
        result.push_back(pixel);
    };
    while (result.size() < expected) {
        const auto mask = packed.byte();
        for (int bit = 0; bit < 8 && result.size() < expected; ++bit) {
            if (mask & (1 << bit)) {
                emit(packed.byte());
            } else {
                const auto pair = packed.word();
                std::size_t offset = (pair & 0xffu) | ((pair & 0xf000u) >> 4);
                const std::size_t length = 3 + ((pair >> 8) & 15u);
                require(length <= expected - result.size(), "overlong type 4 copy");
                for (std::size_t i = 0; i < length; ++i)
                    emit(history[(offset + i) % history.size()]);
            }
        }
    }
    require(!packed.remaining(), "unused type 4 data");
    return result;
}

Art::Sequence readPicture(Reader& input, bool menu) {
    Image image;
    image.x = input.word();
    image.y = input.word();
    image.width = input.word();
    image.height = input.word();
    const auto size = area(image.width, image.height);
    const auto flags = input.word();
    auto packed = input.section(input.word());
    require((flags & ~0x090cu) == 0, "unrecognized IMG flags");
    if (menu) require(flags == 0x0904 && size == 64000, "invalid MNU header");

    switch (flags & 255) {
    case 0: {
        require(packed.remaining() == size, "wrong IMG pixel count");
        const auto* pixels = packed.take(size);
        image.pixels.assign(pixels, pixels + size);
        break;
    }
    case 4:
        image.pixels = decodeType4(packed, size);
        break;
    case 8: {
        require(packed.word() == size, "wrong type 8 length");
        const auto compressed = packed.remaining();
        image.pixels = decodeType8(packed.take(compressed), compressed, size);
        break;
    }
    default:
        throw std::runtime_error("unknown IMG compression");
    }
    Art::Sequence sequence;
    sequence.images.push_back(std::move(image));
    if (flags & 0x100) sequence.local = readPalette(input, vortex::ChannelEncoding::nearestSixBits);
    return sequence;
}

// CFA frames and the first DFA frame share this byte RLE. The run length
// is always one plus the seven low bits, including literal packets.
Bytes readRuns(Reader packed, std::size_t expected) {
    Bytes out;
    out.reserve(expected);
    while (packed.remaining()) {
        const auto code = packed.byte();
        const std::size_t length = (code & 127u) + 1;
        require(length <= expected - out.size(), "overlong RLE packet");
        if (code & 128) {
            out.insert(out.end(), length, packed.byte());
        } else {
            const auto* block = packed.take(length);
            out.insert(out.end(), block, block + length);
        }
    }
    require(out.size() == expected, "incomplete RLE frame");
    return out;
}

// Non-byte pixels restart on each scanline, most significant bits first.
Bytes unpackCfa(const Bytes& rows, int pitch, int bits, const Image& image, const std::uint8_t* table,
                std::size_t entries) {
    Bytes out;
    out.reserve(area(image.width, image.height));
    const auto mask = (1u << bits) - 1;
    for (int y = 0; y < image.height; ++y) {
        const auto* row = rows.data() + pitch * y;
        unsigned buffer = 0;
        int available = 0;
        for (int x = 0; x < image.width; ++x) {
            if (available < bits) {
                buffer = (buffer << 8) | *row++;
                available += 8;
            }
            available -= bits;
            const auto index = (buffer >> available) & mask;
            require(index < entries, "missing CFA palette index");
            out.push_back(table[index]);
        }
    }
    return out;
}

Frames readCfa(Reader& input) {
    const auto fileSize = input.remaining();
    Image info;
    info.width = input.word();
    info.height = input.word();
    area(info.width, info.height);
    const int pitch = input.word();
    info.x = input.word();
    info.y = input.word();
    const int bits = input.byte();
    const std::size_t count = input.byte();
    require(bits >= 1 && bits <= 8 && pitch == (info.width * bits + 7) / 8, "bad CFA pitch");
    // Up to 31 start offsets. The final fixed word is the file size.
    std::array<std::size_t, 32> offsets{};
    for (auto& offset : offsets)
        offset = input.word();
    require(count > 0 && count < offsets.size() && offsets.back() == fileSize, "bad CFA directory");
    const auto headerSize = fileSize - input.remaining();
    require(offsets[0] >= headerSize, "bad CFA data start");
    const auto entries = offsets[0] - headerSize;
    require(bits == 8 ? !entries : entries > 0 && entries <= (1u << bits), "bad CFA palette size");
    const auto* table = input.take(entries);
    Frames result(count, info);
    for (std::size_t i = 0; i < count; ++i) {
        const auto end = i + 1 == count ? fileSize : offsets[i + 1];
        require(end > offsets[i], "non-monotonic CFA directory");
        auto rows = readRuns(input.section(end - offsets[i]), area(pitch, info.height));
        result[i].pixels = bits == 8 ? std::move(rows) : unpackCfa(rows, pitch, bits, info, table, entries);
    }
    return result;
}

Frames readDfa(Reader& input) {
    const auto count = input.word();
    require(count > 0 && count <= 32, "invalid DFA frame count");
    Image first;
    first.x = input.word();
    first.y = input.word();
    first.width = input.word();
    first.height = input.word();
    const auto size = area(first.width, first.height);
    first.pixels = readRuns(input.section(input.word()), size);

    // Every delta refers to the first image. After the last visible frame
    // Rampage stores one extra block, usually empty. Validate it as well.
    Frames result(count, first);
    for (std::size_t i = 1; i <= count; ++i) {
        auto delta = input.section(input.word());
        const auto patches = delta.word();
        for (int j = 0; j < patches; ++j) {
            const auto offset = delta.word();
            const auto length = delta.word();
            require(offset <= size && length <= size - offset, "DFA patch outside frame");
            const auto* replacement = delta.take(length);
            if (i < count) std::copy_n(replacement, length, result[i].pixels.data() + offset);
        }
        require(!delta.remaining(), "malformed DFA patch list");
    }
    return result;
}

Frames readFont(Reader& input, bool small) {
    // Both tables begin with '!'. A blank advance precedes them in the adapter.
    const int height = small ? 6 : input.byte();
    const int count = small ? 96 : 94;
    const auto* widths = small ? nullptr : input.take(count);
    require(height == (small ? 6 : 7), "invalid font height");
    const auto* sheet = input.take(small ? 48 * 6 : 100 * 7 * 2);
    Frames glyphs{{4, height, 0, 0, Bytes(4 * height)}};
    for (int i = 0; i < count; ++i) {
        const int width = small ? 4 : widths[i];
        require(width > 0 && width <= 16, "invalid glyph width");
        Image glyph{width, height, 0, 0, {}};
        for (int y = 0; y < height; ++y) {
            if (small) {
                const int packed = sheet[48 * y + i / 2];
                const int nibble = (i % 2) ? packed : packed >> 4;
                for (int bit = 3; bit >= 0; --bit)
                    glyph.pixels.push_back((nibble >> bit) & 1);
            } else {
                const auto* row = sheet + 2 * (i * height + y);
                const int word = row[0] | (row[1] << 8);
                for (int x = 0; x < width; ++x)
                    glyph.pixels.push_back((word >> (15 - x)) & 1);
            }
        }
        glyphs.push_back(std::move(glyph));
    }
    return glyphs;
}

int glyphIndex(char ascii) {
    return ((ascii < ' ' || ascii > '~') ? '?' : ascii) - ' ';
}
} // namespace

Art::Art(const Data& source) : data(source) {
    Reader input(data.get("BITENG.COL"));
    if (input.remaining() != 776 || input.word() != 776 || input.word() != 0 || input.word() != 0xb123 ||
        input.word() != 0)
        throw std::runtime_error("Invalid BITENG.COL");
    // BITENG stores bytes, but SHOT24 shows that the game writes the
    // high six bits to the VGA DAC before the nearest-level expansion.
    const auto* rgb = input.take(768);
    base = vortex::palette::generate(vortex::ChannelEncoding::nearestSixBits,
                                     [&](unsigned i, unsigned c) { return rgb[3 * i + c] >> 2; });
}

Art::Sequence Art::decode(std::string name, const Bytes& bytes) {
    name = upper(std::move(name));
    try {
        Reader input(bytes);
        Sequence result;
        const auto dot = name.find_last_of('.');
        require(dot != std::string::npos, "missing graphic extension");
        const auto ext = name.substr(dot);
        if (name == "FONT.DAT" || name == "SMTXT.IMG") {
            result.images = readFont(input, name == "SMTXT.IMG");
        } else if (name == "PART8X8.CIF") {
            require(bytes.size() == 576, "bad PART8X8.CIF length");
            result.images = readTiles(input, 8, 8);
        } else if (name == "TT02L25.IMG" || name == "TSD01L14.IMG") {
            const bool tunnel = name == "TT02L25.IMG";
            require(bytes.size() == (tunnel ? 4977 : 3136), "wrong raw texture length");
            result.images = tunnel ? readTiles(input, 63, 79) : readTiles(input, 64, 49);
        } else if (ext == ".SET" || (ext == ".IMG" && rawTile(bytes))) {
            result.images = readTiles(input, 64, 64);
        } else if (ext == ".CFA") {
            result.images = readCfa(input);
        } else if (ext == ".DFA") {
            result.images = readDfa(input);
        } else if (ext == ".IMG" || ext == ".MNU") {
            result = readPicture(input, ext == ".MNU");
        } else {
            throw std::runtime_error("unsupported graphic");
        }
        require(!input.remaining(), "trailing bytes");
        return result;
    } catch (const std::runtime_error& error) {
        throw std::runtime_error(name + ": " + error.what());
    }
}

const Art::Sequence& Art::load(std::string name) {
    name = upper(std::move(name));
    const auto found = cache.find(name);
    if (found != cache.end()) return found->second;
    auto sequence = decode(name, data.get(name));
    return cache.emplace(std::move(name), std::move(sequence)).first->second;
}

const Image& Art::get(std::string name, int frame) {
    return load(std::move(name)).images.at(static_cast<std::size_t>(frame));
}

int Art::frames(std::string name) {
    return static_cast<int>(load(std::move(name)).images.size());
}

const Palette& Art::palette(std::string name) {
    if (upper(name) == "BITENG.COL") return base;
    const auto& sequence = load(std::move(name));
    return sequence.local ? *sequence.local : base;
}

const Image& Art::glyph(char ascii) {
    return get("FONT.DAT", glyphIndex(ascii));
}
const Image& Art::smallGlyph(char ascii) {
    return get("SMTXT.IMG", glyphIndex(ascii));
}
} // namespace tr
