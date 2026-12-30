#pragma once

#include "simulation/game.h"

#include <algorithm>
#include <string_view>

namespace tr::notices {
// 1C75h..1E38h, 1356h..1373h. The leading spaces and AQUIRED are
// part of the originals. 41BDh always starts at x=80 (shadow), x=81 (ink).
struct Notice {
    const char* text;
    int ink;
    int cycles;
};
inline constexpr Notice pickups[] = {
    {"            SPAS SHELLS AQUIRED", 14, 10},       {"               AMMO AQUIRED", 14, 10},
    {"         SCATTER GRENADES AQUIRED", 14, 10},     {"        CONCUSSION GRENADES AQUIRED", 14, 10},
    {"      HIGH EXPLOSIVE GRENADES AQUIRED", 14, 10}, {"             MED PACK AQUIRED", 2, 10},
    {"            REPAIR PACK AQUIRED", 1, 10},        {"              MED KIT AQUIRED", 2, 10},
    {"            REPAIR KIT AQUIRED", 1, 10},         {"             STIMSTICK AQUIRED", 2, 10},
    {"             QUICKFIX AQUIRED", 1, 10}};
inline constexpr Notice scans[] = {{"     NEUROSCAN: NO VTEC PARTS DETECTED", 5, 20},
                                   {"NEUROSCAN: INDICATES AT LEAST ONE VTEC PART", 5, 20}};

inline const Notice* find(std::string_view text) {
    for (const auto& scan : scans)
        if (scan.text == text) return &scan;
    for (const auto& item : pickups)
        if (item.text == text) return &item;
    return nullptr;
}

inline void scan(Game& game) {
    if (game.state.player.parts == allParts) {
        game.noticeTicks = 0;
        return;
    }
    // The static DS:02E1 table describes the floor, including on revisits.
    const auto& actors = game.level().entities;
    const bool present =
        std::any_of(actors.begin(), actors.end(), [](const auto& a) { return a.item >= 26 && a.item <= 39; });
    game.say(scans[present].text);
}
} // namespace tr::notices
