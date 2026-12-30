#pragma once

#include "simulation/dos_angles.h"
#include <vortex/render/first_person/regional_sampling.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>

namespace tr {
// E77Eh walks the two independent edge tables outwards from row 99.
// A142h stores the saturated negation separately. Supply signed 16.16
// basis vectors, keeping the original precision of the sine table.
inline vortex::planes::PlaneSampling planeSampling(int yaw, const vortex::planes::VariantRamp& ramp) {
    const int i = 511 - yaw;
    const int sine = dosSine[i], cosine = dosSine[i + 128];
    return {{Level::cellUnits,
             2,
             -159,
             159,
             99,
             2,
             {2 * cosine, 2 * sine},
             {2 * std::min(-sine, 32767), 2 * cosine}},
            2,
            true,
            &ramp};
}

// EA75h samples nine boundaries. B7EBh preserves the low byte of
// F010h across the successive paired writes. The terminal material
// is already resident alongside the thirteen ordinary translations.
template <class View> vortex::planes::VariantRamp planeVariants(const View& view) {
    return {8, 0x10, &view,
            [](const void* ctx, int x, int y) {
                return static_cast<const View*>(ctx)->lighting.selector(x, y, true);
            },
            [](const void* ctx, std::size_t region, bool ceiling, std::uint8_t row) {
                const auto& scene = *static_cast<const View*>(ctx);
                const auto id = ceiling ? scene.loaded->ceiling : scene.tiles[region].floor;
                return &scene.materials.bank(row).textures[id];
            }};
}
}
