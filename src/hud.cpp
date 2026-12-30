#include "hud.h"

#include "art.h"
#include "game.h"
#include "ui/notices.h"
#include "ui/fonts.h"
#include "simulation/dos_angles.h"

#include <vortex/core/frame_sequence.h>
#include <vortex/core/graphics/grid_map.h>
#include <vortex/core/graphics/indexed_layers.h>
#include <vortex/core/graphics/indexed_material.h>
#include <vortex/core/graphics/indexed_text.h>
#include <vortex/core/graphics/pixel_canvas.h>
#include <vortex/platform/sdl_presentation.h>
#include <vortex/platform/sdl_texture.h>

#include <SDL3/SDL.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <map>
#include <memory>
#include <optional>
#include <numeric>
#include <stdexcept>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace tr {
namespace {
using vortex::presentation::FrameTexture;

void checked(bool ok) {
    if (!ok) throw std::runtime_error(std::string("HUD: ") + SDL_GetError());
}

void drawTexture(SDL_Renderer* renderer, SDL_Texture* texture, float x, float y, float scale = 1) {
    const SDL_FRect destination{x, y, texture->w * scale, texture->h * scale};
    checked(SDL_RenderTexture(renderer, texture, nullptr, &destination));
}

std::string coordinates(const Pose& pose) {
    return "X:" + std::to_string(int(pose.pos.x)) + " Y:" + std::to_string(int(pose.pos.y));
}

std::string partFile(int i) {
    return std::string(i < 10 ? "VTEC0" : "VTEC") + std::to_string(i) + ".IMG";
}

struct Radar {
    vortex::IndexedLayers layers{4};
    FrameTexture texture;
    Bytes seen, doors;
    std::array<int, 6> prior{};
    std::uint64_t geometry = 0;
    std::uint64_t generation = 0;

    // One retained Vortex map for the 32-cell radar and one for the full floor.
    void update(SDL_Renderer* renderer, const Game& game, const Palette& palette, bool large) {
        const auto& level = game.level();
        const auto& floor = game.floor();
        const auto pose = game.state.player.pose;
        // The DOS map advances X to the left and Y down. The first radar
        // covers world X 31..0 and Y 12..43 with the player at (16,28).
        // The DOS radar remains centered at the edge, with wall-colored padding.
        const int pad = large ? 0 : 16;
        const auto origin = large ? pose.pos : dosPivot(pose);
        const vortex::MapCell focus{level.width - 1 - int(origin.x) + pad, int(origin.y) + pad};
        // 44B8h adds 16/512 turn before
        // indexing DS:0E9Eh. A nearest-octant rotation is 16 units early.
        constexpr int markers[][2] = {{0, 2}, {-2, 2}, {-2, 0}, {-2, -2}, {0, -2}, {2, -2}, {2, 0}, {2, 2}};
        const auto& marker = markers[((dosDirection(pose.angle) + 16) & 511) >> 6];
        const int dx = large ? -int(std::lround(6 * std::cos(pose.angle))) : marker[0];
        const int dy = large ? int(std::lround(6 * std::sin(pose.angle))) : marker[1];
        const std::array<int, 6> signature{level.number, focus[0], focus[1], dx, dy, int(floor.card)};
        // Two loaded sessions can have the same local geometry revision.
        // Never reuse the previous save's door colours across that boundary.
        const auto phase = [](const Door& d) {
            return d.motion.open() ? 2 : int(d.motion.travel() != 0);
        };
        if (texture && prior == signature && geometry == game.revision && seen == floor.seen &&
            std::equal(doors.begin(), doors.end(), floor.doors.begin(), floor.doors.end(),
                       [&](auto previous, const Door& d) { return previous == phase(d); }))
            return;

        const vortex::MapCell extent{level.width + 2 * pad, level.height + 2 * pad};
        const auto visible = large ? extent : vortex::MapCell{32, 32};
        const int border = large ? 0 : 1;
        const vortex::IndexedRect box{0, 0, visible[0] * 2 + border * 2, visible[1] * 2 + border * 2};
        const vortex::GridMap map(extent, visible, {visible[0] / 2 - 1, visible[1] / 2}, 2, false);
        const vortex::GridMapLayers style{{0, box}, {1, box}, {2, box}, 3, 255, 14};
        const auto tile = [&](int x, int y) -> vortex::MapTile {
            x = level.width - 1 - x + pad;
            y -= pad;
            if (x < 0 || y < 0 || x >= level.width || y >= level.height) return {70};
            if (large && !floor.seen.at(y * level.width + x)) return {0};
            const auto& cell = level.at(x, y);
            if (cell.exit < 0) return {27};
            if (cell.exit > 0) return {248};
            if (!large) {
                // 43E2h..4489h. The radar reads the door phase nibble
                // directly. One disguised lift-side door stays wall colour.
                if (cell.door >= 0) {
                    const auto changed =
                        std::any_of(floor.doors.begin(), floor.doors.end(), [&](const Door& d) {
                            return d.index == y * level.width + x && d.motion.travel();
                        });
                    if (changed) return {0};
                    if (level.number == 21 && 2 * x + 256 * y == 0x5c20) return {70};
                }
                if (cell.cap >= 0) return {std::uint8_t(cell.baseZ < 64 && cell.topZ > 48 ? 70 : 0)};
            }
            if (cell.door >= 0) return {std::uint8_t(large && game.clear(x, y) ? 3 : 64)};
            return {std::uint8_t(cell.wall < 0 ? 0 : 70)};
        };
        const auto labels = [&](vortex::IndexedCanvas canvas, const auto& project) {
            if (const auto p = project(focus)) {
                if (large)
                    canvas.stroke({p->x, p->y}, {p->x + dx, p->y + dy}, 6);
                else
                    canvas.fill(p->x + dx, p->y + dy, 2, 2, 6);
            }
        };
        map.compose(
            layers, style, {border, border}, focus, {}, ++generation,
            std::array<std::optional<vortex::MapCell>, 0>{},
            [=](vortex::IndexedCanvas panel) { panel.fill(0, 0, box.width, box.height, 65); }, tile,
            [](auto, auto, auto) {}, labels);
        const auto& pixels = layers.publish(box.width, box.height, palette);
        checked(vortex::presentation::upload(texture, renderer, box.width, box.height, pixels));
        prior = signature;
        geometry = game.revision;
        seen = floor.seen;
        doors.resize(floor.doors.size());
        std::transform(floor.doors.begin(), floor.doors.end(), doors.begin(), phase);
    }
};

int clipFrame(int frames, int duration, int remaining) {
    const auto elapsed = std::clamp(duration - remaining, 0, duration);
    const auto clip = vortex::FrameSequence{unsigned(frames)};
    return int(clip.sample(unsigned(elapsed * frames / duration)).frame);
}
} // namespace

struct Hud::View {
    Art& art;
    SDL_Renderer* renderer;
    Fonts fonts;
    Radar mini, map;
    int zoom = 1;
    std::optional<vortex::MapCell> origin;
    vortex::MapCell viewport(const Game& game, vortex::MapCell pan = {}) const {
        const auto& level = game.level();
        const auto pos = game.state.player.pose.pos;
        const int n = 100 >> zoom;
        const vortex::GridMap grid({level.width, level.height}, {n, n}, {n / 2, n / 2}, 2, false);
        return grid.origin({level.width - 1 - int(pos.x), int(pos.y)}, origin, pan);
    }
    FrameTexture bars, targetMeter, lastRow, damageFlash;
    std::array<int, 2> targetHealth{-1, -1};
    bool showMap = true;
    bool showTarget = true;
    std::array<int, 3> status{-1, -1, -1};
    std::map<const Image*, std::array<FrameTexture, 3>> textures;

    View(Art& source, SDL_Renderer* output) : art(source), renderer(output), fonts(source) {
        if (!renderer) throw std::invalid_argument("HUD needs a renderer");
        // 170A..1737 writes colour 4 on alternate VGA pixels. Upload
        // once and leave the intervening pixels transparent.
        std::vector<std::uint32_t> flash(320 * 200);
        for (int y = 0; y < 200; ++y)
            for (int x = 1 - (y & 1); x < 320; x += 2)
                flash[y * 320 + x] = art.palette()[4];
        checked(vortex::presentation::upload(damageFlash, renderer, 320, 200, flash));
        checked(SDL_SetTextureBlendMode(damageFlash.get(), SDL_BLENDMODE_BLEND));
        // The DOS display routine clears all 320 bytes of scanline 199.
        checked(vortex::presentation::upload(lastRow, renderer, 320, 1,
                                             std::vector<std::uint32_t>(320, art.palette()[0])));
    }

    // Art holds immutable source images at stable addresses. The renderer is
    // fixed for this view. The optional key is part of texture identity.
    SDL_Texture* texture(const Image& picture, const Palette& colors, bool masked, bool pressed = false) {
        auto& handle = textures[&picture][pressed ? 2 : int(masked)];
        if (!handle) {
            vortex::IndexedMaterial material{picture.pixels.data(), picture.width, picture.height,
                                             colors.data(),         nullptr,       masked ? 0 : -1};
            Palette selected;
            if (pressed) {
                // In MAINMENU the blue ramp 160..169 becomes orange 240..249.
                // The text changes from index 19 to 110 on the same frame.
                selected = colors;
                std::copy_n(colors.begin() + 240, 10, selected.begin() + 160);
                selected[19] = colors[110];
                material.palette = selected.data();
            }
            std::vector<std::uint32_t> pixels(picture.pixels.size());
            material.write(pixels.data(), picture.width);
            FrameTexture next;
            checked(vortex::presentation::upload(next, renderer, picture.width, picture.height, pixels));
            checked(SDL_SetTextureBlendMode(next.get(), masked ? SDL_BLENDMODE_BLEND : SDL_BLENDMODE_NONE));
            handle = std::move(next);
        }
        return handle.get();
    }

    void picture(const std::string& name, float x, float y, int frame, bool transparent, float scale = 1) {
        const auto& source = art.get(name, frame);
        drawTexture(renderer, texture(source, art.palette(name), transparent), x, y, scale);
    }

    void overlay(const std::string& name, int frame = 0, int dx = 0, int dy = 0) {
        const auto& source = art.get(name, frame);
        picture(name, float(source.x + dx), float(source.y + dy), frame, true);
    }

    void write(std::string_view value, float x, float y, std::uint32_t color, bool small = false,
               float scale = 1, bool shadow = true) {
        const auto line = fonts.run(value, small);
        const auto draw = [&](std::uint32_t tint, float left, float top) {
            checked(
                line.visit(left, top, scale, small ? 6.f : 8.f, [&](const Letter& letter, float u, float v) {
                    auto* glyph = texture(*letter.image, fonts.mask, true);
                    if (!SDL_SetTextureColorMod(glyph, Uint8(tint >> 24), Uint8(tint >> 16),
                                                Uint8(tint >> 8)) ||
                        !SDL_SetTextureAlphaMod(glyph, Uint8(tint)))
                        return false;
                    drawTexture(renderer, glyph, u, v, scale);
                    return true;
                }));
        };
        if (small && shadow) draw(0x000000ffu, x - scale, y + scale);
        draw(color, x, y);
    }

    void weapon(const Game& game) {
        const auto& p = game.state.player;
        // DOS uses two short tables (DS:E4C and DS:E6C) on the movement path.
        int dx = 0, dy = 0;
        if (p.pose.pos.x != game.previous.pos.x || p.pose.pos.y != game.previous.pos.y) {
            const auto cycle = vortex::FrameSequence{16, vortex::Playback::loop};
            const int phase = int(cycle.sample(p.bob / cycleTicks).frame);
            const int step = phase % 8;
            dx = (phase < 8 ? -1 : 1) * std::min({(step + 1) / 2, (8 - step) / 2, 2});
            dy = 4 - std::abs(3 - step);
        }
        const auto& spec = weapons.at(p.weapon);
        const std::string id = spec.art;
        if (p.raise > 0) {
            const std::string name = "UP" + id + ".CFA";
            const int count = art.frames(name);
            const int frame = clipFrame(count, spec.lift * cycleTicks, p.raise);
            overlay(name, p.pendingGun >= 0 ? count - 1 - frame : frame, dx, dy);
        } else if (p.flash > 0) {
            const std::string name = "MUZ" + id + ".CFA";
            overlay(name, 1 + clipFrame(art.frames(name) - 1, spec.muzzle, p.flash), dx, dy);
        } else if ((p.weapon == 4 || p.weapon == 6) && p.cooldown > 0) {
            const std::string name = "RE" + id + ".CFA";
            overlay(name, clipFrame(art.frames(name), spec.period - spec.muzzle, p.cooldown), dx, dy);
        } else {
            overlay("MUZ" + id + ".CFA", 0, dx, dy);
        }
    }

    void condition(const Player& p, float scale) {
        constexpr int colors[] = {2, 1, 4};
        constexpr const char* labels[] = {"H", "A", "HEAT"};
        const auto durability = std::accumulate(p.zones.begin(), p.zones.end(), 0);
        const std::array<int, 3> next{(std::clamp(p.health, 0, 100) + 3) / 4,
                                      std::clamp(durability, 0, 800) >> 5,
                                      p.weapon == 7 ? std::clamp(p.energy, 0, 1000) >> 5 : 0};
        if (!bars || next != status) {
            std::vector<std::uint32_t> pixels(11 * 31);
            vortex::PixelCanvas<std::uint32_t> canvas({0, 0, 11, 31}, pixels);
            for (int i = 0; i < 3; ++i) {
                if (next[i]) canvas.fill(4 * i, 31 - next[i], 3, next[i], art.palette()[colors[i]]);
            }
            checked(vortex::presentation::upload(bars, renderer, 11, 31, pixels));
            checked(SDL_SetTextureBlendMode(bars.get(), SDL_BLENDMODE_BLEND));
            status = next;
        }
        drawTexture(renderer, bars.get(), 4, 190 - 31 * scale, scale);
        for (int i = 0; i < 3; ++i) {
            if (next[i])
                write(labels[i], 4 + 4 * i * scale, 191, art.palette()[colors[i]], true, scale, false);
        }
    }

    void statistics(const Game& game, const Player& p, float scale) {
        const auto& colors = art.palette();
        const auto entry = [&](int row, const std::string& label, int index) {
            write(label, 6, 4 + 6 * row * scale, colors[index], true, scale);
        };
        entry(0, upper(game.level().name), 4);
        entry(1, "SCORE: " + std::to_string(p.score), 4);
        constexpr const char* names[] = {"AMMO", "SHEL", "SCAT", "CONC", "HIEX"};
        int ammo = weapons.at(p.weapon).ammo;
        if (ammo == 2) ammo = p.grenade;
        const int activeInk = p.automatic() ? 14 : 4;
        for (int i = 0; i < 5; ++i) {
            // The five %d fields read signed DOS words, even at 8000h..FFFFh.
            const int word = p.ammo[i] & 0xffff;
            const auto value = p.unlimited ? "--" : std::to_string(word < 32768 ? word : word - 65536);
            entry(i + 2, std::string(names[i]) + ": " + value, i == ammo ? activeInk : 8);
        }
        if (p.weapon == 7) entry(7, "HEAT: " + std::to_string(p.power * 50), activeInk);
        if (game.floor().card) entry(8, "ACCESS", 4);

        const auto label = upper(weapons[p.weapon].name);
        // 3F37h assigns ink 4 after the shadow, even at zero ammunition.
        write(label, 311 - fonts.run(label, true).width() * scale, 189, colors[4], true, scale);
        if (game.noticeTicks > 0) {
            if (const auto* original = notices::find(game.notice)) {
                write(game.notice, 167 - 86 * scale, 29, colors[original->ink], true, scale);
                return;
            }
            const auto message = upper(game.notice);
            const auto width = [&](std::string_view line) {
                return fonts.run(line, true).width() * scale;
            };
            const float top = width(message) > 180 ? 60 : 29;
            vortex::wrapCentered(message, 300, 160, top, 7 * scale, width,
                                 [&](std::string_view line, float x, float y) {
                                     write(line, x, y, colors[5], true, scale);
                                     return true;
                                 });
        }
    }

    void scanner(const Game& game, float scale) {
        const float left = 318 - 66 * scale;
        if (const auto* actor = showTarget ? game.identify() : nullptr) {
            constexpr const char* portraits[] = {"TARGSKIM", "TARGSEEK", "TARG800", "TARG101",
                                                 "TARGMBOR", "TARGMGUA", "TARGMNOD"};
            const int type = actor->item - 12;
            const auto name = std::string(portraits[type]) + ".CFA";
            const auto clip = vortex::FrameSequence{unsigned(art.frames(name)), vortex::Playback::loop};
            // 4201h samples DS:8ACE before B14Ah increments it. At a completed
            // cycle boundary the displayed frame still belongs to that cycle.
            const auto tick = game.state.ticks;
            const auto cycle = std::uint16_t((tick ? tick - 1 : 0) / cycleTicks);
            const int frame = int(clip.sample(cycle).frame);
            const auto& portrait = art.get(name, frame);
            const float top = 180 - 74 * scale;
            picture("TARGET.IMG", left, top, 0, true, scale);
            picture(name, left + (portrait.x - 252) * scale, top + (portrait.y - 106) * scale, frame, true,
                    scale);
            // The original uses a different shift per template, so the
            // maximum visible height changes with the enemy family.
            constexpr int shifts[] = {0, 0, 1, 1, 2, 2, 5};
            const auto& enemy = enemies[type];
            const int maximum = enemy.hp >> shifts[type];
            const int hp = std::clamp(actor->hp, 0, enemy.hp) >> shifts[type];
            const std::array<int, 2> next{hp, maximum};
            if (hp && (!targetMeter || targetHealth != next)) {
                std::vector<std::uint32_t> pixels(3 * 64);
                vortex::PixelCanvas<std::uint32_t> canvas({0, 0, 3, 64}, pixels);
                canvas.fill(0, 64 - hp, 3, hp, art.palette()[4]);
                if (hp < maximum) canvas.fill(0, 64 - maximum, 3, maximum - hp, art.palette()[1]);
                checked(vortex::presentation::upload(targetMeter, renderer, 3, 64, pixels));
                checked(SDL_SetTextureBlendMode(targetMeter.get(), SDL_BLENDMODE_BLEND));
                targetHealth = next;
            }
            if (hp) drawTexture(renderer, targetMeter.get(), left + 2 * scale, top + 8 * scale, scale);
            write(upper(enemy.name), left + 10 * scale, top + 65 * scale, art.palette()[4], true, scale);
        } else if (showMap) {
            mini.update(renderer, game, art.palette(), false);
            drawTexture(renderer, mini.texture.get(), left, 180 - 66 * scale, scale);
            write(coordinates({dosPivot(game.state.player.pose), game.state.player.pose.angle}),
                  left + 7 * scale, 180 - 7 * scale, art.palette()[4], true, scale);
        }
    }

    void mapPage(const Game& game) {
        map.update(renderer, game, art.palette(), true);
        const auto topLeft = viewport(game);
        const float span = float(200 >> zoom);
        const SDL_FRect src{2.f * topLeft[0], 2.f * topLeft[1], span, span}, dst{60, 0, 200, 200};
        checked(SDL_RenderTexture(renderer, map.texture.get(), &src, &dst));
        const auto& colors = art.palette();
        write("LEVEL " + std::to_string(game.state.number), 5, 6, colors[15], true);
        write(coordinates(game.state.player.pose), 5, 16, colors[4], true);
        write("YOU", 5, 40, colors[14], true);
        write("DOOR", 5, 49, colors[64], true);
        write("UP", 5, 58, colors[27], true);
        write("DOWN", 5, 67, colors[248], true);
        write(game.floor().card ? "ACCESS" : "NO CARD", 264, 6, colors[game.floor().card ? 10 : 8], true);
        write("- + ZOOM", 5, 160, colors[15], true);
        write("ARROWS", 5, 170, colors[15], true);
        write("TO PAN", 5, 179, colors[15], true);
        write("TAB RETURN", 264, 188, colors[15], true);
    }

    // DOS title, components and file dialogs use the same inset and raised edges.
    void fill(int x, int y, int width, int height, int index) const {
        const auto ink = art.palette("SETUP.MNU")[index];
        checked(SDL_SetRenderDrawColor(renderer, Uint8(ink >> 24), Uint8(ink >> 16), Uint8(ink >> 8), 255));
        const SDL_FRect bounds{float(x), float(y), float(width), float(height)};
        checked(SDL_RenderFillRect(renderer, &bounds));
    }
    void box(int x, int y, int w, int h) const {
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

    void inventory(const Game& game, int page) {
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
        write(game.floor().card ? "ACCESS CARD" : "NO ACCESS CARD", 205, 162,
              colors[game.floor().card ? 10 : 8]);
    }

    void score(const Game& game) {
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
};

Hud::Hud(Art& art, SDL_Renderer* renderer) : view(std::make_unique<View>(art, renderer)) {}
Hud::~Hud() = default;

void Hud::navigateMap(const Game& game, int dx, int dy, int zoomDelta) {
    if (zoomDelta || (!dx && !dy)) {
        view->zoom = std::clamp(view->zoom + zoomDelta, 0, 2);
        view->origin.reset();
    } else {
        view->origin = view->viewport(game, {dx * 4, dy * 4});
    }
}
void Hud::toggleMap() {
    view->showMap = !view->showMap;
}
void Hud::toggleTarget() {
    view->showTarget = !view->showTarget;
}

void Hud::image(const std::string& name, int x, int y, int frame, bool transparent) {
    view->picture(name, float(x), float(y), frame, transparent);
}

void Hud::label(const std::string& value, int center, int y, std::uint32_t color, bool small) {
    const auto width = view->fonts.run(value, small).width();
    const int left = center - width / 2;
    view->write(value, float(left), float(y), color, small);
}

void Hud::setup(int music, int sound, bool musicOn, bool soundOn) {
    // DS:3B6C. Ten detail steps, lighting, both planes and the keyboard
    // are the active controls in the original full-detail profile.
    image("SETUP.MNU");
    auto check = [&](int x, int y) {
        highlight("SETUP.MNU", x, y, 6, 5);
    };
    check(12, 61);
    check(12, 86);
    check(240, 61);
    if (musicOn) check(13, 159);
    if (soundOn) check(13, 169);
    for (int i = 0; i < 10; ++i) {
        check(107 + 12 * i, 44);
        if (i < music) check(86 + 12 * i, 179);
        if (i < sound) check(86 + 12 * i, 190);
    }
}

void Hud::files(bool scroll) {
    image("LOADSAVE.MNU", 0, 0, 0, true);
    if (scroll) {
        // Eight native saves fit in the 19 DOS rows. The thumb occupies
        // the entire track when a list fits.
        view->fill(281, 51, 8, 109, 169);
        view->fill(281, 51, 8, 1, 160);
        view->fill(288, 51, 1, 108, 160);
        view->fill(282, 52, 6, 107, 165);
    }
}

void Hud::fileRow(int index, const std::string& title, const std::string& level, const std::string& score,
                  bool selected) {
    const auto& colors = view->art.palette("LOADSAVE.MNU");
    const auto ink = colors[selected ? 15 : 19];
    const int top = 39 + 7 * index;
    if (selected) view->fill(25, top, 251, 7, 249);
    if (title.empty()) {
        label("<< NEW FILE >>", 155, top + 1, ink);
        return;
    }
    const bool small = view->fonts.run(title, false).width() > 154;
    view->write(title, 26, top + 1, ink, small, 1, false);
    label(level, 206, top + 1, ink);
    view->write(score, 276 - view->fonts.run(score, false).width(), top + 1, ink);
}

void Hud::prompt(bool callsign, const std::string& draft, bool cursor) {
    const int x = callsign ? 130 : 50, y = callsign ? 120 : 50;
    const int width = callsign ? 152 : 192;
    const auto ink = view->art.palette("SETUP.MNU")[16];
    view->box(x, y, width, 24);
    text(callsign ? "ENTER YOUR CALLSIGN (NAME)" : "ENTER A DESCRIPTION FOR THIS FILE", x + 3, y + 4, ink);
    const auto advance = view->fonts.run(draft, false).width();
    const bool small = advance > width - 10;
    view->write(draft, x + 3, y + 14, ink, small, 1, false);
    if (cursor) {
        const int pen = view->fonts.run(draft, small).width();
        view->fill(x + 3 + pen, y + 14, 4, 6, 107 ^ 16);
    }
}

void Hud::galleryBackground() {
    // Reuse the save list's steel surround without its scrollbar and footer.
    const std::string file = "LOADSAVE.MNU";
    const auto& base = view->art.get(file);
    auto* texture = view->texture(base, view->art.palette(file), false);
    auto strip = [&](float x, float width, float left, float span) {
        const SDL_FRect src{x, 0, width, 181}, dst{left, 0, span, 181};
        checked(SDL_RenderTexture(view->renderer, texture, &src, &dst));
    };
    strip(0, 23, 0, 23);
    strip(23, 256, 23, 274);
    strip(292, 28, 297, 23);
}

void Hud::button(const std::string& value, int x, int y, int width, bool selected) {
    // Stretch just the blank part of NEW GAME. Keep both steel end caps.
    const std::string menu = "MAINMENU.MNU";
    const auto& palette = view->art.palette(menu);
    auto* texture = view->texture(view->art.get(menu), palette, false, selected);
    const auto slice = [&](float source, float count, float left, float span) {
        const SDL_FRect src{source, 38, count, 20}, dst{left, float(y), span, 20};
        checked(SDL_RenderTexture(view->renderer, texture, &src, &dst));
    };
    slice(3, 3, float(x), 3);
    const int side = std::min(17, (width - 8) / 2);
    slice(6, 16, float(x + 3), float(side));
    slice(21, 2, float(x + 3 + side), float(width - 6 - 2 * side));
    slice(82, 16, float(x + width - 3 - side), float(side));
    slice(98, 3, float(x + width - 3), 3);
    label(value, x + width / 2, y + 7, palette[selected ? 110 : 19]);
}

void Hud::highlight(const std::string& name, int x, int y, int width, int height) {
    const auto& picture = view->art.get(name);
    if (x < 0 || y < 0 || width < 1 || height < 1 || x > picture.width - width || y > picture.height - height)
        throw std::invalid_argument("Button outside menu");
    const SDL_FRect area{float(x), float(y), float(width), float(height)};
    auto* texture = view->texture(picture, view->art.palette(name), false, true);
    checked(SDL_RenderTexture(view->renderer, texture, &area, &area));
}

void Hud::text(const std::string& value, int x, int y, std::uint32_t color) {
    view->write(value, float(x), float(y), color);
}

void Hud::draw(const Game& game, int page, double scale) {
    const float factor = float(std::clamp(scale, .75, 1.5));
    switch (page) {
    case 0:
        view->weapon(game);
        // 3D79h draws frame zero of the old UP film before 3DA2h
        // changes the active record. Labels already use the new weapon.
        if (const auto& p = game.state.player; p.pendingGun >= 0 && p.raise > 0 && p.raise <= cycleTicks) {
            auto next = p;
            next.weapon = next.pendingGun;
            next.autofire = (next.modes & (1 << next.weapon)) != 0;
            view->condition(next, factor);
            view->statistics(game, next, factor);
        } else {
            view->condition(p, factor);
            view->statistics(game, p, factor);
        }
        view->scanner(game, factor);
        drawTexture(view->renderer, view->lastRow.get(), 0, 199);
        // 170Ah runs after 4299h. Damage also covers the radar, text and row 199.
        if (game.state.player.hurt > 0) drawTexture(view->renderer, view->damageFlash.get(), 0, 0);
        break;
    case 1:
        view->mapPage(game);
        break;
    case 2:
    case 4:
    case 5:
        view->inventory(game, page);
        break;
    case 3:
        view->score(game);
        break;
    default:
        throw std::invalid_argument("Unknown Rampage page");
    }
}
} // namespace tr
