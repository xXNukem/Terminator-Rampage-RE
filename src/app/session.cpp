#include "app/session.h"
#include "app/benchmark.h"
#include "vortex_logo.h"
#ifdef TR_GPU
#include <vortex/gpu/presenter.h>
#endif
#include <algorithm>
#include <iostream>

namespace tr {
namespace {
constexpr const char* title = "The Terminator: Rampage RE";
void open(video::Display& display, const Options& options) {
    const auto& s = options.settings;
    if (options.headless) {
        check(display.openSurface(s.width, s.height));
        return;
    }
    SDL_WindowFlags flags = SDL_WINDOW_RESIZABLE;
    if (options.highDpi) flags |= SDL_WINDOW_HIGH_PIXEL_DENSITY;
    const video::WindowOptions window{title, s.width, s.height, flags};
#ifdef TR_GPU
    if (!display.open(window, [](SDL_Window* w) {
#ifdef __APPLE__
            return vortex::gpu::createPresenter(w, SDL_GPU_SHADERFORMAT_MSL);
#else
        return vortex::gpu::createPresenter(w,SDL_GPU_SHADERFORMAT_SPIRV|SDL_GPU_SHADERFORMAT_DXIL);
#endif
        })) {
        std::cerr << "GPU presenter unavailable: " << SDL_GetError() << '\n';
        check(display.open(window));
    }
#else
    check(display.open(window));
#endif
    std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)> icon(
        SDL_LoadPNG_IO(SDL_IOFromConstMem(iconPng, sizeof iconPng), true), SDL_DestroySurface);
    if (!icon || !SDL_SetWindowIcon(display.window(), icon.get()))
        std::cerr << "Window icon: " << SDL_GetError() << '\n';
    if (s.fullscreen) check(SDL_SetWindowFullscreen(display.window(), true));
    if (options.highDpi)
        std::cout << "SDL pixel density " << SDL_GetWindowPixelDensity(display.window()) << "\n";
    if (!SDL_SetRenderVSync(display.renderer(), options.benchmark && !options.limited ? 0 : int(s.sync)))
        std::cerr << "VSync: " << SDL_GetError() << '\n';
}
void capture(SDL_Renderer* renderer, const std::filesystem::path& path) {
    const auto frame = video::readFrame(renderer);
    check(frame && SDL_SavePNG(frame.get(), path.u8string().c_str()));
}
}
Session::Session(const Options& o, const Data& assets, const std::vector<Level>& maps, video::Display& d)
    : options(o), cfg(options.settings), data(assets), levels(maps), display(d), screen{d.renderer()},
      art(data), audio(data), hud(art, d.renderer()), scene(data, art, d.renderer()) {
    if (!audio.ready()) std::cerr << "Audio unavailable: " << SDL_GetError() << '\n';
    audio.volume(cfg.music * .1f, cfg.sfx * .1f);
    controls.configure(display.window(), cfg);
    if (!o.film.empty())
        sequence(Sequence::single, o.film);
    else if (!o.music.empty()) {
        change(Mode::music);
        check(audio.music(o.music));
    } else if (o.level || o.benchmark || o.scenes || (o.headless && !o.frames && !o.skip))
        start(o.level ? o.level : 1, true);
    else if (o.skip)
        menu();
    else
        branding = std::make_unique<Branding>(data, art);
}

Session::~Session() {
    if (hidCursor) SDL_ShowCursor();
}

void Session::run(const FrameObserver& observer) {
    if (options.scenes) {
        validateScenes();
        return;
    }
    const bool bench = options.benchmark;
    const int limit = options.frames                             ? options.frames
                      : bench                                    ? 300
                      : options.headless && options.film.empty() ? 1
                                                                 : 0;
    std::uint64_t previous = SDL_GetTicksNS(), startTime = previous;
    int count = 0;
    BenchmarkTarget target(renderer(), options.offscreen, cfg.width, cfg.height);
    BenchmarkStats stats;
    // SDL can fall back to an unsynchronised presenter. Use the actual mode.
    auto frameLimit = [&] {
        int sync = 0;
        SDL_GetRenderVSync(renderer(), &sync);
        return (bench && !options.limited) || options.headless || sync ? 0 : cfg.limit;
    };
    if (bench) {
        stats.timings.reserve(limit);
        int vsync = 0;
        SDL_GetRenderVSync(renderer(), &vsync);
        std::cout << "Frame cap " << frameLimit() << " VSync "
                  << vsync << "\n";
        for (int i = 0; i < 15; ++i) {
            draw();
            check(target.finish());
        }
        std::cout << "Verified world texture " << worldW << "x" << worldH << ", SDL output " << screen.w
                  << "x" << screen.h << "\n";
        previous = startTime = SDL_GetTicksNS();
    }
    int floorLoads = 0, shots = 0, movingDoors = 0;
    while (!quit) {
        const auto begin = SDL_GetTicksNS();
        poll();
        if (quit) break;
        // Exercise real input commands and include floor binding in the tail.
        if (options.actionBench && (!game || movie || page || game->state.ticks >= 540)) {
            movie.reset();
            start(game ? game->state.number % 32 + 1 : 1, true);
            ++floorLoads;
        }
        const bool fixedStep = options.headless || options.fixedBench;
        update(fixedStep ? 1. / 60. : std::min(.2, double(begin - previous) / 1e9));
        if (options.actionBench && game) {
            shots += game->state.player.flash > 0;
            for (const auto& door : game->floor().doors)
                movingDoors += door.motion.travel() && !door.motion.open();
        }
        previous = begin;
        if (quit) break;
        const auto renderStart = bench ? SDL_GetTicksNS() : 0;
        draw();
        const auto renderEnd = bench ? SDL_GetTicksNS() : 0;
        ++count;
        if (observer) observer(count, renderer());
        if (!options.capture.empty() && (count == limit || (!limit && count == 1)))
            capture(renderer(), options.capture);
        check(target.finish());
        const auto presentEnd = bench ? SDL_GetTicksNS() : 0;
        if (const int cap = frameLimit()) {
            const auto budget = 1000000000ull / unsigned(cap);
            const auto used = SDL_GetTicksNS() - begin;
            if (budget > used) SDL_DelayPrecise(budget - used);
        }
        if (bench) stats.record(begin, renderStart, renderEnd, presentEnd);
        if (limit && count >= limit) break;
    }
    const double seconds = double(SDL_GetTicksNS() - startTime) / 1e9;
    if (options.actionBench)
        std::cout << "Floor loads " << floorLoads << " muzzle flash frames " << shots
                  << " moving door frames " << movingDoors << "\n";
    if (bench) scene.reportResidency();
    if (bench) stats.report(seconds, scene.device(), worldW, worldH, cfg.fov, steps, simNs);
    std::cout << "Art cache: " << art.loaded() << " resources\n";
    options.persist();
}
int play(const Options& o, const FrameObserver& observer) {
    if (o.headless) {
        SDL_SetHint(SDL_HINT_VIDEO_DRIVER, "dummy");
        SDL_SetHint(SDL_HINT_AUDIO_DRIVER, "dummy");
    }
    check(SDL_Init(SDL_INIT_VIDEO | SDL_INIT_EVENTS));
    const Data data(o.data);
    const auto levels = loadLevels(data);
    video::Display display;
    open(display, o);
    Session session(o, data, levels, display);
    session.run(observer);
    return 0;
}

} // namespace tr
