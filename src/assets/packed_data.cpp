#include "assets/packed_data.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <stdexcept>

namespace tr {
namespace {
// Only this edition's PKLITE 1.12 data stream and offsets have been verified.
// Read the packed file as data, without loading or running an executable.
class PackedData {
    const Bytes& source;
    std::size_t cursor = 0x330;
    unsigned control = 0, remaining = 0;

    std::uint8_t byte() {
        if (cursor >= source.size()) throw std::runtime_error("Truncated RAMPAGE.EXE data");
        return source[cursor++];
    }

    void refill() {
        control = byte();
        control |= unsigned(byte()) << 8;
        remaining = 16;
    }

    // Bits come low first. A new word precedes any literal or distance
    // byte belonging to the command that consumed the last bit.
    unsigned bit() {
        const unsigned value = control & 1;
        control >>= 1;
        if (--remaining == 0) refill();
        return value;
    }

    unsigned length() {
        unsigned code = bit();
        code = code * 2 + bit();
        if (code >= 2) return code;
        code = code * 2 + bit();
        if (code == 0) return 4;
        // Three leaves per depth, except six at the last. The leaf
        // between lengths 12 and 13 introduces a byte extension.
        --code;
        unsigned base = 5;
        while (true) {
            code = code * 2 + bit();
            if (code < 3 || base == 19) {
                if (base == 11 && code == 2) return 25 + byte();
                return base + code;
            }
            code -= 3;
            base += base == 11 ? 2 : 3;
        }
    }

    unsigned distance(unsigned count) {
        if (count == 2 || bit()) return byte();
        unsigned prefix = 0, high = 1;
        // The high five distance bits use canonical prefix lengths.
        for (const unsigned leaves : {0, 0, 2, 4, 7, 18}) {
            prefix = prefix * 2 + bit();
            if (prefix < leaves) return (high + prefix) * 256 + byte();
            prefix -= leaves;
            high += leaves;
        }
        throw std::runtime_error("Invalid RAMPAGE.EXE distance");
    }

public:
    explicit PackedData(const Bytes& file) : source(file) {
        std::uint32_t hash = 2166136261u;
        for (const auto value : source)
            hash = (hash ^ value) * 16777619u;
        if (source.size() != 69044 || hash != 0xb38896afu)
            throw std::runtime_error("Unsupported or damaged RAMPAGE.EXE resource data");
        refill();
    }

    Bytes read(std::size_t start, std::size_t lengthBytes) {
        // The last copy can straddle the requested range by up to 277
        // bytes. Keep the entire requested extent resident in the ring.
        if (lengthBytes > 8192 - 277) throw std::invalid_argument("Resource exceeds history window");
        const auto end = start + lengthBytes;
        std::array<std::uint8_t, 8192> window{};
        std::size_t size = 0;
        while (size < end) {
            if (!bit()) {
                window[size++ % window.size()] = byte();
                continue;
            }
            const auto count = length();
            if (count == 25 + 254) continue; // Real-mode segment adjustment.
            if (count == 25 + 255) throw std::runtime_error("Invalid RAMPAGE.EXE resource boundary");
            const auto offset = distance(count);
            if (!offset || offset > size || offset >= window.size())
                throw std::runtime_error("Invalid RAMPAGE.EXE back reference");
            for (unsigned i = 0; i < count; ++i, ++size)
                window[size % window.size()] = window[(size - offset) % window.size()];
        }
        Bytes output(lengthBytes);
        for (std::size_t i = 0; i < lengthBytes; ++i)
            output[i] = window[(start + i) % window.size()];
        return output;
    }
};
}

Bytes menuPointer(const Data& data) {
    // The original 16-byte stride includes transparent space around a
    // 9 x 11 arrow. The hot spot is one pixel in from its upper left.
    if (!data.has("RAMPAGE.EXE")) return {};
    return PackedData(data.get("RAMPAGE.EXE")).read(0x20d10, 16 * 11);
}

Bytes packedShades(const Data& data) {
    return PackedData(data.get("RAMPAGE.EXE")).read(0x15200, 13 * 256);
}
}
