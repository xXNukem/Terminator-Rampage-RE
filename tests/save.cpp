#include "persistence/save.h"
#include <cstdlib>
#include "simulation/game.h"
#include "simulation/target.h"

#include <algorithm>
#include <array>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <stdexcept>
#include <string>
#include <system_error>

namespace tr {
namespace {
namespace fs = std::filesystem;
struct Temporary {
    fs::path directory;
    Temporary() {
        const auto key = std::chrono::steady_clock::now().time_since_epoch().count();
        directory = fs::temp_directory_path() / ("rampage-save-test-" + std::to_string(key));
        if (!fs::create_directory(directory)) throw std::runtime_error("Cannot reserve save test directory");
    }
    ~Temporary() {
        std::error_code ignored;
        fs::remove_all(directory, ignored);
    }
};

void checkSave(bool valid, const char* message) {
    if (!valid) throw std::runtime_error(message);
}

Bytes readSave(const fs::path& path) {
    std::ifstream in(path, std::ios::binary);
    checkSave(bool(in), "Missing test save");
    return Bytes(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
}

template <class Test> void mustFail(Test test) {
    try {
        test();
    } catch (const std::runtime_error&) {
        return;
    }
    throw std::runtime_error("Unexpected success in invalid save case");
}

void corrupt(const fs::path& path, const Bytes& contents) {
    std::ofstream out(path, std::ios::binary);
    out.write(reinterpret_cast<const char*>(contents.data()), std::streamsize(contents.size()));
    out.close();
    checkSave(bool(out), "Cannot construct corrupt test save");
}
void checkReturn(const std::vector<Level>& levels) {
    Temporary temp;
    Game g(levels);
    const auto resume = [&] {
        save(g, temp.directory / "lift.sav");
        load(g, temp.directory / "lift.sav");
    };
    const auto index = [&](int x, int y) {
        const auto& actors = g.floor().actors;
        const auto it = std::find_if(actors.begin(), actors.end(),
                                     [&](const Actor& a) { return int(a.pos.x) == x && int(a.pos.y) == y; });
        checkSave(it != actors.end(), "Missing lift fixture");
        return std::size_t(it - actors.begin());
    };
    // Same objects and landing as the 1 -> 2 -> 1 -> 2 DOS capture.
    const auto ammo = index(16, 30), sofa = index(41, 8), killed = index(40, 2), injured = index(61, 3);
    auto& p = g.state.player;
    p.pose.pos = {16.5, 30.5};
    g.tick({});
    const auto supply = p.ammo;
    checkSave(supply[0] > 643 && g.floor().actors[ammo].gone, "Pickup before departure");
    g.floor().actors[sofa].gone = true;
    g.floor().actors[killed].gone = true;
    g.floor().actors[injured].hp = 7;
    g.floor().doors.front().motion = vortex::SlidingOpening(doorTicks, doorTicks, true);
    p.pose = {{12476. / 128., 7752. / 128.}, 0};
    g.rebuild();
    resume();
    checkSave(g.floor().actors[ammo].gone && g.floor().actors[sofa].gone &&
                  g.floor().actors[injured].hp == 7 && g.floor().doors.front().motion.open(),
              "Restoring without travelling reset the world");
    const auto cross = [&](int destination, bool score) {
        Input use;
        use.turn = -g.state.player.pose.angle;
        use.use = true;
        g.tick(use);
        checkSave(g.state.number == destination && g.scoreOnArrival == score, "SCORE or destination");
        resume();
        checkSave(g.state.player.ammo == supply && g.state.player.pose.pos.x == 12476. / 128. &&
                      std::abs(g.state.player.pose.angle) > 3.14,
                  "Lift changed inventory or pivot");
    };
    cross(2, true);
    cross(1, false);
    checkSave(!g.floor().actors[ammo].gone && !g.floor().actors[sofa].gone && g.floor().actors[killed].gone &&
                  g.floor().actors[injured].hp == 50 && !g.floor().doors.front().motion.travel(),
              "Re-entering the map did not restore DOS state");
    cross(2, false);
}
} // namespace

void testSave(const Data& data) {
    auto levels = loadLevels(data);
    checkReturn(levels);
    Game first(levels);
    Temporary temp;
    const auto slot = temp.directory / "slots" / "1.sav";
    const auto other = temp.directory / "2.sav";
    const auto bad = temp.directory / "bad.sav";

    for (int i = 0; i < 50; ++i)
        first.tick({0.3, 0, 0.01, false, i % 23 == 0});
    auto& p = first.state.player;
    p.health = 61;
    p.zones.fill(21);
    p.readArmor();
    p.energy = 713;
    p.heat = 28;
    p.bob = 34;
    p.fired[3] = 11;
    p.landed[3] = 9;
    p.destroyed[1] = 7;
    p.modes = 0x84;
    auto& enemy = first.state.floors.back().actors.at(1);
    enemy.transformed = true;
    enemy.alerted = true;
    enemy.pose = 5;
    enemy.recovery = 3;
    p.parts = 0x1042;
    p.ammo[2] = 4;
    p.autofire = false;
    p.power = 2;
    p.invulnerable = true;
    first.state.floors.back().card = true;
    first.state.floors.back().actors.at(0).gone = true;
    first.state.floors.back().seen.at(7) = 1;
    auto& doors = first.floor().doors;
    doors.at(0).motion.aim(true); // opening intent with travel still zero
    doors.at(0).hold = 180;
    doors.at(1).motion = vortex::SlidingOpening(doorTicks, 11, false);
    first.state.rounds.push_back({p.pose.pos, {0.6, 0.8}, 10, 2});
    first.state.callsign = "KYLE";
    first.state.description = "REACTOR LEVEL";
    first.state.floors.back().actors[1].destination = {10.5, 2.5};
    p.pendingGun = 0;
    p.raise = 3;
    p.fallOffset = 10;
    p.fallSpeed = 8;
    first.rebuild();
    save(first, slot);
    const auto saved = readSave(slot);

    Game resumed(levels, 32);
    resumed.sounds.emplace_back("BEEP");
    load(resumed, slot);
    const auto& restored = resumed.state.player;
    checkSave(resumed.state.number == 1 && restored.health == 61 && restored.armor == 26 &&
                  restored.parts == 0x1042 && restored.ammo[2] == 4 && restored.invulnerable,
              "Player save");
    checkSave(!restored.autofire && restored.power == 2, "Firing controls lost");
    checkSave(resumed.state.ticks == 50 && resumed.state.random == first.state.random &&
                  resumed.previous.pos.x == p.pose.pos.x && resumed.previous.angle == p.pose.angle,
              "Timing, RNG and previous pose");
    const auto& remote = resumed.state.floors.back();
    checkSave(restored.zones == p.zones && restored.energy == 713 && restored.modes == 0x84 &&
                  restored.fired == p.fired && restored.landed == p.landed &&
                  restored.destroyed == p.destroyed && restored.bob == 34,
              "Lost TRSV2 player fields");
    checkSave(remote.actors[1].transformed && remote.actors[1].alerted && remote.actors[1].pose == 5 &&
                  remote.actors[1].recovery == 3,
              "Lost AI state");
    checkSave(resumed.state.callsign == "KYLE" && resumed.state.description == "REACTOR LEVEL" &&
                  remote.actors[1].destination.y == 2.5 && restored.pendingGun == 0 && restored.raise == 3 &&
                  restored.fallOffset == 10 && restored.fallSpeed == 8,
              "TRSV3 extension");
    checkSave(remote.card && remote.actors.at(0).gone && remote.seen.at(7), "Unloaded floor persistence");
    checkSave(resumed.sounds.empty() && resumed.state.rounds.at(0).speed.y == 0.8 &&
                  resumed.floor().doors.at(1).motion.closing() && resumed.faces.size() == first.faces.size(),
              "Door, projectile and derived geometry");
    save(resumed, other);
    checkSave(readSave(other) == saved, "Noncanonical save round trip");

    for (int tick = 0; tick < 600; ++tick) {
        const Input input{0.65, 0.25, 0.03, false, tick % 7 == 0, tick % 100 < 25};
        first.tick(input);
        resumed.tick(input);
        if (!tick) {
            checkSave(resumed.floor().doors[0].motion.travel() == 1 &&
                          resumed.floor().doors[1].motion.travel() == 10,
                      "Door direction lost");
        }
        checkSave(first.sounds == resumed.sounds, "Resumed sound event mismatch");
    }
    save(first, slot);
    save(resumed, other);
    const auto later = readSave(other);
    checkSave(later == readSave(slot) && later != saved && resumed.state.ticks == 650,
              "Continuation mismatch");

    if (const char* old = std::getenv("TR_V1_PATH")) {
        Game legacy(levels);
        load(legacy, old);
        checkSave(legacy.state.ticks == 1 && legacy.state.player.ammo[0] == 50 &&
                      legacy.state.player.zones[3] == 120 && legacy.state.player.energy == 1000,
                  "TRSV1 migration");
        save(legacy, other);
        load(legacy, other);
        checkSave(legacy.state.player.ammo[0] == 50, "TRSV2 lost legacy inventory");
    }
    if (const char* old = std::getenv("TR_V2_PATH")) {
        const auto original = readSave(old);
        Game legacy(levels);
        load(legacy, old);
        const auto& player = legacy.state.player;
        checkSave(original.at(4) == 2 && legacy.state.ticks == 1 && player.ammo[0] == 643 &&
                      player.pendingGun == -1 && player.fallOffset == 0 && player.fallSpeed == 4 &&
                      legacy.state.callsign == "PLAYER",
                  "TRSV2 migration");
        save(legacy, other);
        load(legacy, other);
        checkSave(readSave(other).at(4) == 3 && readSave(old) == original,
                  "Migration touched the original slot");
    }
    auto bytes = saved;
    bytes.at(bytes.size() / 2) ^= 0x80;
    corrupt(bad, bytes);
    mustFail([&] { load(resumed, bad); });
    bytes.resize(27);
    corrupt(bad, bytes);
    mustFail([&] { load(resumed, bad); });
    levels.back().cells.front().flor ^= 1;
    mustFail([&] { load(resumed, slot); });
    levels.back().cells.front().flor ^= 1;
    save(resumed, other);
    checkSave(readSave(other) == later, "Failed load changed live state");

    first.state.player.power = 0;
    mustFail([&] { save(first, slot); });
    first.state.player.power = 5;
    mustFail([&] { save(first, slot); });
    first.state.player.power = 4;
    first.state.player.weapon = 8;
    mustFail([&] { save(first, slot); });
    checkSave(readSave(slot) == later, "Failed save overwrote slot");

    // Historical TRSV3 stores the odd residue, even at draw 511. Preserve
    // that continuation independently of the new queue's refill boundary.
    Game queue(levels);
    auto& state = queue.state;
    state.random = 0x66bf338du;
    save(queue, other);
    load(resumed, other);
    auto& restoredQueue = resumed.state;
    checkSave(restoredQueue.randomDraws == dosRandom::linear &&
                  dosRandom::advance(restoredQueue.random, restoredQueue.randomDraws) == 0x02a5,
              "Legacy TRSV3 random continuation");
    if (const char* old = std::getenv("TR_V3_PATH")) {
        const auto original = readSave(old);
        load(resumed, old);
        checkSave(original.at(4) == 3 && restoredQueue.randomDraws == dosRandom::linear,
                  "Expected historical TRSV3 slot");
        save(resumed, other);
        checkSave(readSave(other) == original && readSave(old) == original, "TRSV3 slot changed");
    }
    if (const char* old = std::getenv("TR_004_PATH")) {
        const auto original = readSave(old);
        load(resumed, old);
        checkSave(original.at(4) == 3 && restoredQueue.randomDraws == 511 &&
                      restoredQueue.randomSeed == 1993 && restoredQueue.random == 1723806605,
                  "TR-004 pre-refill queue");
        save(resumed, other);
        checkSave(readSave(other) == original && readSave(old) == original, "TR-004 slot changed");
        checkSave(dosRandom::advance(restoredQueue.random, restoredQueue.randomDraws) ==
                      (dosRandom::stateAt(512) >> 16),
                  "TR-004 refill");
    }

    // Independent sequential oracle for 7C10h. Draw 512 returns word 768,
    // then only the first half of the 512-word table changes.
    std::array<std::uint32_t, 1281> words{};
    words[0] = state.random = 1993;
    for (std::size_t n = 1; n < words.size(); ++n)
        words[n] = words[n - 1] * 0x006d002du;
    for (unsigned n = 1; n <= 1536; ++n) {
        if (n == 512 || n == 513 || n == 769 || n == 1024) {
            save(queue, other);
            load(resumed, other);
            checkSave(restoredQueue.randomDraws == n - 1 && restoredQueue.random == state.random,
                      "TRSV3 random queue cursor");
        }
        unsigned word = n;
        if (n == 512) word = 768;
        if (n > 768 && n < 1024) word = n - 512;
        if (n > 1024 && n <= 1280) word = n - 256;
        if (n > 1280 && n < 1536) word = n - 1024;
        if (n == 1536) word = 1280;
        const auto value = dosRandom::advance(state.random, state.randomDraws);
        checkSave(value == words[word] >> 16 && state.random == words[word], "DOS random queue");
        if (n >= 512)
            checkSave(dosRandom::advance(restoredQueue.random, restoredQueue.randomDraws) == value,
                      "Resumed queue diverged");
    }

    // Preserve the explosion's anchor independently of the spent Seeker
    // record in mid-animation and keep the original zero-cooldown layout.
    Game contact(levels, 4);
    auto& actors = contact.floor().actors;
    const auto it = std::find_if(actors.begin(), actors.end(), [](const auto& a) { return a.item == 13; });
    checkSave(it != actors.end(), "Missing Seeker");
    const auto index = std::size_t(it - actors.begin());
    it->pose = 3;
    it->hp = 0;
    it->age = 3 * cycleTicks;
    it->seekerPhase() = 25;
    it->cooldown = 23;
    save(contact, other);
    load(resumed, other);
    const auto& effect = resumed.floor().actors.at(index);
    checkSave(flightHeight(effect) == 2 && effect.seekerPhase() == 25 && effect.age == 3 * cycleTicks,
              "Seeker explosion height, phase or age");
    it->cooldown = 0;
    save(contact, other);
    load(resumed, other);
    checkSave(flightHeight(resumed.floor().actors.at(index)) == 0, "Historical Seeker height");
}
}
