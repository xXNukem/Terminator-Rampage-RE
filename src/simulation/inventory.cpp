#include "simulation/game.h"
#include "simulation/notices.h"
#include <algorithm>
#include <numeric>

namespace tr {
void Player::readArmor() {
    armor = std::accumulate(zones.begin(), zones.end(), 0) / 8;
}
void Player::toggleMode() {
    if (!(0x8c & (1 << weapon))) return;
    autofire = !autofire;
    modes ^= 1 << weapon;
}
int Player::reserve() const {
    const int slot = weapons.at(weapon).ammo;
    return slot < 0 ? energy : ammo.at(slot == 2 ? grenade : slot);
}
void Game::select(int w) {
    auto& p = state.player;
    if (w < 0 || w > 7 || !(p.owned & (1 << w))) return;
    if (w == 7 && p.weapon == w) {
        p.power = p.power % 4 + 1;
    } else if (w == 6 && p.weapon == w) {
        p.grenade = 2 + (p.grenade - 1) % 3;
    } else if (w != p.weapon) {
        // 1530h and 1C2Ah both play the OLD weapon's UP film backwards.
        p.pendingGun = w;
        p.raise = weapons[p.weapon].lift * cycleTicks;
        p.flash = p.cooldown = 0;
    }
}
void Game::drop(const Actor& actor) {
    constexpr int pickup[] = {8, 0, 7, 8, 10, 11, 0};
    const int id = pickup[actor.item - 12];
    if (random(100) > 5 * state.number || !id) return;
    const auto& m = level();
    const int cell = int(actor.pos.x) + int(actor.pos.y) * m.width;
    const auto resource =
        std::find_if(m.flats.begin(), m.flats.end(), [&](const Placement& f) { return f.item == id; });
    if (resource == m.flats.end()) return;
    // 39FB..3A5E writes only to an empty MAP1 slot. Runtime occupants can
    // have vacated a placement that is still present in the immutable MIF.
    const auto raw = m.cells.at(cell).map1;
    if (raw && (raw >> 8) != 0x80) return;
    auto& world = floor();
    if (std::any_of(world.loot.begin(), world.loot.end(), [&](const auto& d) { return d.index == cell; }))
        return;
    for (const auto& a : world.actors) {
        if (!a.gone && !a.targetable() && int(a.pos.x) + int(a.pos.y) * m.width == cell) return;
    }
    world.loot.push_back({cell, int(resource - m.flats.begin())});
}
void Game::addAmmo(int id) {
    auto& p = state.player;
    static constexpr int slots[] = {1, 0, 2, 3, 4};
    static constexpr int minimum[] = {1, 10, 1, 1, 1}, maximum[] = {5, 30, 4, 2, 2};
    const int index = id - 7, count = minimum[index] + random(maximum[index] - minimum[index] + 1);
    auto& ammo = p.ammo[slots[index]];
    if (ammo >= 65535) return;
    ammo = std::min(65535, ammo + count);
    say(notices::pickups[index].text);
}
void Game::collect() {
    auto& p = state.player;
    auto& drops = floor().loot;
    const int cell = int(p.pose.pos.x) + int(p.pose.pos.y) * level().width;
    for (auto it = drops.begin(); it != drops.end(); ++it)
        if (it->index == cell) {
            addAmmo(level().flats.at(it->flat).item);
            drops.erase(it);
            sound(30);
            break;
        }
    for (auto& actor : floor().actors) {
        const int id = actor.item;
        if (actor.gone || id <= 0 || id > 39 || (id >= 12 && id <= 18) ||
            int(actor.pos.x) != int(p.pose.pos.x) || int(actor.pos.y) != int(p.pose.pos.y))
            continue;
        if (id <= 6) {
            if (p.owned & (1 << id)) continue;
            p.owned |= 1 << id;
            select(id);
        } else if (id <= 11) {
            addAmmo(id);
        } else if (id <= 24) {
            const int gain = id < 21 ? 25 : id < 23 ? 10 : 5;
            if (id & 1) {
                if (p.health >= 100) continue;
                p.health = std::min(100, p.health + gain);
            } else {
                if (p.armor >= 100) continue;
                for (int i = 0; i < 10; ++i)
                    p.zones[i] = std::min(zoneMaximum[i], p.zones[i] + gain);
                p.readArmor();
            }
            say(notices::pickups[5 + id - 19].text);
            p.score += 50 * (state.number - 1);
        } else if (id == 25) {
            floor().card = true;
            p.score += 100 * (state.number - 1);
        } else {
            p.parts |= 1 << (id - 26);
            if (p.parts == allParts && !(p.owned & 128)) {
                p.owned |= 128;
                select(7);
                sounds.emplace_back("VTECDONE");
            }
        }
        actor.gone = true;
        sound(30);
    }
}
}
