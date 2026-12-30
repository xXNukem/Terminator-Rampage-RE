#pragma once

#include <memory>
#include <vector>
#include <cstdint>
#include <string>

namespace tr {
class Data;

// Owns the cached banks, FM state and SDL output. Call from the main thread.
class Audio {
public:
    explicit Audio(const Data& data);
    ~Audio();
    bool ready() const;
    // A bare basename selects XFM. An empty name stops playback.
    bool music(std::string name);
    // Preserve the menu's FM playback while a gallery clip owns the stream.
    void suspendMenuMusic();
    void resumeMenuMusic();
    bool sound(std::string name);
    void navigation(const char* effect);
    void stopSound();
    void fadeMusic();            // DOS two-second logo fade
    bool shot(std::string name); // player fire uses the weapon record's retrigger bit
    bool playing(std::string name) const;
    // Cumulative mono PCM frames consumed for this file, including prior starts.
    std::uint64_t soundFrames(std::string name) const;
    unsigned musicTicks() const; // XMIDI intervals (nominally 120 Hz), 0 when stopped
    bool takeMusicCue();         // consume a pending Miles controller 119 callback
    void pause(bool paused);
    void volume(float music, float sfx); // linear [0,1]
private:
    bool effect(std::string name, bool weapon);
    struct State;
    std::unique_ptr<State> state;
};

struct AudioProbe {
    unsigned notes{}, ticks{}, loopBegin{}, loopEnd{}, cue{};
    unsigned position{}, callbacks{}, missedInterrupts{};
    float peak{};
    double energy{};
};

// Parse the full track and measure 1..600 seconds on the same FM path.
AudioProbe probeMusic(const Data& data, std::string name, unsigned seconds = 2);

struct MusicWrite {
    unsigned tick;
    std::uint8_t reg, value;
};

// Offline register trace for comparison with AIL 2 XPLAY and SBFM.ADV.
// The driver ignores channel 1, channels above 10 and unassigned patches.
std::vector<MusicWrite> referenceMusic(const Data&, std::string name);

// In-game INTRO.XFM at the default gain, following a complete LOGO.XFM.
std::vector<MusicWrite> openingMusic(const Data&);

// Validate and synthesize offline. Throws on malformed or silent resources.
void validateAudio(const Data& data);
}
