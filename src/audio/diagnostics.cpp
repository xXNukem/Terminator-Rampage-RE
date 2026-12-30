#include "audio/playback.h"
#include <cmath>
namespace tr {
namespace {
using ail::decodeBank;
using ail::Playback;
using ail::require;
using ail::Track;
using vortex::audio::FmSynth;
AudioProbe measure(const Track& track, unsigned seconds = 2) {
    require(seconds > 0 && seconds <= 600, "Bad audio probe duration");
    AudioProbe probe;
    probe.notes = track.notes;
    probe.ticks = track.ticks;
    probe.cue = track.cue.value_or(0);
    if (track.loop) {
        probe.loopBegin = track.loop->start;
        probe.loopEnd = track.loop->end;
    }

    Playback playback(track);
    std::array<float, 1024> block{};
    std::size_t remaining = seconds * FmSynth::sampleRate;
    while (remaining) {
        const auto count = std::min(block.size(), remaining);
        playback.render(block.data(), count);
        require(playback.ok(), "YM3812 queue full");
        for (std::size_t i = 0; i < count; ++i) {
            require(std::isfinite(block[i]), "Bad FM sample");
            probe.peak = std::max(probe.peak, std::abs(block[i]));
            probe.energy += double(block[i]) * block[i];
        }
        if (playback.takeCue()) ++probe.callbacks;
        remaining -= count;
    }
    probe.position = playback.position();
    probe.missedInterrupts = playback.missedInterrupts();
    return probe;
}

} // namespace

AudioProbe probeMusic(const Data& data, std::string name, unsigned seconds) {
    const auto bank = decodeBank(data.get("SAMPLE.AD"));
    return measure(ail::compileTrack(data, bank, std::move(name)), seconds);
}

std::vector<MusicWrite> referenceMusic(const Data& data, std::string name) {
    const auto bank = decodeBank(data.get("SAMPLE.AD"));
    return ail::compileTrack(data, bank, std::move(name), true).writes;
}

std::vector<MusicWrite> openingMusic(const Data& data) {
    const auto bank = decodeBank(data.get("SAMPLE.AD"));
    return ail::afterLogo(data, bank, ail::compileTrack(data, bank, "LOGO")).writes;
}

void validateAudio(const Data& data) {
    const auto effects = ail::loadEffects(data);
    require(effects.index.size() == 77, "Expected 77 VOCs");
    const std::map<int, std::size_t> counts{{8000, 48}, {10000, 12}, {7407, 7},
                                            {6024, 5},  {6993, 4},   {7042, 1}};
    require(effects.byRate.size() == counts.size(), "Unexpected VOC rate");
    for (const auto& group : effects.byRate) {
        require(counts.count(group.first) && counts.at(group.first) == group.second.size(),
                "Wrong VOC sample rate count");
        for (const auto& effect : group.second) {
            const auto range = std::minmax_element(effect.pcm.begin(), effect.pcm.end());
            require(*range.first < *range.second, "Silent VOC");
        }
    }
    const auto bank = decodeBank(data.get("SAMPLE.AD"));
    require(bank.size() == 233, "Bad SAMPLE.AD");
    require(decodeBank(data.get("SAMPLE.OPL")).size() == 162, "Bad SAMPLE.OPL");
    const auto tracks = ail::loadTracks(data, bank);
    require(tracks.size() == 28, "Expected 14 XMI and 14 XFM tracks");
    for (const auto& item : tracks) {
        const auto probe = measure(item.second);
        if (probe.peak <= 0.0001f || probe.energy <= 0.001)
            throw std::runtime_error("Silent AIL track: " + item.first);
    }
}
} // namespace tr
