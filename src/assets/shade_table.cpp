#include "assets/shade_table.h"
#include "assets/packed_data.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <iostream>
#include <numeric>
#include <stdexcept>

namespace tr {
namespace {
using Table = std::array<vortex::IndexTranslation, 16>;

}

std::array<vortex::IndexTranslation, 16> shadeTable(const Data& data) {
    Table result{};
    if (!data.has("RAMPAGE.EXE")) {
        std::cerr << "RAMPAGE.EXE missing. DOS shade tables unavailable, using identity translations.\n";
        for (auto& row : result)
            std::iota(row.begin(), row.end(), 0);
        return result;
    }
    const auto source = packedShades(data);
    for (std::size_t row = 0; row < 13; ++row)
        std::copy_n(source.begin() + row * 256, 256, result[row].begin());
    // B792h copies 13 rows, populates two with DS:81D8h in the default
    // lighting mode and leaves the last untouched (observed as zero).
    for (unsigned row : {13, 14})
        std::fill(result[row].begin() + 16, result[row].end(), 112);
    return result;
}
}
