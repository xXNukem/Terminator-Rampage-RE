#pragma once
#include <cstdint>

namespace tr::dosRandom {
// Fixed origin for byte-compatible TRSV3 and repeatable diagnostic runs.
constexpr std::uint32_t seed = 1993;
constexpr std::uint32_t multiplier = 0x006d002d;
constexpr std::uint32_t linear = 0xffffffffu;
constexpr std::uint32_t period = 0x80000000u;

// 48A3h -> 7D24h -> AA8Ah reads the BIOS tick count since local midnight.
constexpr std::uint32_t biosSeed(std::uint64_t microseconds) {
    return static_cast<std::uint32_t>((microseconds * 1193182 / 65536000000ull) % 0x1800b0) | 1u;
}

// 7B78h returns the high word of a 32-bit unsigned product. Rebuild
// any entry without serializing the resident 1 KiB buffer.
constexpr std::uint32_t stateAt(std::uint32_t draws, std::uint32_t origin = seed) {
    if (!draws) return origin;
    // 7D24h fills 512 words. 7C43h refreshes only the first 256, and
    // returns the last generated word instead of the just-read slot 511.
    const std::uint32_t page = (draws - 1) / 512;
    const std::uint32_t slot = (draws - 1) % 512;
    std::uint32_t index = slot + 1;
    if (slot == 511)
        index = 512 + 256 * (page + 1);
    else if (page && slot < 256)
        index += 256 * (page + 1);
    std::uint32_t value = origin;
    for (auto factor = multiplier; index; index >>= 1) {
        if (index & 1) value *= factor;
        factor *= factor;
    }
    return value;
}

inline std::uint32_t advance(std::uint32_t& value, std::uint32_t& draws, std::uint32_t origin = seed) {
    if (!draws && value != origin) draws = linear;
    if (draws == linear)
        value *= multiplier;
    else {
        // Every refill advances the odd generator by 256, not 512.
        // Its 2^30 period repeats the queue only after the first page.
        draws = draws == period + 511 ? 512 : draws + 1;
        value = stateAt(draws, origin);
    }
    return value >> 16;
}
} // namespace tr::dosRandom
