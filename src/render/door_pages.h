#pragma once

#include "assets/art.h"
#include "simulation/game.h"

#include <vortex/core/graphics/indexed_blit.h>

#include <cstdint>
#include <deque>
#include <map>
#include <stdexcept>
#include <utility>

// C7E3h translates the index page before projection. The source
// adapter exposes the original image as rows. Zero is the exposed gap.
namespace tr {
inline Image slidingPage(const Image& image, int kind, int phase) {
    if (image.width != 64 || image.height != 64 || image.pixels.size() != 4096 ||
        phase < 0 || phase > 7 || kind < 1 || kind > 3)
        throw std::invalid_argument("Invalid sliding door page");
    Image page{64, 64, 0, 0, Bytes(4096)};
    const auto copy = [&](int x, int y, int width, int dest) {
        const vortex::IndexedRect src{x, y, width, 64 - y}, dst{dest, 0, width, 64 - y};
        if (!vortex::blitIndexed(image.pixels.data(), 64, 64, 64, src, page.pixels.data(), 64, 64, 64, dst))
            throw std::runtime_error("Door page transfer failed");
    };
    if (kind == 3) {
        const int half = phase * 4;
        copy(half, 0, 32 - half, 0);
        copy(32, 0, 32 - half, 32 + half);
    } else {
        const int x = kind == 1 ? phase * 8 : 0;
        copy(x, kind == 2 ? phase * 8 : 0, 64 - x, 0);
    }
    return page;
}

// Share each seven-page sequence across all placements of the same
// material and motion. The scene borrows pixel masks until the next bind.
class DoorPages {
    std::deque<Image> pages;
    std::map<std::pair<int, int>, int> first;

public:
    template<class Publish>
    void bind(const Level& map, Art& art, Publish publish) {
        pages.clear();
        first.clear();
        for (const auto& cell : map.cells) {
            if (cell.door <= 0) continue;
            const auto key = std::make_pair(cell.wall, cell.door);
            if (!first.emplace(key, int(map.materials.size() + pages.size())).second) continue;
            const auto& m = map.materials.at(cell.wall);
            for (int phase = 1; phase <= 7; ++phase) {
                pages.push_back(slidingPage(art.get(m.file, m.frame), cell.door, phase));
                publish(pages.back());
            }
        }
    }

    int material(const Cell& tile, const Door& door) const {
        const int phase = int(door.motion.travel() / cycleTicks);
        if (!phase || tile.door <= 0) return tile.wall;
        return first.at({tile.wall, tile.door}) + phase - 1;
    }
};
} // namespace tr
