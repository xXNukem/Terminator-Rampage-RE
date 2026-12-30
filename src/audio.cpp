#include "audio.h"

#include "data.h"

#include <vortex/audio/fm.h>
#include <vortex/audio/mixer.h>
#include <vortex/audio/sdl_player.h>
#include <vortex/core/rational_time.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <map>
#include <memory>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace tr {
namespace {
using vortex::audio::FmSynth;
using vortex::audio::Mixer;
using vortex::audio::Sample;
using Byte = std::uint8_t;
constexpr unsigned tickHz = 120;
// RAMPAGE.EXE uses AIL's RTC dispatcher (111F2h).
// The timer values in memory are truncated independently to microseconds.
constexpr unsigned rtcHz = 256;
constexpr unsigned rtcPeriodUs = 1000000 / rtcHz;
constexpr unsigned driverPeriodUs = 1000000 / tickHz;
// Measured SBFM service cost on the DOSBox-X reference machine, including
// the driver's port waits. See docs/fidelity/audio4.md for the PIT trace.
constexpr unsigned registerUs = 77;

void require(bool ok, const char* message) {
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

struct Effect {
    int rate{};
    Sample sample;
};

Effect decodeVoc(const Bytes& bytes) {
    Cursor stream(bytes);
    stream.tag("Creative Voice File\x1a");
    const auto header = stream.little(2);
    const auto version = stream.little(2);
    require(header >= 26 && stream.little(2) == ((0x1233u - version) & 65535u), "Bad VOC header");
    stream.skip(header - 26);

    // Every VOC in this release contains one mono type-1 block and an end marker.
    require(stream.read() == 1, "Unsupported VOC block");
    const auto size = stream.little(3);
    require(size > 2 && size + 1 == stream.remaining(), "Bad VOC length");
    const auto divisor = 256 - stream.read();
    require(stream.read() == 0, "Expected VOC PCM8");
    Effect result;
    result.rate = (1000000 + divisor / 2) / divisor;
    result.sample.pcm.reserve(size - 2);
    for (unsigned i = 2; i < size; ++i)
        result.sample.pcm.push_back((stream.read() - 128) / 128.f);
    require(stream.read() == 0, "Missing VOC end marker");
    return result;
}

struct Patch {
    Byte note;
    std::array<Byte, 5> modulator;
    Byte connection;
    std::array<Byte, 5> carrier;
};
using Bank = std::map<unsigned, Patch>;

Bank decodeBank(const Bytes& bytes) {
    Cursor directory(bytes);
    require(bytes.size() > 2 && (bytes.size() - 2) % 20 == 0, "Invalid AIL bank size");
    const auto records = 2 + (bytes.size() - 2) / 20 * 6;
    Bank bank;
    while (true) {
        const auto id = directory.little(2);
        if (id == 0xffff) break;
        const auto address = directory.little(4);
        require(address >= records && (address - records) % 14 == 0, "Bad AIL instrument address");
        Cursor record(bytes);
        record.skip(address);
        require(record.little(2) == 14, "Unsupported AIL instrument");
        Patch patch{};
        patch.note = record.read();
        for (Byte& value : patch.modulator)
            value = record.read();
        patch.connection = record.read();
        for (Byte& value : patch.carrier)
            value = record.read();
        require(bank.emplace(id, patch).second, "Duplicate AIL instrument");
    }
    require(!bank.empty() && directory.remaining() == bank.size() * 14, "Bad AIL instrument table");
    return bank;
}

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

struct Channel {
    Byte program{};
    Byte volume{127};
    bool vibrato{};
    bool programmed{};
    int bend{};
};

struct Voice {
    const Patch* patch{};
    int prioritySlot{};
    Byte channel{};
    Byte key{};
    Byte velocity{};
    Byte high{};
};

// Translate the game's two-operator Miles scores once, away from the callback.
// The YM3812 implementation and its fractional clock live in Vortex Audio.
class Score {
public:
    // DEFAULT.CFG at 1Eh is 89 percent, the sequencer volume used in DOS.
    explicit Score(const Bank& instruments, bool reference = false, int initialVoice = 0)
        : bank(instruments), gain(reference ? 100u : 89u), restrictChannels(reference), next(initialVoice) {}

    Track compile(const Bytes& bytes) {
        Cursor stream(bytes);
        stream.tag("FORM");
        require(stream.big() == 14, "Bad XDIR length");
        stream.tag("XDIRINFO");
        require(stream.big() == 2 && stream.little(2) == 1, "Expected a single XMIDI sequence");
        stream.tag("CAT ");
        outerSize(stream);
        stream.tag("XMIDFORM");
        outerSize(stream);
        stream.tag("XMIDTIMB");
        const auto size = stream.big();
        const auto count = stream.little(2);
        require(size == 2 + count * 2, "Bad XMIDI timbre list");
        for (unsigned i = 0; i < count; ++i)
            require(bank.count(stream.little(2)) != 0, "Unresolved XMIDI timbre");

        stream.tag("EVNT");
        const auto eventSize = stream.big();
        require(eventSize <= stream.remaining() && stream.remaining() - eventSize <= (eventSize & 1),
                "Bad XMIDI event length");
        write(0x01, 0x20); // enable waveform selection
        write(0xbd, 0xc0); // AIL vibrato and tremolo depths, melodic mode
        while (true) {
            const Byte status = stream.read();
            if (status < 128) {
                advance(status);
            } else if (status == 0xff) {
                const auto meta = stream.read();
                const auto length = stream.variable();
                if (meta == 0x58) {
                    require(length == 4, "Bad XMIDI time signature");
                    meter = stream.read();
                    const auto denominator = stream.read();
                    require(meter && denominator <= 6, "Invalid XMIDI time signature");
                    stream.skip(2);
                    // AIL uses 1/16 us units and looks ahead one interval.
                    quantum = (133333u << denominator) >> 2;
                    phase = 0;
                    track.bars.push_back(tick);
                } else if (meta == 0x51) {
                    require(length == 3, "Bad XMIDI tempo");
                    const auto hi = stream.read(), mid = stream.read(), lo = stream.read();
                    tempo = (unsigned(hi) << 16) | (unsigned(mid) << 8) | lo;
                    require(tempo != 0, "Empty tempo");
                } else {
                    stream.skip(length);
                }
                if (meta == 0x2f) {
                    require(length == 0 &&
                                (stream.remaining() == 0 || (stream.remaining() == 1 && stream.read() == 0)),
                            "Bad XMIDI ending");
                    break;
                }
            } else {
                event(stream, status);
            }
        }
        require(!track.loop || track.loop->end > track.loop->start, "Missing XMIDI loop end");
        require(track.notes && tick, "Empty XMIDI track");
        for (int i = 0; i < slots; ++i)
            release(i);
        track.ticks = tick;
        track.nextVoice = next;
        return std::move(track);
    }

private:
    static constexpr int slots = 9;
    const Bank& bank;
    const unsigned gain;
    const bool restrictChannels;
    unsigned meter{4}, tempo{500000}, quantum{133333};
    std::uint64_t phase{};
    struct EndNote {
        unsigned tick;
        Byte channel, key;
    };
    std::vector<EndNote> endings;
    Track track;
    std::array<Channel, 16> channels{};
    std::array<Voice, slots> voices{};
    int next{};
    unsigned tick{};
    unsigned burst{};

    static void outerSize(Cursor& stream) {
        const auto size = stream.big();
        require(size == stream.remaining(), "Bad XMIDI container size");
    }

    void write(int reg, int value) {
        require(++burst <= FmSynth::capacity, "Excessive XMIDI register burst");
        track.writes.push_back({tick, Byte(reg), Byte(value)});
    }

    void release(int slot) {
        auto& voice = voices[slot];
        if (!voice.patch) return;
        write(0xb0 + slot, voice.high & 0x1f);
        voice = {};
    }

    void advance(unsigned ticks) {
        require(ticks <= tickHz * 600 - tick, "Overlong XMIDI track");
        while (ticks--) {
            ++tick;
            burst = 0;
            phase += quantum;
            const auto barLength = std::uint64_t(meter) * tempo * 16;
            if (phase >= barLength) {
                phase %= barLength;
                track.bars.push_back(tick);
            }
            for (const auto& end : endings) {
                if (end.tick == tick) noteOff(end.channel, end.key);
            }
            endings.erase(std::remove_if(endings.begin(), endings.end(),
                                         [&](const EndNote& end) { return end.tick <= tick; }),
                          endings.end());
        }
    }

    // AIL sends a Note Off by key. All overlapping occurrences on that
    // channel end together, even if one of the original voices was stolen.
    void noteOff(Byte channel, Byte key) {
        for (int i = 0; i < slots; ++i)
            if (voices[i].channel == channel && voices[i].key == key) release(i);
    }

    // SAMPLE.AD contains only two-operator instruments. Each active note
    // gets the lowest free virtual slot before selecting a physical voice.
    int freeSlot() const {
        std::array<bool, slots + 1> used{};
        for (const auto& voice : voices)
            if (voice.patch) used[voice.prioritySlot] = true;
        return int(std::find(used.begin(), used.end(), false) - used.begin());
    }

    // Circular assignment first. Under pressure prefer the least represented
    // MIDI channel, following the channel-count bias in AIL's Yamaha driver.
    int allocate() {
        std::array<unsigned, 16> active{};
        for (int n = 0; n < slots; ++n) {
            const int slot = (next + n) % slots;
            if (!voices[slot].patch) {
                next = (slot + 1) % slots;
                return slot;
            }
            ++active[voices[slot].channel];
        }
        int victim = 0;
        for (int n = 1; n < slots; ++n) {
            const auto a = active[voices[n].channel], b = active[voices[victim].channel];
            if (a > b || (a == b && voices[n].prioritySlot > voices[victim].prioritySlot)) victim = n;
        }
        release(victim);
        return victim;
    }

    static int operatorOffset(int slot) { return (slot / 3) * 8 + slot % 3; }

    void level(int slot) {
        const auto& voice = voices[slot];
        const auto& patch = *voice.patch;
        const int offset = operatorOffset(slot);
        const int velocity = 82 + 3 * (voice.velocity >> 3);
        int volume = (channels[voice.channel].volume * velocity) >> 7;
        if (volume) ++volume;
        const auto attenuate = [volume](int value) {
            return (value & 0xc0) | (63 - ((63 - (value & 63)) * volume / 127));
        };
        const int mod = patch.modulator[1];
        write(0x40 + offset, (patch.connection & 1) ? attenuate(mod) : mod);
        write(0x43 + offset, attenuate(patch.carrier[1]));
    }

    void pitch(int slot) {
        auto& voice = voices[slot];
        const auto transpose = int(voice.patch->note);
        const int note =
            voice.channel == 9 ? transpose : voice.key + (transpose > 127 ? transpose - 256 : transpose);
        // AIL quantizes a +/-12 semitone bend to sixteenths of a semitone.
        int units = (note - 12) * 16 + channels[voice.channel].bend;
        while (units < 0)
            units += 192;
        while (units >= 8 * 192)
            units -= 192;
        int block = units / 192 - 1;
        // Fitting the 192 AIL Yamaha frequency words gives the common
        // interval [689.7624,689.7675]. Its midpoint reconstructs all of them.
        const double number = 689.765 * std::exp2((units % 192) / 192.0);
        const bool higher = number >= 1024;
        int fnum = int(std::round(higher ? number * 0.5 : number));
        if (higher) ++block;
        if (block < 0) {
            fnum /= 2;
            ++block;
        }
        voice.high = Byte(0x20 | (block << 2) | (fnum >> 8));
        write(0xa0 + slot, fnum & 255);
        write(0xb0 + slot, voice.high);
    }

    void modulation(int slot) {
        const auto& voice = voices[slot];
        const int vibrato = channels[voice.channel].vibrato ? 0x40 : 0;
        const int offset = operatorOffset(slot);
        write(0x20 + offset, voice.patch->modulator[0] | vibrato);
        write(0x23 + offset, voice.patch->carrier[0] | vibrato);
    }

    void play(Byte ch, Byte key, Byte velocity, unsigned duration) {
        if (restrictChannels && (ch == 0 || ch > 9 || (ch != 9 && !channels[ch].programmed))) return;
        const auto id = ch == 9 ? 0x7f00u + key : channels[ch].program;
        const auto instrument = bank.find(id);
        require(instrument != bank.end(), "Missing AIL patch");
        ++track.notes;
        require(endings.size() < 256, "Excessive XMIDI polyphony");
        endings.push_back({tick + std::max(1u, duration), ch, key});
        const int prioritySlot = freeSlot();
        const int slot = allocate();
        const auto& patch = instrument->second;
        voices[slot] = {&patch, prioritySlot, ch, key, velocity, 0};
        const int offset = operatorOffset(slot);
        write(0xc0 + slot, patch.connection);
        modulation(slot);
        level(slot);
        write(0x60 + offset, patch.modulator[2]);
        write(0x63 + offset, patch.carrier[2]);
        write(0x80 + offset, patch.modulator[3]);
        write(0x83 + offset, patch.carrier[3]);
        write(0xe0 + offset, patch.modulator[4]);
        write(0xe3 + offset, patch.carrier[4]);
        pitch(slot);
    }

    void control(Byte ch, Byte cc, Byte value) {
        auto& channel = channels[ch];
        switch (cc) {
        case 1:
            channel.vibrato = value >= 64;
            break;
        case 7:
            channel.volume = Byte(std::min(127u, value * gain / 100));
            break;
        case 116:
            require(!track.loop && !value, "Unsupported XMIDI loop");
            track.loop = Loop{tick, track.writes.size(), 0};
            return;
        case 117:
            require(track.loop && !track.loop->end && value >= 64 && tick > track.loop->start,
                    "Bad XMIDI loop");
            track.loop->end = tick;
            track.loop->endCommand = track.writes.size();
            return;
        case 119:
            track.cue = tick;
            return;
        case 121:
            channel.bend = 0;
            channel.vibrato = false;
            break;
        case 123:
            break;
        default:
            return; // pan, chorus and reverb have no mono OPL2 equivalent
        }
        for (int i = 0; i < slots; ++i) {
            if (!voices[i].patch || voices[i].channel != ch) continue;
            if (cc == 1 || cc == 121) modulation(i);
            if (cc == 7) level(i);
            if (cc == 121) pitch(i);
            if (cc == 123) release(i);
        }
    }

    void event(Cursor& stream, Byte status) {
        const Byte ch = status & 15;
        const Byte first = stream.read();
        require(first < 128, "Bad MIDI data");
        if ((status >> 4) == 12) {
            channels[ch].program = first;
            channels[ch].programmed = true;
            return;
        }
        const Byte second = stream.read();
        require(second < 128, "Bad MIDI data");
        switch (status >> 4) {
        case 9: {
            const unsigned duration = stream.variable();
            if (second) {
                play(ch, first, second, duration);
            } else {
                noteOff(ch, first);
            }
            break;
        }
        case 11:
            control(ch, first, second);
            break;
        case 14: {
            const int wheel = ((second * 128 + first) >> 5) - 256;
            channels[ch].bend = int(std::floor((wheel * 12 + 8) / 16.0));
            for (int i = 0; i < slots; ++i) {
                if (voices[i].patch && voices[i].channel == ch) pitch(i);
            }
            break;
        }
        default:
            throw std::runtime_error("Unsupported XMIDI event");
        }
    }
};

std::string musicName(std::string name) {
    if (!name.empty() && name.find('.') == std::string::npos) name += ".XFM";
    return upper(std::move(name));
}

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

// Six native source rates share one logical Sound Blaster DMA channel.
// Mixer::replace is immediate even while paused. A release ramp via stopAll
// would defer clearing the voice until the next render callback.
struct DmaRate {
    Mixer mixer{{1, 0}};
    vortex::audio::OutputStream output;

    bool open(int rate, std::vector<Sample> samples, std::string& error) {
        mixer.setSamples(std::move(samples));
        return output.open(
            rate, 1.f,
            [](void* context, float* buffer, int frames) noexcept {
                static_cast<Mixer*>(context)->render(buffer, std::size_t(frames));
            },
            &mixer, error);
    }

    bool replace(std::optional<std::size_t> id, bool ifIdle = false) {
        bool started = false;
        output.withLock([&] {
            if (!ifIdle || !id || !mixer.playing(*id)) started = mixer.replace(id);
        });
        return started;
    }

    bool playing(std::size_t id) {
        bool active = false;
        output.withLock([&] { active = mixer.playing(id); });
        return active;
    }
};

struct Samples {
    std::map<int, std::vector<Sample>> byRate;
    std::map<std::string, std::pair<int, std::size_t>> index;
};

Samples loadEffects(const Data& data) {
    Samples result;
    for (const auto& name : data.names("VOC")) {
        try {
            auto effect = decodeVoc(data.get(name));
            auto& group = result.byRate[effect.rate];
            result.index.emplace(name, std::make_pair(effect.rate, group.size()));
            group.push_back(std::move(effect.sample));
        } catch (const std::runtime_error& error) {
            throw std::runtime_error(name + ": " + error.what());
        }
    }
    return result;
}

// SBFM keeps the round-robin cursor after LOGO releases its last note.
// Compile the opening separately so death and standalone playback keep
// their own starting state. No allocations or register remapping at mix time.
Track afterLogo(const Data& data, const Track& logo) {
    const Bank bank = decodeBank(data.get("SAMPLE.AD"));
    return Score(bank, false, logo.nextVoice).compile(data.get("INTRO.XFM"));
}

std::map<std::string, Track> loadTracks(const Data& data) {
    const Bank bank = decodeBank(data.get("SAMPLE.AD"));
    std::map<std::string, Track> tracks;
    for (const auto* ext : {"XFM", "XMI"}) {
        for (const auto& name : data.names(ext)) {
            try {
                tracks.emplace(name, Score(bank).compile(data.get(name)));
            } catch (const std::runtime_error& error) {
                throw std::runtime_error(name + ": " + error.what());
            }
        }
    }
    return tracks;
}
} // namespace

struct Audio::State {
    explicit State(const Data& data) : tracks(loadTracks(data)) {
        const auto logo = tracks.find("LOGO.XFM");
        if (logo != tracks.end() && tracks.count("INTRO.XFM")) opening = afterLogo(data, logo->second);
        auto effects = loadEffects(data);
        index = std::move(effects.index);
        std::string error;
        for (auto& group : effects.byRate) {
            auto& player = players[group.first];
            if (!player.open(group.first, std::move(group.second), error)) {
                std::cerr << "Effects " << group.first << " Hz: " << error << '\n';
                effectsReady = false;
            }
        }
        if (!output.open(FmSynth::sampleRate, 1.f, produce, this, error))
            std::cerr << "Music: " << error << '\n';
    }

    static void produce(void* context, float* buffer, int frames) noexcept {
        auto& self = *static_cast<State*>(context);
        if (!self.playback) {
            std::fill_n(buffer, frames, 0.f);
            return;
        }
        // The DOS game polls AIL_measure_count. Bound our polling delay to
        // 64 samples (1.3 ms) during the wait, then return to full blocks.
        while (frames > 0) {
            const int count = self.queued ? std::min(frames, 64) : frames;
            self.playback->render(buffer, std::size_t(count));
            if (self.queued && self.playback->bar() != self.bar) {
                self.playback.swap(self.standby);
                self.queued = false;
            }
            frames -= count;
            buffer += count;
        }
    }

    bool effectsReady{true};
    std::map<std::string, Track> tracks;
    std::optional<Track> opening;
    std::map<int, DmaRate> players;
    std::map<std::string, std::pair<int, std::size_t>> index;
    std::string current;
    std::string walk;
    DmaRate* lastPlayer{};
    bool paused{};
    bool queued{};
    unsigned bar{};
    std::unique_ptr<Playback> menu;
    std::unique_ptr<Playback> standby;
    std::unique_ptr<Playback> playback;
    vortex::audio::OutputStream output; // stop callback before destroying producer or score
};

Audio::Audio(const Data& data) : state(std::make_unique<State>(data)) {}
Audio::~Audio() = default;

bool Audio::ready() const {
    return state->effectsReady && state->output.ready();
}

bool Audio::music(std::string name) {
    name = musicName(std::move(name));
    if (!state->output.ready()) return false;
    if (state->current == name) return true;
    std::unique_ptr<Playback> next;
    const bool combat = name.rfind("COMBAT_", 0) == 0;
    const bool suspend = combat && state->current.rfind("WALK_", 0) == 0;
    const bool resume = !name.empty() && name == state->walk;
    if (!resume && !name.empty()) {
        const auto it = state->tracks.find(name);
        if (it == state->tracks.end()) return false;
        const bool fullLogo = name == "INTRO.XFM" && state->current == "LOGO.XFM" && state->opening &&
                              musicTicks() >= state->tracks.at("LOGO.XFM").ticks;
        next = std::make_unique<Playback>(fullLogo ? *state->opening : it->second);
    }
    // No construction or destruction on the audio thread. While in combat
    // standby holds the frozen WALK synthesizer, including its FM envelope.
    std::unique_ptr<Playback> retired;
    if (!state->output.withLock([&] {
            if (suspend && state->queued) {
                // A new threat arrived during the wait to leave combat.
                // Keep the original WALK state, already in standby.
                state->playback.swap(next);
                state->queued = false;
                return;
            }
            if (combat && !state->walk.empty()) {
                // A second COMBAT selection replaces the first, not WALK.
                if (state->queued)
                    state->standby.swap(next);
                else
                    state->playback.swap(next);
                return;
            }
            if (resume && state->queued) {
                // WALK was requested again before COMBAT began.
                state->standby.swap(retired);
                state->queued = false;
                return;
            }
            if (!resume) {
                state->standby.swap(retired);
                state->standby.swap(next);
            }
            state->queued = (suspend || resume) && !state->paused;
            if (state->queued) {
                state->bar = state->playback->bar();
            } else {
                state->playback.swap(state->standby);
                if (!suspend) state->standby.swap(next);
            }
        }))
        return false;
    if (suspend)
        state->walk = state->current;
    else if (!combat)
        state->walk.clear();
    state->current = std::move(name);
    return true;
}

void Audio::suspendMenuMusic() {
    if (!state->menu && state->current == "INTRO.XFM" &&
        state->output.withLock([&] { state->menu.swap(state->playback); })) {
        state->current.clear();
    } else {
        music("");
    }
}

void Audio::resumeMenuMusic() {
    if (!state->menu) {
        music("INTRO");
        return;
    }
    if (state->output.withLock([&] { state->playback.swap(state->menu); })) {
        state->menu.reset();
        state->current = "INTRO.XFM";
    }
}

unsigned Audio::musicTicks() const {
    unsigned tick = 0;
    state->output.withLock([&] {
        if (state->playback) tick = state->playback->position();
    });
    return tick;
}

bool Audio::takeMusicCue() {
    bool cue = false;
    state->output.withLock([&] { cue = state->playback && state->playback->takeCue(); });
    return cue;
}

void Audio::fadeMusic() {
    state->output.withLock([&] {
        if (state->playback) state->playback->fade();
    });
}

bool Audio::sound(std::string name) {
    return effect(std::move(name), false);
}

void Audio::navigation(const char* name) {
    // Replace the single DOS voice first. While paused, enable only the
    // selected effects stream and leave the score at its saved position.
    if (sound(name) && state->paused) state->lastPlayer->output.pause(false);
}

void Audio::stopSound() {
    if (state->lastPlayer) state->lastPlayer->replace({});
}

bool Audio::shot(std::string name) {
    return effect(std::move(name), true);
}

bool Audio::playing(std::string name) const {
    if (name.find('.') == std::string::npos) name += ".VOC";
    const auto found = state->index.find(upper(std::move(name)));
    if (found == state->index.end()) return false;
    const auto [rate, id] = found->second;
    return state->players.at(rate).playing(id);
}

std::uint64_t Audio::soundFrames(std::string name) const {
    if (name.find('.') == std::string::npos) name += ".VOC";
    const auto found = state->index.find(upper(std::move(name)));
    if (found == state->index.end()) return 0;
    const auto id = found->second.second;
    auto& player = state->players.at(found->second.first);
    std::uint64_t consumed = 0;
    player.output.withLock([&] {
        if (const auto stats = player.mixer.statistics(id)) consumed = stats->sourceFrames;
    });
    return consumed;
}

bool Audio::effect(std::string name, bool weapon) {
    if (name.find('.') == std::string::npos) name += ".VOC";
    const auto found = state->index.find(upper(std::move(name)));
    if (found == state->index.end()) return false;
    const auto [rate, id] = found->second;
    auto& player = state->players.at(rate);
    const auto& file = found->first;
    // 5110h compares the active ID with the weapon's base ID (7) before
    // 5124h substitutes VTECLOW (40). Low power can retrigger itself.
    if (weapon && file == "VTECLOW.VOC" && playing("VTEC")) return false;
    // The DOS weapon record's byte 52h suppresses a retrigger on five guns.
    // The same samples triggered by movie frame callbacks always restart.
    const bool suppress = weapon && (file == "UZI.VOC" || file == "M16.VOC" || file == "AK47.VOC" ||
                                     file == "HK95.VOC" || file == "VTEC.VOC");
    if (state->lastPlayer && state->lastPlayer != &player) state->lastPlayer->replace({});
    state->lastPlayer = &player;
    return player.replace(id, suppress);
}

void Audio::pause(bool paused) {
    state->paused = paused;
    state->output.pause(paused);
    for (auto& group : state->players)
        group.second.output.pause(paused);
}

void Audio::volume(float music, float sfx) {
    state->output.setGain(std::clamp(music, 0.f, 1.f));
    for (auto& group : state->players)
        group.second.output.setGain(std::clamp(sfx, 0.f, 1.f));
}

AudioProbe probeMusic(const Data& data, std::string name, unsigned seconds) {
    const auto bank = decodeBank(data.get("SAMPLE.AD"));
    return measure(Score(bank).compile(data.get(musicName(std::move(name)))), seconds);
}

std::vector<MusicWrite> referenceMusic(const Data& data, std::string name) {
    const auto bank = decodeBank(data.get("SAMPLE.AD"));
    return Score(bank, true).compile(data.get(musicName(std::move(name)))).writes;
}

std::vector<MusicWrite> openingMusic(const Data& data) {
    const auto bank = decodeBank(data.get("SAMPLE.AD"));
    return afterLogo(data, Score(bank).compile(data.get("LOGO.XFM"))).writes;
}

void validateAudio(const Data& data) {
    const auto effects = loadEffects(data);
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
    require(decodeBank(data.get("SAMPLE.AD")).size() == 233, "Bad SAMPLE.AD");
    require(decodeBank(data.get("SAMPLE.OPL")).size() == 162, "Bad SAMPLE.OPL");
    const auto tracks = loadTracks(data);
    require(tracks.size() == 28, "Expected 14 XMI and 14 XFM tracks");
    for (const auto& item : tracks) {
        const auto probe = measure(item.second);
        if (probe.peak <= 0.0001f || probe.energy <= 0.001)
            throw std::runtime_error("Silent AIL track: " + item.first);
    }
}
} // namespace tr
