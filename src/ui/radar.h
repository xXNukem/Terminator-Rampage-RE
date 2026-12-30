#pragma once

#include "assets/art.h"
#include <vortex/core/graphics/indexed_layers.h>
#include <vortex/platform/sdl_texture.h>

namespace tr {
struct Game;
class Radar {
public:
    SDL_Texture* image() const { return texture.get(); }
    void update(SDL_Renderer*, const Game&, const Palette&, bool large);

private:
    vortex::IndexedLayers layers{4};
    vortex::presentation::FrameTexture texture;
    Bytes seen, doors;
    std::array<int, 6> prior{};
    std::uint64_t geometry = 0;
    std::uint64_t generation = 0;
};
} // namespace tr
