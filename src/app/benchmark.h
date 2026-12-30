#pragma once

#include <SDL3/SDL.h>

#include <algorithm>
#include <cstdint>
#include <iostream>
#include <memory>
#include <numeric>
#include <stdexcept>
#include <vector>

namespace tr {
// Optional full-size target for measuring composition independently of the
// desktop refresh rate. Reading the corner synchronizes each completed frame.
class BenchmarkTarget {
    SDL_Renderer* renderer;
    std::unique_ptr<SDL_Texture, decltype(&SDL_DestroyTexture)> texture{nullptr, SDL_DestroyTexture};

public:
    BenchmarkTarget(SDL_Renderer* out, bool offscreen, int width, int height) : renderer(out) {
        if (!offscreen) return;
        texture.reset(SDL_CreateTexture(out, SDL_PIXELFORMAT_RGBA8888, SDL_TEXTUREACCESS_TARGET,
                                        width, height));
        if (!texture || !SDL_SetRenderTarget(out, texture.get())) throw std::runtime_error(SDL_GetError());
        std::cout << "Offscreen composition with synchronous readback\n";
    }

    ~BenchmarkTarget() {
        if (texture) SDL_SetRenderTarget(renderer, nullptr);
    }

    bool finish() const {
        if (!texture) return SDL_RenderPresent(renderer);
        const SDL_Rect corner{0, 0, 1, 1};
        auto* pixel = SDL_RenderReadPixels(renderer, &corner);
        if (!pixel) return false;
        SDL_DestroySurface(pixel);
        return true;
    }
};

struct BenchmarkStats {
    std::vector<double> timings;
    std::uint64_t drawingNs = 0, presentingNs = 0;

    void record(std::uint64_t begin, std::uint64_t renderStart, std::uint64_t renderEnd,
                std::uint64_t presentEnd) {
        timings.push_back((SDL_GetTicksNS() - begin) / 1e6);
        drawingNs += renderEnd - renderStart;
        presentingNs += presentEnd - renderEnd;
    }

    void report(double seconds, bool gpu, int worldW, int worldH, int fov, std::uint64_t steps,
                std::uint64_t simNs) {
        const auto count = timings.size();
        if (!count) return;
        std::sort(timings.begin(), timings.end());
        const auto worst = (count + 99) / 100;
        const double low = 1000. * worst / std::accumulate(timings.end() - worst, timings.end(), 0.);
        std::cout << "BENCHMARK " << (gpu ? "GPU" : "CPU") << " " << worldW << "x" << worldH
                  << " FOV " << fov << " frames " << count << " FPS " << count / seconds
                  << " low1 " << low << " peak " << timings.back()
                  << " ms/frame " << seconds * 1000 / count << " p95 "
                  << timings[(count - 1) * 95 / 100] << " p99 "
                  << timings[(count - 1) * 99 / 100] << " draw ms " << drawingNs / 1e6 / count
                  << " present ms " << presentingNs / 1e6 / count << " ticks " << steps << " sim ms/tick "
                  << simNs / 1e6 / std::max<std::uint64_t>(1, steps) << "\n";
    }
};
} // namespace tr
