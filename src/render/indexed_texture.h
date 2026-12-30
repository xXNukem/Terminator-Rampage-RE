#pragma once

#include "assets/art.h"
#include <vortex/platform/sdl_texture.h>

namespace tr {
// Keep the scratch buffer with the caller so animated pages can reuse it.
void uploadIndexed(vortex::presentation::FrameTexture& texture, SDL_Renderer* renderer, const Bytes& indices,
                   const Palette& palette, std::vector<std::uint32_t>& scratch, int width = 320,
                   int height = 200, int key = -1);
} // namespace tr
