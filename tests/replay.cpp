#include "persistence/save.h"
#include "audio/audio.h"
#include "ui/hud.h"
#include "render/scene.h"
#include "simulation/dos_angles.h"
#include "simulation/random.h"

#include <vortex/core/frame_sequence.h>
#include <vortex/platform/sdl_presentation.h>
#ifdef TR_GPU
#include <vortex/gpu/presenter.h>
#endif

#include <SDL3/SDL.h>
#include <algorithm>
#include <array>
#include <chrono>
#include <cstdint>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <stdexcept>
#include <system_error>
#include <vector>

namespace tr {
namespace {
namespace fs = std::filesystem;
namespace v = vortex::presentation;

void require(bool ok, const char* message) {
    if (!ok) throw std::runtime_error(message);
}

struct Slot {
    fs::path file = fs::temp_directory_path() /
                    ("tr5-replay-" +
                     std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()) + ".sav");
    Bytes snapshot(const Game& game) const {
        save(game, file);
        std::ifstream input(file, std::ios::binary);
        require(bool(input), "Unreadable replay snapshot");
        return Bytes(std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>());
    }
    ~Slot() {
        std::error_code ec;
        fs::remove(file, ec);
    }
};

void queue(const std::vector<Level>& levels, const Slot& slot) {
    struct Reference {
        std::uint32_t seed;
        std::uint32_t hash;
    };
    // Whole-stream fingerprints from 7D24h + 7C10h. The independent
    // sequential oracle also compares every output and both half pages.
    constexpr Reference references[] = {
        {1993, 0x6632c5efu}, {1541749, 0x26c14d2cu}, {1, 0x2d8424f4u}, {1573039, 0x9d3fc0edu}};
    require(dosRandom::biosSeed(0) == 1 && dosRandom::biosSeed(3600000000ull) == 65543,
            "BIOS local time conversion");
    for (const auto& reference : references) {
        State state;
        state.randomSeed = state.random = reference.seed;
        std::uint32_t hash = 2166136261u;
        std::uint32_t next = reference.seed;
        std::array<std::uint32_t, 512> table{};
        for (auto& entry : table)
            entry = (next *= 0x006d002du);
        for (unsigned i = 0; i < 131072; ++i) {
            auto expected = table[i % 512];
            if (i % 512 == 511) {
                for (int j = 0; j < 256; ++j)
                    table[j] = (next *= 0x006d002du);
                expected = next;
            }
            const auto word = dosRandom::advance(state.random, state.randomDraws, state.randomSeed);
            if (word != expected >> 16 || state.random != expected)
                throw std::runtime_error("First random divergence at " + std::to_string(i + 1));
            hash = (hash ^ word) * 16777619u;
        }
        require(hash == reference.hash, "Unicorn trace mismatch");
    }
    Game original(levels), restored(levels);
    auto& s = original.state;
    s.startRandom(1541748);
    require(s.randomDraws == 1 && s.randomSeed == 1541749, "Initial game cursor");
    original.lampOrigin.x += .25;
    original.floor().actors.at(0).viewDirection = -3;
    original.floor().actors.at(0).flightHeading = 511;
    original.floor().actors.at(0).sighted = true;
    s.pursuit = {1, 2, 3, 7, true, 0x80000001u, 0xaabbccddu};
    original.impactLight({16.5, 28.5}, 1000, 12);
    original.impactLight({16.5, 29.5}, 300, 18);
    for (unsigned n : {255u, 256u, 511u, 512u, 513u, 1023u, 1024u, 1025u, 2048u, 4096u, 8192u, 16384u, 65536u,
                       131072u, dosRandom::period - 1, dosRandom::period + 511}) {
        s.randomDraws = n;
        s.random = dosRandom::stateAt(n, s.randomSeed);
        const auto before = slot.snapshot(original);
        load(restored, slot.file);
        require(before.at(4) == 4 && slot.snapshot(restored) == before &&
                    original.lampOrigin.x == restored.lampOrigin.x && restored.state.impacts.size() == 2 &&
                    restored.state.impacts.back().radius == 300 &&
                    restored.state.impacts.back().ticks == 18 * cycleTicks &&
                    restored.floor().actors[0].viewDirection == -3,
                "Noncanonical saved clock, light or pose");
        auto& after = restored.state;
        const auto word = dosRandom::advance(after.random, after.randomDraws, after.randomSeed);
        const auto position = n == dosRandom::period + 511 ? 512u : n + 1;
        require(after.randomDraws == position && word == dosRandom::stateAt(position, 1541749) >> 16,
                "Restored DOS generator lost the next word");
    }
}

constexpr unsigned duration = 114;
void begin(Game& game) {
    game.state.startRandom(1541749);
    game.state.player.pose = {{6976. / 128., 4416. / 128.}, 0};
    game.rebuild();
}
Input command(unsigned tick) {
    Input input;
    input.fire = tick % 22 == 0;
    input.turn = tick < 50 ? .003 : -.002;
    input.right = tick > 67 ? .5 : 0.;
    return input;
}
}

void testReplay(const Data& data) {
    auto levels = loadLevels(data);
    Slot slot;
    queue(levels, slot);
    Game reference(levels, 13);
    begin(reference);
    std::vector<Bytes> states;
    for (unsigned t = 0; t < duration; ++t) {
        reference.tick(command(t));
        if (t == 28 || t == 65 || t == duration - 1) states.push_back(slot.snapshot(reference));
    }
    require(reference.state.player.shots && reference.state.randomDraws > 4, "Replay did not reach combat");
    require(SDL_Init(SDL_INIT_VIDEO), "Replay video");
    struct Quit {
        ~Quit() { SDL_Quit(); }
    } quit;
    bool gpu = false;
    v::Display display;
#if defined(TR_GPU) && defined(__APPLE__)
    gpu = std::getenv("TR_REPLAY_METAL") != nullptr;
    if (gpu)
        require(display.open(
                    {"Replay", 320, 200, SDL_WINDOW_HIDDEN},
                    [](SDL_Window* w) { return vortex::gpu::createPresenter(w, SDL_GPU_SHADERFORMAT_MSL); }),
                "Replay Metal");
#endif
    if (!gpu) require(display.openSurface(320, 200), "Replay software");
    Art art(data);
    Audio audio(data);
    auto* out = display.renderer();
    Hud hud(art, out);
    for (int fps : {30, 60, 120, 0}) {
        Scene scene(data, art, out);
        Game game(levels, 13);
        begin(game);
        audio.music("WALK_4");
        vortex::FixedFrameClock clock;
        unsigned frames = 0, index = 0;
        auto previous = SDL_GetTicksNS();
        double fraction = 0.;
        while (game.state.ticks < duration) {
            const auto now = SDL_GetTicksNS();
            const auto dt = fps ? 1. / fps : std::min(.2, double(now - previous) * 1e-9);
            previous = now;
            const auto count = clock.take(dt, 1. / tickRate);
            fraction = std::clamp(fraction + dt * tickRate - double(count), 0., 1.);
            for (std::uint64_t t = 0; t < count && game.state.ticks < duration; ++t) {
                const auto tick = game.state.ticks;
                game.tick(command(tick));
                for (const auto& sound : game.sounds)
                    audio.sound(sound);
                if (tick == 28 || tick == 65 || tick == duration - 1) {
                    const auto recorded = slot.snapshot(game);
                    if (recorded != states.at(index++))
                        throw std::runtime_error("Replay diverged at tick " + std::to_string(tick + 1));
                    if (tick < duration - 1) load(game, slot.file);
                }
            }
            auto* frame = scene.draw(game, game.camera(fraction), 320, 200, 90,
                                     gpu ? v::Backend::GPU : v::Backend::CPU);
            require(frame && scene.device() == gpu && SDL_RenderTexture(out, frame, nullptr, nullptr),
                    "Replay renderer");
            hud.draw(game, 0);
            require(SDL_RenderPresent(out), "Replay presentation");
            ++frames;
        }
        require(slot.snapshot(game) == states.back(), "Rendering consumed simulation state");
        std::cout << "Replay " << fps << " frames " << frames << " steps " << game.state.ticks << " queue "
                  << game.state.randomDraws << " snapshots " << index << '\n';
    }
}
}
