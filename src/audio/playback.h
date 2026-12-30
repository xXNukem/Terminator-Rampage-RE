#pragma once
#include "audio/resources.h"
#include <vortex/audio/fm.h>
#include <vortex/core/rational_time.h>

#include <algorithm>
namespace tr::ail {
using vortex::audio::FmSynth;
// RAMPAGE.EXE uses AIL's RTC dispatcher (111F2h).
// The timer values in memory are truncated independently to microseconds.
constexpr unsigned rtcHz = 256;
constexpr unsigned rtcPeriodUs = 1000000 / rtcHz;
constexpr unsigned driverPeriodUs = 1000000 / tickHz;
// Measured SBFM service cost on the DOSBox-X reference machine, including
// the driver's port waits. See docs/fidelity/audio4.md for the PIT trace.
constexpr unsigned registerUs = 77;

class Playback {
public:
    explicit Playback(const Track& sequence) : track(sequence) { service(dispatch()); }

    void render(float* samples, std::size_t count) noexcept {
        chip.render(samples, count, this, [](void* context) noexcept {
            auto& current = *static_cast<Playback*>(context);
            if (current.tick >= current.track.ticks) return;
            if (current.missed) {
                --current.missed;
                ++current.totalMissed;
                return;
            }
            if (!vortex::advanceFraction(current.phase, rtcPeriodUs, driverPeriodUs)) return;
            ++current.tick;
            unsigned writes = current.dispatch();
            if (current.track.loop && current.tick == current.track.loop->end) {
                current.tick = current.track.loop->start;
                current.cursor = current.track.loop->command;
                writes += current.dispatch();
            }
            current.service(writes);
        });
        if (fadeSamples >= 0) {
            for (std::size_t i = 0; i < count; ++i) {
                samples[i] *= float(fadeSamples) / fadeLength;
                if (fadeSamples) --fadeSamples;
            }
        }
    }

    void fade() { fadeSamples = fadeLength; }
    bool takeCue() { return std::exchange(cue, false); }
    bool ok() const { return !overflow; }
    unsigned position() const { return tick; }
    unsigned bar() const { return measure; }
    unsigned missedInterrupts() const { return totalMissed; }

private:
    static constexpr int fadeLength = 2 * FmSynth::sampleRate;
    int fadeSamples{-1};
    FmSynth chip{{rtcHz, 1, registerUs}};
    const Track& track;
    std::size_t cursor{};
    unsigned phase{}, missed{}, totalMissed{};
    unsigned tick{};
    unsigned measure{};
    bool overflow{};
    bool cue{};

    void service(unsigned writes) noexcept {
        // AIL acknowledges IRQ8 on exit. Only one further request can be
        // pending. An eight-note chord can occupy more than two RTC periods.
        // The pending request alone never advances XMIDI (2*3906 < 8333).
        const unsigned periods = writes * registerUs * rtcHz / 1000000;
        missed = periods > 1 ? periods - 1 : 0;
    }

    unsigned dispatch() noexcept {
        const auto start = cursor;
        if (track.cue == tick) cue = true;
        if (std::binary_search(track.bars.begin(), track.bars.end(), tick)) ++measure;
        const auto limit = track.loop ? track.loop->endCommand : track.writes.size();
        while (cursor < limit && track.writes[cursor].tick == tick) {
            const auto& command = track.writes[cursor++];
            if (!chip.write(command.reg, command.value)) overflow = true;
        }
        return static_cast<unsigned>(cursor - start);
    }
};

} // namespace tr::ail
