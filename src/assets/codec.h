#pragma once

#include "assets/data.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <stdexcept>

namespace tr {
namespace type8 {

// Codes are transmitted high bit first, independently of DOS byte order.
class Bits {
public:
    Bits(const std::uint8_t* src, std::size_t count) : cursor(src), remaining(count) {}

    int next() {
        if (!remaining) throw std::runtime_error("Truncated type 8 stream");
        const int bit = (*cursor >> shift) & 1;
        if (--shift < 0) {
            ++cursor;
            --remaining;
            shift = 7;
        }
        return bit;
    }

    // Canonical prefixes select the top six bits of distance-1.
    int distance() {
        constexpr std::array<int, 8> counts{0, 0, 1, 3, 8, 12, 24, 16};
        int prefix = 0;
        int offset = 0;
        for (int count : counts) {
            prefix = prefix * 2 + next();
            if (prefix < count) {
                int value = offset + prefix;
                for (int i = 0; i < 6; ++i)
                    value = value * 2 + next();
                return value + 1;
            }
            offset += count;
            prefix -= count;
        }
        throw std::runtime_error("Invalid type 8 distance");
    }

private:
    const std::uint8_t* cursor;
    std::size_t remaining;
    int shift = 7;
};

// Siblings occupy adjacent slots. Exchanging their payloads maintains the
// frequency ordering without renumbering subtrees.
class Alphabet {
    static constexpr int symbols = 314;
    static constexpr int slots = 2 * symbols - 1;
    static constexpr int root = slots - 1;
    std::array<int, slots> child{};
    std::array<int, slots> weight{};
    std::array<int, slots + symbols> parent{};

    void assign(int index, int first) {
        child[index] = first;
        parent[first] = index;
        if (first < slots) parent[first + 1] = index;
    }

public:
    Alphabet() {
        for (int i = 0; i < symbols; ++i) {
            assign(i, slots + i);
            weight[i] = 1;
        }
        for (int i = symbols; i < slots; ++i) {
            const int first = 2 * (i - symbols);
            assign(i, first);
            weight[i] = weight[first] + weight[first + 1];
        }
    }

    int read(Bits& bits) {
        int symbol = child[root];
        while (symbol < slots)
            symbol = child[symbol + bits.next()];
        int index = parent[symbol];
        for (;;) {
            int target = index;
            while (target < root && weight[target + 1] == weight[index])
                ++target;
            if (target != index) {
                const int payload = child[index];
                assign(index, child[target]);
                assign(target, payload);
            }
            ++weight[target];
            if (target == root) break;
            index = parent[target];
        }
        return symbol - slots;
    }
};

} // namespace type8

// Bethesda type 8 stream without the enclosing file's size fields. Return
// exactly expected bytes or throw. Input is borrowed for this call only.
inline Bytes decodeType8(const std::uint8_t* src, std::size_t size, std::size_t expected) {
    if (!src || expected == 0 || expected > 65535) throw std::runtime_error("Invalid type 8 buffer size");
    type8::Bits bits(src, size);
    type8::Alphabet alphabet;
    Bytes result;
    result.reserve(expected);
    while (result.size() < expected) {
        const int symbol = alphabet.read(bits);
        if (symbol < 256) {
            result.push_back(static_cast<std::uint8_t>(symbol));
            continue;
        }
        const auto count = static_cast<std::size_t>(symbol - 253);
        const auto distance = static_cast<std::size_t>(bits.distance());
        if (count > expected - result.size()) throw std::runtime_error("Overlong type 8 run");
        for (std::size_t i = 0; i < count; ++i) {
            // The initial 4096-byte LZ window contains ASCII spaces.
            const std::uint8_t byte = result.size() < distance ? 0x20 : result[result.size() - distance];
            result.push_back(byte);
        }
    }
    return result;
}

} // namespace tr
