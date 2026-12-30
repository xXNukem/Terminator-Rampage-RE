#include "ui/hud_view.h"
#include "simulation/dos_angles.h"
#include "simulation/notices.h"
#include <vortex/core/frame_sequence.h>
#include <vortex/core/graphics/indexed_text.h>
#include <vortex/core/graphics/pixel_canvas.h>
#include <algorithm>
#include <cmath>
#include <numeric>
#include <vector>

namespace tr {
using hud::checked;
using hud::drawTexture;
namespace {
std::string coordinates(const Pose& pose) {
    return "X:" + std::to_string(int(pose.pos.x)) + " Y:" + std::to_string(int(pose.pos.y));
}

int clipFrame(int frames, int duration, int remaining) {
    const auto elapsed = std::clamp(duration - remaining, 0, duration);
    const auto clip = vortex::FrameSequence{unsigned(frames)};
    return int(clip.sample(unsigned(elapsed * frames / duration)).frame);
}
} // namespace

void Hud::View::weapon(const Game& game) {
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

void Hud::View::condition(const Player& p, float scale) {
    constexpr int colors[] = {2, 1, 4};
    constexpr const char* labels[] = {"H", "A", "HEAT"};
    const auto durability = std::accumulate(p.zones.begin(), p.zones.end(), 0);
    const std::array<int, 3> next{(std::clamp(p.health, 0, 100) + 3) / 4, std::clamp(durability, 0, 800) >> 5,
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
        if (next[i]) write(labels[i], 4 + 4 * i * scale, 191, art.palette()[colors[i]], true, scale, false);
    }
}

void Hud::View::statistics(const Game& game, const Player& p, float scale) {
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

void Hud::View::scanner(const Game& game, float scale) {
    const float left = 318 - 66 * scale;
    // The simulation samples the target before applying a shot. Drawing
    // another sight test after the hit would use a different animation.
    const auto target = [&]() -> const Actor* {
        if (!game.modern || !game.state.ticks) return game.identify();
        const auto& actors = game.floor().actors;
        const auto id = std::size_t(game.state.target);
        return id < actors.size() && actors[id].hostile() ? &actors[id] : nullptr;
    };
    if (const auto* actor = showTarget ? target() : nullptr) {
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
        drawTexture(renderer, mini.image(), left, 180 - 66 * scale, scale);
        write(coordinates({dosPivot(game.state.player.pose), game.state.player.pose.angle}), left + 7 * scale,
              180 - 7 * scale, art.palette()[4], true, scale);
    }
}

void Hud::View::mapPage(const Game& game) {
    map.update(renderer, game, art.palette(), true);
    const auto topLeft = viewport(game);
    const float span = float(200 >> zoom);
    const SDL_FRect src{2.f * topLeft[0], 2.f * topLeft[1], span, span}, dst{60, 0, 200, 200};
    checked(SDL_RenderTexture(renderer, map.image(), &src, &dst));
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
        if (!game.modern) drawTexture(view->renderer, view->lastRow.get(), 0, 199);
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
