#include "render/indexed_texture.h"

#include <vortex/core/graphics/indexed_material.h>
#include <stdexcept>

namespace tr {
void uploadIndexed(vortex::presentation::FrameTexture& texture, SDL_Renderer* renderer, const Bytes& indices,
                   const Palette& palette, std::vector<std::uint32_t>& scratch, int width, int height,
                   int key) {
    if (width <= 0 || height <= 0 || indices.size() != std::size_t(width) * height)
        throw std::invalid_argument("Invalid indexed image dimensions");
    scratch.resize(indices.size());
    vortex::IndexedMaterial{indices.data(), width, height, palette.data(), nullptr, key}.write(scratch.data(),
                                                                                               width);
    if (!vortex::presentation::upload(texture, renderer, width, height, scratch))
        throw std::runtime_error(SDL_GetError());
}
} // namespace tr
