#include "audio/resources.h"
#include <vortex/audio/fm.h>
#include <vortex/core/rational_time.h>

#include <algorithm>
#include <array>
#include <cmath>
namespace tr::ail {
namespace {
using vortex::audio::FmSynth;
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

} // namespace

Track compileTrack(const Data& data, const Bank& bank, std::string name, bool reference, int initial) {
    return Score(bank, reference, initial).compile(data.get(musicName(std::move(name))));
}

// SBFM keeps the round-robin cursor after LOGO releases its last note.
// Compile the opening separately so death and standalone playback keep
// their own starting state. No allocations or register remapping at mix time.
Track afterLogo(const Data& data, const Bank& bank, const Track& logo) {
    return compileTrack(data, bank, "INTRO", false, logo.nextVoice);
}

std::map<std::string, Track> loadTracks(const Data& data, const Bank& bank) {
    std::map<std::string, Track> tracks;
    for (const auto* ext : {"XFM", "XMI"}) {
        for (const auto& name : data.names(ext)) {
            try {
                tracks.emplace(name, compileTrack(data, bank, name));
            } catch (const std::runtime_error& error) {
                throw std::runtime_error(name + ": " + error.what());
            }
        }
    }
    return tracks;
}
} // namespace tr::ail
