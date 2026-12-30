#pragma once
#include "assets/data.h"
#include <array>

namespace tr {
// FLC frames share a palette and index plane. The input must outlive the decoder.
class Film {
public:
    // Archive playback preserves FLC word pairs. Campaign playback uses
    // the byte-alignment behaviour observed in Rampage's DOS viewer.
    enum class Playback { archive, dos };
    explicit Film(const Bytes& file, Playback playback = Playback::archive);
    bool next();
    bool ring();
    int frames() const { return count; }
    int delay() const { return ms; }
    int current() const { return frame; }
    Bytes pixels;
    std::array<std::uint32_t, 256> palette{};

private:
    void decode();
    const Bytes& file;
    Playback playback;
    int count = 0, ms = 0, frame = 0;
    std::size_t offset = 128;
};
void validateFilms(const Data&);
}
