#include "audio/playback.h"
#include <vortex/audio/sdl_player.h>
#include <iostream>
#include <memory>
namespace tr {
namespace {
using ail::musicName;
using ail::Playback;
using ail::Track;
using vortex::audio::FmSynth;
using vortex::audio::Mixer;
using vortex::audio::Sample;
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

} // namespace

struct Audio::State {
    explicit State(const Data& data) {
        const auto bank = ail::decodeBank(data.get("SAMPLE.AD"));
        tracks = ail::loadTracks(data, bank);
        const auto logo = tracks.find("LOGO.XFM");
        if (logo != tracks.end() && tracks.count("INTRO.XFM"))
            opening = ail::afterLogo(data, bank, logo->second);
        auto effects = ail::loadEffects(data);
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

    auto findEffect(std::string name) const {
        if (name.find('.') == std::string::npos) name += ".VOC";
        return index.find(upper(std::move(name)));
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
    const auto found = state->findEffect(std::move(name));
    if (found == state->index.end()) return false;
    const auto [rate, id] = found->second;
    return state->players.at(rate).playing(id);
}

std::uint64_t Audio::soundFrames(std::string name) const {
    const auto found = state->findEffect(std::move(name));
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
    const auto found = state->findEffect(std::move(name));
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

} // namespace tr
