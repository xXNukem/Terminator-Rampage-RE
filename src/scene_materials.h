#pragma once

#include "art.h"
#include "simulation/lighting.h"
#include "simulation/shade_table.h"

#include <vortex/render/first_person/planes/plane_regions.h>
#include <vortex/render/first_person/walls/wall_catalog.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace tr {
// Maps use the thirteen regular tables and the terminal plane fill.
// All pointers borrowed by IndexedLighting and SceneMaterials are stable
// for the lifetime of a scene or, for the texture banks, one bound level.
class SceneMaterials {
    static constexpr unsigned rows = lighting::rowCount + 1;
    using Colors = std::array<vortex::Rgb, 256>;
    static constexpr auto selectors = [] {
        std::array<std::array<std::uint8_t, 1>, rows> result{};
        for (unsigned i = 0; i < rows; ++i)
            result[i][0] = std::uint8_t(i);
        return result;
    }();

    static auto sceneTable(const Data& data) {
        auto table = shadeTable(data);
        // BE64h copies the terminal entry across the whole plane row,
        // including the protected range. Wall and sprite rows stop at 12.
        if (data.has("RAMPAGE.EXE")) table[13].fill(table[13][255]);
        return table;
    }

    const std::array<vortex::IndexTranslation, 16> translations;
    const vortex::IndexedLighting lights;
    std::array<Colors, rows> palettes;
    std::array<vortex::TextureBank, rows> banks;
    std::vector<vortex::planes::Surface> resident;

public:
    SceneMaterials(const Data& data, const Palette& palette, const lighting::Field& field)
        : translations(sceneTable(data)),
          lights(vortex::IndexedLighting(selectors, translations, rows)
                     .withCells(&field, [](const void* ctx, int x, int y) {
                         return static_cast<const lighting::Field*>(ctx)->selector(x, y);
                     })) {
        // Vortex resolves the key-independent palette once per table. Bank
        // expansion retains the original byte plane for zero-key coverage.
        for (unsigned row = 0; row < rows; ++row) {
            const auto variant = unsigned(lights.resolve(row, 0).handle(0));
            const auto image =
                lights.material({translations.front().data(), 256, 1, palette.data()}, variant);
            for (unsigned i = 0; i < 256; ++i) {
                const auto c = image.rgba(std::uint8_t(i));
                palettes[row][i] = {std::uint8_t(c >> 24), std::uint8_t(c >> 16), std::uint8_t(c >> 8)};
            }
        }
    }
    SceneMaterials(const SceneMaterials&) = delete;
    SceneMaterials& operator=(const SceneMaterials&) = delete;

    void bind(const std::vector<vortex::IndexedTextureSource>& sources) {
        resident.clear();
        for (unsigned row = 0; row < rows; ++row) {
            auto& bank = banks[row];
            bank.replaceIndexed(sources.size(), palettes[row], [&](std::size_t i) { return sources[i]; });
            for (const auto& texture : bank.textures)
                resident.push_back({&texture});
        }
    }
    const auto& sources() const { return resident; }
    const Colors& colors(unsigned row) const { return palettes[row]; }
    unsigned at(Point pos) const {
        return *lights.at(int(pos.x * Level::cellUnits), int(pos.y * Level::cellUnits), 0).table;
    }
    const vortex::TextureBank& bank(unsigned selector) const {
        return banks[*lights.resolve(selector, 0).table];
    }
};
}
