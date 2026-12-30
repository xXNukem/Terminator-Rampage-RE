#pragma once

#include "assets/data.h"

#include <vortex/core/graphics/indexed_lighting.h>

#include <array>

namespace tr {
// The conventional-memory table at DOS DS:8AD4h, in order of increasing
// darkness. Read once per installation. The caller owns the resident rows.
std::array<vortex::IndexTranslation, 16> shadeTable(const Data& data);
}
