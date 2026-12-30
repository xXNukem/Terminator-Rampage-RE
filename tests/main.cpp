#include "visual.h"
#include "assets/data.h"
#include "assets/flc.h"
#include "simulation/game.h"
#include <vortex/core/frame_sequence.h>
#include <algorithm>
#include <cmath>
#include <iostream>
#include <stdexcept>
#include <string>
namespace tr {
void testHud(const Data&);
void testGallery(const Data&, const char*);
void testSession(const Data&, const char*);
void testArt(const Data&);
void testTable(const Data&);
void testPlaneSampling(const Data&);
void testWallSampling(const Data&);
void testSpriteSampling(const Data&);
void testIndexed(const Data&);
void testMaterials(const Data&);
void testAudio(const Data&);
void testSave(const Data&);
void testLevels(const Data&);
void testCampaign(const Data&);
void testCampaignDifficulty(const Data&, int);
void testFidelity(const Data&);
void testEncounters(const Data&);
void testReplay(const Data&);
void testPreferences();
void testSettingsMenu(const char*);
void testBranding(const Data&);

void check(bool value, const char* why) {
    if (!value) throw std::runtime_error(why);
}
template <typename Fn> void bad(Fn fn) {
    try {
        fn();
    } catch (const std::exception&) {
        return;
    }
    throw std::runtime_error("Malformed input accepted");
}
void malformed() {
    Bytes file(21);
    file[0] = 1;
    file[2] = 42;
    file[3] = 'A';
    file[17] = 1;
    check(Data::parse(file).at("A") == Bytes{42}, "Small BSA");
    for (std::size_t n = 0; n < file.size(); ++n)
        bad([&] { Data::parse({file.begin(), file.begin() + n}); });
    for (int i : {0, 3, 17, 20}) {
        auto wrong = file;
        wrong[i] = i == 3 ? '/' : 255;
        bad([&] { Data::parse(wrong); });
    }
    file.insert(file.begin() + 2, 42);
    auto tail = Bytes(file.begin() + 4, file.end());
    file.insert(file.end(), tail.begin(), tail.end());
    file[0] = 2;
    file[22] = 'a';
    bad([&] { Data::parse(file); });
    bad([] {
        const Bytes header(128);
        Film f(header);
    });
}
void testData(const Data& data) {
    const auto& file = data.get("global.bsa");
    check(data.count() == 1119 && file.size() == 8796434 && data.get("GAME.MIF").size() == 155896,
          "Distribution");
    std::size_t pos = 2;
    for (std::size_t i = 8776292; i < file.size(); i += 18) {
        const auto first = file.begin() + i;
        const std::string name(first, std::find(first, first + 14, 0));
        const auto& entry = data.get(name);
        check(!entry.empty() && std::equal(entry.begin(), entry.end(), file.begin() + pos), "Entry content");
        pos += entry.size();
    }
    check(pos == 8776292 && &data.get("biteng.col") == &data.get("BITENG.COL"), "Directory mismatch");
    bad([&] { data.get("../DEFAULT.CFG"); });
}
void testGame(const Data& data) {
    const auto maps = loadLevels(data);
    Game game(maps);
    auto& p = game.state.player;
    const auto start = p.pose;
    Input input;
    input.turn = -start.angle;
    input.forward = 1;
    for (int n = 0; n < 90; ++n) {
        game.tick(input);
        input.turn = 0;
    }
    check(p.pose.pos.x > 18.6 && p.pose.pos.x < 19., "Collision at first door");
    input.use = true;
    input.forward = 0;
    game.tick(input);
    for (unsigned n = 0; n < doorTicks; ++n)
        game.tick({});
    check(game.clear(19, 28), "Door opening");
    Game combat(maps);
    auto& a = combat.floor().actors.emplace_back();
    a.item = 12;
    a.hp = 25;
    a.pos = {17.5, 28.5};
    input = {};
    input.turn = -combat.state.player.pose.angle;
    input.fire = true;
    for (int i = 0; i < 240 && a.hostile(); ++i) {
        input.fire = (i % 20) == 0;
        const auto& camera = combat.state.player.pose;
        input.turn = std::atan2(a.pos.y - camera.pos.y, a.pos.x - camera.pos.x) - camera.angle;
        combat.tick(input);
    }
    check(!a.hostile() && combat.state.player.kills == 1 && combat.state.player.ammo[0] < 643,
          "Shot and damage");
    // INT 1Ch intervals in weaponsB. Count from the accepted trigger
    // through the first eligible repeat, including both five-frame reloads.
    constexpr int periods[] = {6, 4, 6, 6, 20, 8, 22, 4};
    constexpr int switches[] = {0, 20, 24, 24, 20, 18, 20, 20};
    Game sequence(maps);
    sequence.cheat(2);
    for (int gun = 1; gun < 8; ++gun) {
        Input change;
        change.weapon = gun;
        sequence.tick(change);
        int elapsed = 0;
        while (sequence.state.player.raise && elapsed < 100) {
            sequence.tick({});
            ++elapsed;
        }
        check(sequence.state.player.weapon == gun && elapsed == 3 * switches[gun], "DOS switch interval");
    }
    for (int id = 0; id < 8; ++id) {
        Game range(maps);
        auto& user = range.state.player;
        range.cheat(2);
        Input equip;
        equip.weapon = id;
        equip.turn = -user.pose.angle;
        range.tick(equip);
        if (id) {
            for (int i = 0; i < weapons[0].lift * cycleTicks; ++i) {
                check(user.weapon == 0 && user.pendingGun == id &&
                          user.raise == weapons[0].lift * cycleTicks - i,
                      "Lowering old weapon");
                range.tick({0, 0, 0, false, true, false, 7});
            }
            check(user.weapon == id && user.pendingGun == -1 && !user.shots, "Busy weapon switch");
            for (int i = 0; i < weapons[id].lift * cycleTicks; ++i)
                range.tick({});
        }
        check(user.weapon == id && !user.raise, "Weapon selection");
        const int before = user.reserve();
        const int spent = id == 7 ? 100 : 1;
        Input trigger;
        trigger.fire = true;
        range.tick(trigger);
        check(user.shots == 1 && user.cooldown == weapons[id].period && user.reserve() == before - spent,
              "Weapon cadence and ammunition");
        check(range.state.rounds.empty() && user.fired[id] == 1 && user.flash == weapons[id].muzzle,
              "Instant impact");
        range.tick(trigger);
        check(user.shots == 1, "Weapon fired during cooldown");
        for (int t = 2; t < periods[id] * 3; ++t) {
            range.tick({});
            check(user.cooldown == periods[id] * 3 - t, "DOS delay before next trigger");
        }
        const int shots = user.shots;
        range.tick(trigger);
        check(user.shots == shots + 1 &&
                  std::abs(weapons[id].period / tickRate - periods[id] * 65536. / 1193182.) < 1e-10,
              "DOS absolute cadence");
    }
    for (int kind = 2; kind <= 4; ++kind) {
        Game range(maps);
        auto& target = range.floor().actors.emplace_back();
        target.item = 18;
        target.hp = 2000;
        target.pos = {17.4, 28.5};
        auto& user = range.state.player;
        range.cheat(2);
        user.weapon = 6;
        user.grenade = kind;
        Input trigger;
        trigger.turn = -user.pose.angle;
        trigger.fire = true;
        range.tick(trigger);
        const int after = target.hp;
        check(range.state.rounds.empty() && user.ammo[kind] == 998 && user.hits == 1 && after <= 2000 &&
                  after >= 2000 - std::max(0, kind * 50 - 145),
              "Grenade damage interval");
        Input change;
        change.weapon = 7;
        range.tick(change);
        check(user.pendingGun == -1 && user.cooldown, "M30 reload was cancelled");
        while (user.cooldown > 0)
            range.tick({});
        range.tick(change);
        for (int t = 0; t < 80; ++t)
            range.tick({});
        check(user.weapon == 7 && user.hits == 1 && range.state.rounds.empty() && target.hp >= after &&
                  target.hp <= 2000,
              "Weapon switch changed grenade damage");
    }
    // Use real H, N and S entries from the archive and put the prop
    // directly in the firing line in the isolated test world.
    Game scenery(maps);
    const auto& placed = scenery.level().entities;
    const auto prop = std::find_if(placed.begin(), placed.end(), [](const auto& e) {
        return e.item == 0 && e.hp == 20 && e.next >= 0 && e.sound >= 0;
    });
    check(prop != placed.end(), "Missing INF camera fixture");
    auto& camera = scenery.floor().actors.at(std::size_t(prop - placed.begin()));
    camera.pos = {17.4, 28.5};
    Input shot;
    shot.turn = -scenery.state.player.pose.angle;
    shot.fire = true;
    scenery.tick(shot);
    check(camera.hp == 0 && camera.pose == 3 && !camera.gone && !scenery.state.player.kills &&
              std::find(scenery.sounds.begin(), scenery.sounds.end(),
                        scenery.level().sounds.at(prop->sound)) != scenery.sounds.end(),
          "Missing INF destruction event");
    for (int t = 0; t < 109; ++t)
        scenery.tick({});
    check(camera.gone, "Destruction did not finish");
    Game death(maps);
    // 2E2Dh consumes one explosion mirror roll before each zone roll.
    // With seed 59 the thirty-first contact overflows a depleted zone.
    death.state.random = 59;
    for (int i = 0; i < 30; ++i) {
        auto& seeker = death.floor().actors.emplace_back();
        seeker.item = 13;
        seeker.pos = {16.8, 28.5};
        seeker.hp = 50;
    }
    for (int i = 0; i < 150; ++i)
        death.tick({});
    check(death.state.player.health == 25 && death.state.player.armor == 35 &&
              death.state.player.zones == std::array<int, 10>{0, 0, 25, 60, 0, 0, 0, 75, 60, 60},
          "30 contact hits with DOS armor");
    auto& lastSeeker = death.floor().actors.emplace_back();
    lastSeeker.item = 13;
    lastSeeker.pos = {16.8, 28.5};
    lastSeeker.hp = 50;
    for (int tick = 0; tick < 2 * cycleTicks; ++tick)
        death.tick({});
    check(!death.state.player.health && death.state.player.armor == 35, "Lethal overflow on depleted zone");
    const auto replay = [&](int hz) {
        Game g(maps);
        vortex::FixedFrameClock clock;
        for (int frame = 0; frame < 180 * hz; ++frame) {
            const auto steps = clock.take(1. / hz, 1. / tickRate, 1e-8);
            for (unsigned i = 0; i < steps; ++i) {
                auto k = g.state.ticks;
                Input cmd;
                cmd.turn = .013;
                cmd.forward = (k % 120 < 60 ? 1 : -1);
                cmd.fire = k % 90 == 0;
                g.tick(cmd);
            }
        }
        check(g.state.ticks == 9831, "180 seconds of DOS timer pulses");
        return g.state;
    };
    const auto a30 = replay(30);
    for (int hz : {60, 144, 240}) {
        const auto other = replay(hz);
        const auto& one = a30.player;
        const auto& two = other.player;
        check(one.pose.pos.x == two.pose.pos.x && one.pose.pos.y == two.pose.pos.y &&
                  one.pose.angle == two.pose.angle && one.ammo == two.ammo && a30.random == other.random &&
                  a30.floors.front().seen == other.floors.front().seen,
              "Deterministic replay");
    }
}
}
int main(int argc, char** argv) {
    try {
        if (argc == 2 && std::string(argv[1]) == "preferences") {
            tr::testPreferences();
            return 0;
        }
        if (argc == 2 && std::string(argv[1]) == "malformed") {
            tr::malformed();
            return 0;
        }
        if (argc != 3) return 2;
        const tr::Data d(argv[2]);
        const std::string name = argv[1];
        if (name == "data")
            tr::testData(d);
        else if (name == "table")
            tr::testTable(d);
        else if (name == "materials")
            tr::testMaterials(d);
        else if (name == "plane_sampling")
            tr::testPlaneSampling(d);
        else if (name == "wall_sampling")
            tr::testWallSampling(d);
        else if (name == "sprite_sampling")
            tr::testSpriteSampling(d);
        else if (name == "indexed")
            tr::testIndexed(d);
        else if (name == "art")
            tr::testArt(d);
        else if (name == "branding")
            tr::testBranding(d);
        else if (name == "settings")
            tr::testSettingsMenu(argv[2]);
        else if (name == "gallery")
            tr::testGallery(d, argv[2]);
        else if (name == "session")
            tr::testSession(d, argv[2]);
        else if (name == "visual")
            tr::testVisual(d);
        else if (name == "hud")
            tr::testHud(d);
        else if (name == "audio")
            tr::testAudio(d);
        else if (name == "save")
            tr::testSave(d);
        else if (name == "levels")
            tr::testLevels(d);
        else if (name == "game")
            tr::testGame(d);
        else if (name == "fidelity")
            tr::testFidelity(d);
        else if (name == "encounters")
            tr::testEncounters(d);
        else if (name == "replay")
            tr::testReplay(d);
        else if (name == "normal" || name == "hard")
            tr::testCampaignDifficulty(d, name == "normal" ? 1 : 2);
        else if (name == "campaign")
            tr::testCampaign(d);
        else if (name == "films") {
            tr::validateFilms(d);
            for (const auto& file : d.names("FLC")) {
                auto bytes = d.get(file);
                bytes.resize(bytes.size() / 2);
                for (int i = 0; i < 4; ++i)
                    bytes[i] = std::uint8_t(bytes.size() >> (8 * i));
                tr::bad([&] {
                    tr::Film f(bytes);
                    while (f.next()) {}
                });
            }
        } else
            return 2;
        return 0;
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
