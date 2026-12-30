#pragma once
#include <SDL3/SDL.h>
#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <utility>
namespace tr {
inline void check(bool success) {
    if (!success) throw std::runtime_error(SDL_GetError());
}
struct Screen {
    SDL_Renderer* renderer;
    int w = 0, h = 0;
    SDL_Rect panel{};
    void clear() {
        reset();
        check(SDL_GetCurrentRenderOutputSize(renderer, &w, &h));
        check(SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255));
        check(SDL_RenderClear(renderer));
        panel = fit(4. / 3);
    }
    SDL_Rect fit(double aspect) const {
        const int width = std::min(w, int(std::round(h * aspect)));
        const int height = std::min(h, int(std::round(w / aspect)));
        return {(w - width) / 2, (h - height) / 2, width, height};
    }
    std::pair<int, int> point(float x, float y) const {
        if (!panel.w || !panel.h) return {-1, -1};
        return {int(std::floor((x - panel.x) * 320 / panel.w)),
                int(std::floor((y - panel.y) * 200 / panel.h))};
    }
    void ui() {
        const float sx = panel.w / 320.f, sy = panel.h / 200.f;
        check(SDL_SetRenderScale(renderer, sx, sy));
        const SDL_Rect logical{int(std::lround(panel.x / sx)), int(std::lround(panel.y / sy)), 320, 200};
        check(SDL_SetRenderViewport(renderer, &logical));
    }
    void reset() {
        check(SDL_SetRenderScale(renderer, 1, 1));
        check(SDL_SetRenderViewport(renderer, nullptr));
    }
};
}
