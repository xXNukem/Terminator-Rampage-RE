#pragma once
#include "ui/hud.h"

#include "assets/art.h"
#include "simulation/game.h"
#include "ui/fonts.h"
#include "ui/radar.h"
#include <vortex/core/graphics/grid_map.h>
#include <vortex/platform/sdl_texture.h>

#include <SDL3/SDL.h>

#include <array>
#include <map>
#include <optional>
#include <stdexcept>
#include <string>
#include <string_view>
namespace tr {
namespace hud {
inline void checked(bool ok) {
    if (!ok) throw std::runtime_error(std::string("HUD: ") + SDL_GetError());
}

inline void drawTexture(SDL_Renderer* renderer, SDL_Texture* texture, float x, float y, float scale = 1) {
    const SDL_FRect destination{x, y, texture->w * scale, texture->h * scale};
    checked(SDL_RenderTexture(renderer, texture, nullptr, &destination));
}

} // namespace hud
struct Hud::View {
    using FrameTexture = vortex::presentation::FrameTexture;
    Art& art;
    SDL_Renderer* renderer;
    Fonts fonts;
    Radar mini, map;
    int zoom = 1;
    std::optional<vortex::MapCell> origin;
    vortex::MapCell viewport(const Game& game, vortex::MapCell pan = {}) const {
        const auto& level = game.level();
        const auto pos = game.state.player.pose.pos;
        const int n = 100 >> zoom;
        const vortex::GridMap grid({level.width, level.height}, {n, n}, {n / 2, n / 2}, 2, false);
        return grid.origin({level.width - 1 - int(pos.x), int(pos.y)}, origin, pan);
    }
    FrameTexture bars, targetMeter, lastRow, damageFlash;
    std::array<int, 2> targetHealth{-1, -1};
    bool showMap = true;
    bool showTarget = true;
    std::array<int, 3> status{-1, -1, -1};
    std::map<const Image*, std::array<FrameTexture, 3>> textures;

    View(Art& source, SDL_Renderer* output);
    SDL_Texture* texture(const Image& picture, const Palette& colors, bool masked, bool pressed = false);
    void picture(const std::string& name, float x, float y, int frame, bool transparent, float scale = 1);
    void overlay(const std::string& name, int frame = 0, int dx = 0, int dy = 0);
    void write(std::string_view value, float x, float y, std::uint32_t color, bool small = false,
               float scale = 1, bool shadow = true);
    void weapon(const Game& game);
    void condition(const Player& p, float scale);
    void statistics(const Game& game, const Player& p, float scale);
    void scanner(const Game& game, float scale);
    void mapPage(const Game& game);
    void fill(int x, int y, int width, int height, int index) const;
    void box(int x, int y, int w, int h) const;
    void inventory(const Game& game, int page);
    void score(const Game& game);
};
} // namespace tr
