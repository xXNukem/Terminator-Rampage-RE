#include "ui/hud_view.h"
#include <algorithm>
namespace tr {
using hud::checked;
using hud::drawTexture;
namespace {
std::string partFile(int i) {
    return std::string(i < 10 ? "VTEC0" : "VTEC") + std::to_string(i) + ".IMG";
}

} // namespace
// DOS title, components and file dialogs use the same inset and raised edges.
void Hud::View::fill(int x, int y, int width, int height, int index) const {
    const auto ink = art.palette("SETUP.MNU")[index];
    checked(SDL_SetRenderDrawColor(renderer, Uint8(ink >> 24), Uint8(ink >> 16), Uint8(ink >> 8), 255));
    const SDL_FRect bounds{float(x), float(y), float(width), float(height)};
    checked(SDL_RenderFillRect(renderer, &bounds));
}
void Hud::View::box(int x, int y, int w, int h) const {
    fill(x, y, w, h, 33);
    fill(x, y, w - 3, 1, 32);
    fill(x, y, 1, h - 4, 32);
    fill(x + w - 1, y + 1, 1, h - 1, 56);
    fill(x + 1, y + h - 1, w - 1, 1, 56);
    fill(x + 1, y + 1, w - 2, h - 2, 104);
    fill(x + 1, y + 1, 1, h - 2, 37);
    fill(x + 1, y + h - 2, w - 3, 1, 37);
    fill(x + 2, y + 2, w - 4, h - 4, 107);
}

void Hud::View::inventory(const Game& game, int page) {
    const auto& player = game.state.player;
    const auto& colors = art.palette("VTEC.MNU");
    picture("VTEC.MNU", 0, 0, 0, true);
    // The DOS DAC stays on VTEC.MNU across all fourteen IMG blits.

    for (int i = 0; i < 14; ++i) {
        if (!(player.parts & (1 << i))) continue;
        const auto& part = art.get(partFile(i));
        drawTexture(renderer, texture(part, colors, true), float(part.x), float(part.y));
    }
    if (page == 2) return;
    constexpr const char* parts[] = {"FORWARD RETICULE",
                                     "FOCUSING PRISM",
                                     "TRI-CARBIUM BARREL",
                                     "FIRING ACTUATOR",
                                     "M-16 TRIGGER",
                                     "SMARTLINK INTERFACE",
                                     "PROTONIUM CRYSTALS",
                                     "CARBON LASER PACK",
                                     "PARTICLE PHASED INDUCER",
                                     "LIQUID NITROGEN PUMP",
                                     "LIQUID NITROGEN",
                                     "POWER COUPLINGS",
                                     "PLASMAGEN",
                                     "MAGNETIC SHIELDING ARRAY"};
    box(30, 20, 168, 144);
    write("V-TEC COMPONENTS", 66, 24, colors[14]);
    for (int i = 0; i < 14; ++i) {
        const bool found = player.parts & (1 << i);
        write(std::to_string(i + 1) + " - " + parts[i], 35, 40 + i * 8, colors[found ? 4 : 8]);
    }
    // The I shortcut also keeps the port's weapon and keycard summary.
    if (page != 5) return;
    box(201, 60, 117, 116);
    write("WEAPONS", 205, 64, colors[14]);
    for (int i = 0; i < 8; ++i) {
        const int color = player.weapon == i ? 14 : (player.owned & (1 << i)) ? 10 : 8;
        write(upper(weapons[i].name), 205, 78 + i * 10, colors[color], true);
    }
    write(game.floor().card ? "ACCESS CARD" : "NO ACCESS CARD", 205, 162, colors[game.floor().card ? 10 : 8]);
}

void Hud::View::score(const Game& game) {
    const auto& player = game.state.player;
    const auto& colors = art.palette("SCORE.MNU");
    picture("SCORE.MNU", 0, 0, 0, false);
    write(game.state.callsign, 55, 4, colors[15]);
    write(std::to_string(game.state.number), 163, 4, colors[15]);
    write(std::to_string(player.score), 226, 4, colors[15]);
    // Original right-aligned counters, 59ED..5A8D and DS:3AE4.
    constexpr int accuracyY[] = {43, 68, 94, 120, 145, 172, 39, 66};
    constexpr int killY[] = {108, 108, 141, 141, 177, 177};
    auto counter = [&](const std::string& name, const std::string& value, int x, int y) {
        const auto& icon = art.get(name);
        drawTexture(renderer, texture(icon, colors, false), float(icon.x), float(icon.y));
        write(value, float(x + 1 - fonts.run(value, false).width()), float(y - 8), colors[112]);
    };
    for (int i = 0; i < 8; ++i) {
        if (!player.fired[i]) continue;
        const int percent = int(100LL * player.landed[i] / player.fired[i]);
        counter("W0" + std::to_string(i) + ".IMG", std::to_string(percent) + "%", i < 6 ? 137 : 310,
                accuracyY[i]);
    }
    for (int i = 0; i < 6; ++i) {
        if (!player.destroyed[i]) continue;
        counter("E0" + std::to_string(i) + ".IMG", std::to_string(player.destroyed[i]),
                (i == 0 || i == 3 || i == 4) ? 226 : 304, killY[i]);
    }
}
} // namespace tr
