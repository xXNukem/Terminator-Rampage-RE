#include "audio/audio.h"
#include "assets/data.h"

#include <array>
#include <chrono>
#include <cstdlib>
#include <stdexcept>
#include <thread>

namespace tr {
namespace {
void checkAudio(bool condition) {
    if (!condition) throw std::runtime_error("Audio regression");
}

// FNV-1a of key-on states decoded independently from DOSBox-X DRO v2
// captures. One physical voice, block/F-number, ten operator bytes and
// feedback/connection per attack. See docs/fidelity/audio.md.
struct Reference {
    const char* name;
    unsigned attacks, first, last;
    std::uint32_t fingerprint;
};
constexpr Reference recorded[] = {
    {"COMBAT_1.XFM", 455, 15, 3481, 0x06cbbb4eu}, {"COMBAT_1.XMI", 199, 15, 3440, 0x65544a45u},
    {"COMBAT_2.XFM", 484, 15, 3481, 0xe1bd56bcu}, {"COMBAT_2.XMI", 463, 15, 3481, 0x4cfaaebcu},
    {"COMBAT_3.XFM", 408, 15, 3640, 0x08f0516cu}, {"COMBAT_3.XMI", 278, 15, 3626, 0xadbbfc91u},
    {"COMBAT_4.XFM", 381, 15, 3467, 0x55c0ff25u}, {"COMBAT_4.XMI", 253, 15, 3467, 0x4d6e48a5u},
    {"INTRO.XFM", 1645, 14, 11325, 0xfaf50960u},  {"INTRO.XMI", 1645, 15, 11325, 0x68ab4c92u},
    {"LOGO.XFM", 102, 0, 839, 0x86722479u},       {"LOGO.XMI", 88, 0, 839, 0x28f9a647u},
    {"WALK_1.XFM", 252, 15, 13964, 0x9fe0e715u},  {"WALK_1.XMI", 251, 15, 13964, 0xfc4483c7u},
    {"WALK_2.XFM", 1409, 15, 14409, 0x25654a00u}, {"WALK_2.XMI", 1407, 14, 14409, 0x6f7b6a1du},
    {"WALK_3.XFM", 1238, 15, 14396, 0xf35826f7u}, {"WALK_3.XMI", 1233, 15, 14396, 0x90f52141u},
    {"WALK_4.XFM", 2351, 15, 13908, 0x4cbd14b2u}, {"WALK_4.XMI", 1564, 15, 13908, 0x32cd8620u},
    {"WALK_5.XFM", 2223, 15, 16589, 0x1315ca0bu}, {"WALK_5.XMI", 1460, 89, 16589, 0xb24fa579u},
    {"WALK_6.XFM", 554, 15, 14384, 0x43d16251u},  {"WALK_6.XMI", 517, 224, 14384, 0x8fa826e6u},
    {"WALK_7.XFM", 890, 15, 7121, 0x9ce123b0u},   {"WALK_7.XMI", 890, 15, 7121, 0x0df5303cu},
    {"WIN.XFM", 1172, 14, 10023, 0x5c4a27a5u},    {"WIN.XMI", 1611, 14, 10023, 0xbb10e9f1u},
};
void checkReference(const std::vector<MusicWrite>& trace, const Reference& expected) {
    std::array<std::uint8_t, 256> reg{};
    std::uint32_t hash = 2166136261u;
    const auto feed = [&](int value) {
        hash = (hash ^ std::uint32_t(value)) * 16777619u;
    };
    unsigned attacks = 0, last = 0;
    for (const auto& event : trace) {
        const auto previous = reg[event.reg];
        reg[event.reg] = event.value;
        if (event.reg < 0xb0 || event.reg > 0xb8 || (previous & 32) || !(event.value & 32)) continue;
        if (attacks++ == 0) checkAudio(event.tick == expected.first);
        last = event.tick;
        const int voice = event.reg - 0xb0;
        feed(voice);
        feed(event.value & 31);
        feed(reg[0xa0 + voice]);
        const int offset = (voice / 3) * 8 + voice % 3;
        for (int base : {0x20, 0x40, 0x60, 0x80, 0xe0}) {
            feed(reg[base + offset]);
            feed(reg[base + offset + 3]);
        }
        feed(reg[0xc0 + voice]);
    }
    if (attacks != expected.attacks || last != expected.last || hash != expected.fingerprint)
        throw std::runtime_error(std::string("FM differs from SBFM.ADV: ") + expected.name);
}

// NODESHOT is 3240 mono PCM frames. The mixer counts source frames before
// SDL resampling. A restart on resume would consume more than 3240.
void checkVoicePause(Audio& audio) {
    using namespace std::chrono;
    constexpr auto name = "NODESHOT";
    constexpr unsigned frames = 3240;
    const auto before = audio.soundFrames(name);
    checkAudio(audio.sound(name));
    const auto end = steady_clock::now() + seconds(3);
    while (audio.soundFrames(name) < before + frames / 3 && steady_clock::now() < end)
        std::this_thread::sleep_for(milliseconds(4));
    audio.pause(true);
    const auto middle = audio.soundFrames(name);
    checkAudio(middle >= before + frames / 3 && middle < before + frames);
    std::this_thread::sleep_for(milliseconds(75));
    checkAudio(audio.soundFrames(name) == middle && audio.playing(name));
    audio.pause(false);
    while (audio.playing(name) && steady_clock::now() < end)
        std::this_thread::sleep_for(milliseconds(4));
    checkAudio(!audio.playing(name) && audio.soundFrames(name) == before + frames);
}

void waitForPlayback(const Audio& player) {
    using namespace std::chrono;
    const auto end = steady_clock::now() + seconds(3);
    while (player.musicTicks() < 5 && steady_clock::now() < end)
        std::this_thread::sleep_for(milliseconds(5));
    checkAudio(player.musicTicks() >= 5);
}

void checkMenuResume(Audio& audio) {
    checkAudio(audio.music("INTRO"));
    waitForPlayback(audio);
    audio.pause(true);
    const auto previous = audio.musicTicks();
    audio.suspendMenuMusic();
    checkAudio(audio.musicTicks() == 0);
    checkAudio(audio.music("WIN") && audio.music("INTRO"));
    checkAudio(audio.musicTicks() == 0);
    audio.resumeMenuMusic();
    checkAudio(audio.musicTicks() == previous);
    audio.suspendMenuMusic();
    checkAudio(audio.music("LOGO"));
    audio.resumeMenuMusic();
    checkAudio(audio.musicTicks() == previous);
    audio.pause(false);
}
}

void testAudio(const Data& data) {
    validateAudio(data);
    for (const auto& reference : recorded)
        checkReference(referenceMusic(data, reference.name), reference);
    // Independent full opening capture from the game at its default 89% gain.
    checkReference(openingMusic(data), {"LOGO -> INTRO.XFM", 1645, 14, 11325, 0x9bd498dfu});
    checkAudio(data.names("XFM").size() == 14 && data.names("XMI").size() == 14);
    const auto logo = probeMusic(data, "logo");
    const auto midi = probeMusic(data, "LOGO.XMI");
    checkAudio(logo.notes == 102 && logo.ticks == 1084 && !logo.loopEnd);
    checkAudio(midi.notes == 100 && midi.ticks == 959 && !midi.loopEnd);
    // At 512 RTC edges DOS has accumulated 1,999,872 us, 48 us short of tick 240.
    checkAudio(logo.position == 239 && midi.position == 239);
    checkAudio(logo.missedInterrupts == 0 && midi.missedInterrupts == 0);
    checkAudio(logo.energy > 0 && midi.energy > 0 && logo.energy != midi.energy);
    checkAudio(logo.energy == probeMusic(data, "LOGO.XFM").energy);
    // PIT trace: chords at ticks 1019, 1040 and 1082 each lose one RTC request.
    const auto intro = probeMusic(data, "INTRO", 10);
    checkAudio(intro.position == 1198 && intro.missedInterrupts == 3);
    const auto combat = probeMusic(data, "combat_1", 31);
    checkAudio(combat.loopBegin == 14 && combat.loopEnd == 3494);
    checkAudio(combat.callbacks == 1 && combat.cue == 3277);
    checkAudio(combat.position == 239 && combat.missedInterrupts == 0);
    const auto victory = probeMusic(data, "WIN");
    checkAudio(victory.loopBegin == 3783 && victory.loopEnd == 10148);

    if (std::getenv("TR_AUDIO_FULL")) {
        for (auto extension : {"XMI", "XFM"}) {
            for (const auto& name : data.names(extension)) {
                const auto seconds = probeMusic(data, name).ticks / 120 + 2;
                const auto full = probeMusic(data, name, seconds);
                const auto ticks = (256 * seconds - full.missedInterrupts) * 3906 / 8333;
                const auto end = full.loopEnd ? ticks - (full.loopEnd - full.loopBegin) : full.ticks;
                checkAudio(full.position == end && full.callbacks == (full.cue ? 1u : 0u));
                if (name == "INTRO.XFM") checkAudio(full.missedInterrupts == 41 && full.position == 183);
                if (name == "WALK_4.XFM") checkAudio(full.missedInterrupts == 4);
                checkAudio(full.energy > 0.001 && full.peak > 0.0001f);
            }
        }
    }

    // In CTest select SDL_AUDIO_DRIVER=dummy. Exercise actual asynchronous
    // producer advancement, failure isolation and replacement while paused.
    Audio audio(data);
    checkAudio(audio.ready());
    audio.volume(0.7f, 0.6f);
    checkVoicePause(audio);
    checkMenuResume(audio);
    checkAudio(audio.music("walk_3") && audio.sound("pickup"));
    waitForPlayback(audio);
    audio.pause(true);
    std::string last;
    for (const auto& effect : data.names("VOC")) {
        checkAudio(audio.sound(effect) && audio.playing(effect));
        if (!last.empty()) checkAudio(!audio.playing(last));
        last = effect;
    }
    checkAudio(audio.shot("AK47") && !audio.shot("ak47.voc"));
    checkAudio(audio.sound("AK47") && audio.playing("AK47"));
    for (auto file : {"UZI", "M16", "HK95", "VTEC"})
        checkAudio(audio.shot(file) && !audio.shot(file));
    checkAudio(!audio.shot("VTECLOW") && audio.playing("VTEC"));
    checkAudio(audio.sound("VTECLOW") && audio.shot("VTECLOW") && audio.shot("VTEC"));
    checkAudio(audio.shot("45") && audio.shot("45") && audio.shot("M30") && audio.shot("M30"));
    checkAudio(audio.shot("SPAS") && audio.shot("SPAS") && !audio.playing("AK47"));
    checkAudio(!audio.sound("missing") && audio.playing("SPAS"));
    checkAudio(audio.sound("VTECDONE") && audio.playing("VTECDONE"));
    audio.stopSound();
    checkAudio(!audio.playing("VTECDONE"));
    const auto previous = audio.musicTicks();
    checkAudio(!audio.music("unknown") && !audio.sound("missing"));
    checkAudio(audio.music("WALK_3.XFM") && audio.musicTicks() == previous);
    checkAudio(audio.music("COMBAT_1") && audio.musicTicks() == 0);
    std::this_thread::sleep_for(std::chrono::milliseconds(55));
    checkAudio(audio.musicTicks() == 0 && !audio.takeMusicCue());
    checkAudio(audio.music("walk_3") && audio.musicTicks() == previous);
    checkAudio(audio.music("combat_2") && audio.musicTicks() == 0);
    checkAudio(audio.music("combat_4") && audio.musicTicks() == 0);
    checkAudio(audio.music("walk_3") && audio.musicTicks() == previous);
    checkAudio(audio.music("combat_2") && audio.musicTicks() == 0);
    audio.pause(false);
    waitForPlayback(audio);
    checkAudio(audio.music("") && audio.musicTicks() == 0);

    if (std::getenv("TR_AUDIO_FULL")) {
        // WALK_1 enters its 4/4 passage at tick 14, then 240 ticks per bar.
        using namespace std::chrono;
        checkAudio(audio.music("walk_1"));
        auto deadline = steady_clock::now() + seconds(4);
        while (audio.musicTicks() < 60 && steady_clock::now() < deadline)
            std::this_thread::sleep_for(milliseconds(4));
        const auto tick = audio.musicTicks();
        checkAudio(tick >= 60 && tick < 200);
        checkAudio(audio.music("combat_2") && audio.musicTicks() >= tick);
        while (audio.musicTicks() >= tick && steady_clock::now() < deadline)
            std::this_thread::sleep_for(milliseconds(4));
        checkAudio(audio.musicTicks() < tick);
        audio.pause(true);
        checkAudio(audio.music("walk_1"));
        checkAudio(audio.musicTicks() >= 253 && audio.musicTicks() <= 255);
    }
}
}
