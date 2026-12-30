#pragma once
#include "audio/audio.h"

#include "assets/data.h"

#include <vortex/audio/mixer.h>
#include <array>
#include <cstddef>
#include <cstdint>
#include <map>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace tr::ail {
using vortex::audio::Sample;
using Byte = std::uint8_t;
constexpr unsigned tickHz = 120;

inline void require(bool ok, const char* message) {
    if (!ok) throw std::runtime_error(message);
}

// VOC, GTL and IFF use different byte orders, sometimes inside one chunk.
class Cursor {
public:
    explicit Cursor(const Bytes& file) : bytes(file) {}
    std::size_t remaining() const { return bytes.size() - offset; }
    Byte read() {
        require(remaining() != 0, "Truncated audio resource");
        return bytes[offset++];
    }
    void skip(std::size_t length) {
        require(length <= remaining(), "Truncated audio data");
        offset += length;
    }
    void tag(std::string_view expected) {
        for (char c : expected)
            require(read() == Byte(c), "Bad audio signature");
    }
    unsigned little(int count) {
        unsigned result = 0;
        for (int i = 0; i < count; ++i)
            result |= unsigned(read()) << (8 * i);
        return result;
    }
    unsigned big() {
        unsigned result = 0;
        for (int i = 0; i < 4; ++i)
            result = (result << 8) | read();
        return result;
    }
    unsigned variable() {
        unsigned result = 0;
        for (int i = 0; i < 4; ++i) {
            const auto part = read();
            result = (result << 7) | (part & 127);
            if (!(part & 128)) return result;
        }
        throw std::runtime_error("Overlong XMIDI variable value");
    }

private:
    const Bytes& bytes;
    std::size_t offset{};
};

struct Patch {
    Byte note;
    std::array<Byte, 5> modulator;
    Byte connection;
    std::array<Byte, 5> carrier;
};
using Bank = std::map<unsigned, Patch>;

struct Loop {
    unsigned start;
    std::size_t command;
    unsigned end;
    std::size_t endCommand{};
};

struct Track {
    std::vector<MusicWrite> writes;
    std::vector<unsigned> bars; // AIL_bar_count changes, in XMIDI intervals
    std::optional<Loop> loop;
    std::optional<unsigned> cue;
    unsigned ticks{};
    unsigned notes{};
    int nextVoice{};
};

struct Samples {
    std::map<int, std::vector<Sample>> byRate;
    std::map<std::string, std::pair<int, std::size_t>> index;
};

Bank decodeBank(const Bytes& bytes);
Samples loadEffects(const Data& data);
std::string musicName(std::string name);
Track compileTrack(const Data& data, const Bank& bank, std::string name, bool reference = false,
                   int initial = 0);
Track afterLogo(const Data& data, const Bank& bank, const Track& logo);
std::map<std::string, Track> loadTracks(const Data& data, const Bank& bank);
} // namespace tr::ail
