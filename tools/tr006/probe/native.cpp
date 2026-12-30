#include "assets/art.h"
#include "render/scene_materials.h"
#include "assets/shade_table.h"

#include <vortex/core/graphics/color.h>
#include <vortex/render/first_person/sprites/indexed_billboards.h>

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <exception>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
namespace sp = vortex::sprites;

// Center each image at distance 1, with no wall in front of it. Test the
// projection contract independently of the size-preserving bank used by RE.
bool projects(const sp::Bank& bank) {
    constexpr int unit = 65536;
    const sp::IndexedProjection camera{0, 0, unit, 0, 96, 96, 1, 192, 32 * unit, unit / 4};
    const std::vector<std::uint32_t> wallDepth(96, UINT32_MAX);
    std::vector<sp::IndexedBillboard> sprites;
    try {
        sp::prepareIndexedBillboards(camera, bank, {{unit, 0, 0}}, wallDepth, {}, sprites);
    } catch (const std::invalid_argument& error) {
        if (std::string(error.what()) == "Expected a 64x64 index plane") return false;
        throw;
    }
    if (sprites.size() != 1 || sprites.front().columns.empty())
        throw std::runtime_error("Unexpected clipping of centered sprite");
    return true;
}

struct Census {
    std::size_t frames = 0, accepted = 0, texels = 0, opaque = 0;
    void add(const tr::Image& image, const tr::SceneMaterials& materials, const tr::Palette& palette,
             const std::array<vortex::IndexTranslation, 16>& tables) {
        ++frames;
        texels += image.pixels.size();
        opaque +=
            std::count_if(image.pixels.begin(), image.pixels.end(), [](auto index) { return index != 0; });
        const sp::IndexedImageSource source{
            {image.pixels.data(), image.pixels.size(), image.width, image.height},
            image.width / 2,
            image.height};
        for (int level = 0; level < tr::lighting::rowCount; ++level) {
            sp::Bank bank;
            bank.appendIndexed(
                std::array{source}, [](const auto& entry, auto) { return entry; }, &materials.colors(level));
            const auto& result = bank.images.front();
            if (result.indices != image.pixels || result.texture.pixels.size() != image.pixels.size() ||
                result.texture.width != image.width || result.texture.height != image.height)
                throw std::runtime_error("Native sprite size or mask changed");
            for (std::size_t i = 0; i < image.pixels.size(); ++i) {
                const auto color = result.texture.pixels[i];
                if (vortex::packOpaqueRgb(color.r, color.g, color.b) !=
                    palette[tables[level][image.pixels[i]]])
                    throw std::runtime_error("Wrong palette entry at level " + std::to_string(level) +
                                             " offset " + std::to_string(i));
            }
            if (!level && projects(bank)) ++accepted;
        }
    }
};
}

int main(int argc, char** argv) try {
    if (argc != 2) throw std::runtime_error("Expected original installation directory");
    const tr::Data data(argv[1]);
    if (!data.has("RAMPAGE.EXE")) throw std::runtime_error("Missing DOS shade tables");
    tr::Art art(data);
    const tr::lighting::Field field;
    const tr::SceneMaterials materials(data, art.palette(), field);
    const auto tables = tr::shadeTable(data);
    for (const auto* extension : {"CFA", "DFA"}) {
        Census census;
        for (const auto& file : data.names(extension)) {
            const auto before = census.accepted;
            for (int frame = 0; frame < art.frames(file); ++frame) {
                try {
                    census.add(art.get(file, frame), materials, art.palette(), tables);
                } catch (const std::exception& e) {
                    throw std::runtime_error(file + " frame " + std::to_string(frame) + " " + e.what());
                }
            }
            if (before != census.accepted)
                std::cout << file << " projected=" << census.accepted - before << '\n';
        }
        std::cout << extension << " frames=" << census.frames << " projected=" << census.accepted
                  << " source=" << census.texels << " opaque=" << census.opaque
                  << " RGB=" << census.texels * tr::lighting::rowCount << '\n';
    }
} catch (const std::exception& error) {
    std::cerr << error.what() << '\n';
    return 1;
}
