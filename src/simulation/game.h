#pragma once
#include "simulation/levels.h"
#include "simulation/random.h"
#include <vortex/core/geometry/slide.h>
#include <vortex/core/geometry/sliding_opening.h>
#include <array>
#include <cstdint>
#include <string>
#include <vector>

namespace tr {
using vortex::Point;
// AFBbh saves the BIOS counter. B12Ch..B14Ah waits two increments
// with the standard 81ACh flags. Keep the six substeps used by TRSV3.
constexpr int cycleTicks = 6;
constexpr double tickRate = cycleTicks * 1193182. / (2 * 65536.);
constexpr int walkTicks = 16; // Whole substeps to cross a cell at 49 or 50 units per cycle.
constexpr int zoneMaximum[] = {60, 85, 85, 120, 60, 60, 75, 75, 90, 90};
constexpr unsigned doorTicks = 7 * cycleTicks;
constexpr int allParts = 0x3fff;
struct Input {
    double forward = 0, right = 0, turn = 0;
    bool use = false, fire = false, run = false;
    int weapon = -1;
    bool uniformMovement = false;
};
struct Weapon {
    const char* name;
    const char* art;
    const char* sound;
    int low, high, period, ammo;
    int muzzle, lift;
};
extern const std::array<Weapon, 8> weapons;
struct Enemy {
    const char* name;
    const char* art;
    int hp, defense, lethal, points, attack, fall, death;
    double speed, reach;
    int delay, low, high, accuracy, recovery;
};
extern const std::array<Enemy, 7> enemies;
struct Pose {
    Point pos{};
    double angle = 0;
};
struct Player {
    Pose pose;
    int fallOffset = 0, fallSpeed = 4;
    int pendingGun = -1; // DS:1004 during the reverse UP cycle
    int health = 100, armor = 100, weapon = 0, owned = 1, parts = 0, grenade = 2, heat = 0;
    int cooldown = 0, flash = 0, hurt = 0, raise = 0, score = 0, kills = 0, shots = 0, hits = 0;
    std::array<int, 5> ammo{643, 46, 14, 17, 34};
    std::array<int, 10> zones{60, 85, 85, 120, 60, 60, 75, 75, 90, 90};
    std::array<int, 8> fired{}, landed{};
    std::array<int, 7> destroyed{};
    int energy = 1000, modes = 0x8c, bob = 0, detonation = 0;
    bool trigger = false;
    void readArmor();
    void toggleMode();
    bool autofire = true;
    int power = 2;
    bool unlimited = false, invulnerable = false;
    int reserve() const;
    bool automatic() const {
        return weapon == 1 || weapon == 5 || (autofire && (weapon == 2 || weapon == 3 || weapon == 7));
    }
};
struct Actor {
    Point pos{};
    int item = 0, hp = 0, cooldown = 0, alarm = 0, pose = 0, age = 0;
    double angle = 0;
    bool gone = false, transformed = false, alerted = false, dropped = false;
    // As in the DOS records, aerial actors use the animation counters
    // for flight. TRSV3 stores all three values within their original ranges.
    int recovery = 0, burst = 0, attackFrame = 0;
    int& skimmerHeight() { return recovery; }
    int skimmerHeight() const { return recovery; }
    int& flightStep() { return burst; }
    int& skimmerPattern() { return attackFrame; }
    int& seekerPhase() { return recovery; }
    int seekerPhase() const { return recovery; }
    int& seekerFrame() { return burst; }
    int seekerFrame() const { return burst; }
    Point destination{}; // DOS actor +06/+08. A zero X clears the movement order.
    // Signed octant committed to +1Ah before turning. 5 requests the
    // legacy projection from position and heading if no octant was saved.
    int viewDirection = 5;
    bool sighted = false;  // Actor +14h, bit 4. Kept outside the perception radius.
    int flightHeading = 0; // Skimmer's steering target, DOS actor +12h.
    // At a waypoint 3BBBh finishes the current stride after clearing +06.
    static constexpr int finishingStride = 2;
    static constexpr int leaning = 0x100;
    bool walking() const { return alarm != leaning && (destination.x || alarm == finishingStride); }
    bool targetable() const { return item >= 12 && item <= 18 && pose != 3 && !gone; }
    bool destructible() const { return item == 0 && hp > 0 && !gone; }
    bool hostile() const { return targetable() && hp >= 0; }
};
struct Door {
    int index = 0, hold = 0;
    vortex::SlidingOpening motion{doorTicks, 0, false};
};
struct Drop {
    int index = 0, flat = 0;
};
struct Floor {
    // Sorted by cell index when the level is loaded, including restored games.
    const Door* doorAt(int index) const;
    Door* doorAt(int index);
    std::vector<Drop> loot;
    std::vector<Door> doors;
    std::vector<Actor> actors;
    Bytes seen;
    bool card = false;
};
struct Round {
    Point pos{}, speed{};
    int life = 0, kind = 0;
};
struct ImpactLight {
    Point pos;
    int radius, ticks;
};
struct Pursuit {
    int floor = 0, x = 0, y = 0, door = -1;
    bool wide = false;
    std::uint32_t low = 0, high = 0;
};
struct State {
    Pursuit pursuit;
    std::string callsign = "PLAYER", description;
    Player player;
    int number = 1, difficulty = 1, combat = 0, target = -1;
    std::uint32_t ticks = 0, random = dosRandom::seed, randomDraws = 0;
    std::uint32_t randomSeed = dosRandom::seed;
    void startRandom(std::uint32_t origin) {
        randomSeed = origin | 1u;
        // The DOS menu has already drawn one word (216Dh) on game entry.
        randomDraws = 1;
        random = dosRandom::stateAt(randomDraws, randomSeed);
    }
    bool won = false;
    std::vector<Floor> floors;
    std::vector<Round> rounds;
    std::vector<ImpactLight> impacts;
};
struct Face {
    vortex::Segment line;
    int material;
    bool masked = false, box = false;
};
struct Game {
    const std::vector<Level>& levels;
    State state;
    Pose previous;
    Point lampOrigin{}; // Last eye position that changed the EE26h sector sum.
    std::string notice;
    int noticeTicks = 0;
    int shotIndex = -1;
    bool scoreOnArrival = false;
    // Session policy, independent of the save format and DOS replay state.
    bool modern = false;
    std::vector<std::string> sounds;
    std::vector<Face> faces;
    std::uint64_t revision = 0;
    explicit Game(const std::vector<Level>& maps, int number = 1, int difficulty = 1);
    void tick(Input input);
    void impactLight(Point pos, int radius, int cycles);
    void cheat(int code);
    bool facingDoor() const;
    const Actor* identify() const;
    const Actor* aimTarget() const;
    void rebuild();
    std::size_t staticCount() const { return fixedFaces; }
    void say(std::string text);
    bool visible(Point, Point) const;
    bool clear(int x, int y) const;
    const Level& level() const { return levels.at(state.number - 1); }
    const Floor& floor() const { return state.floors.at(state.number - 1); }
    Floor& floor() { return state.floors.at(state.number - 1); }
    Pose camera(double fraction) const;

private:
    std::vector<vortex::Segment> barriers, local;
    std::size_t fixedFaces = 0;
    void updateDoors();
    bool openDoor(int index, int hold);
    void publishDoors();
    void visit();
    void use();
    void advanceHeight();
    int interaction() const;
    void collect();
    void addAmmo(int);
    void drop(const Actor&);
    void select(int weapon);
    void attack(bool extra = false);
    void advanceLegacyRounds();
    void blast(const Round&);
    void wound(Actor&, int);
    void damage(int);
    struct EnemyTurn;
    void think();
    bool advanceActor(Actor&, bool cycle, Point player);
    void updatePursuit(Point player);
    Point destination(Point from, Point player, bool seen, bool evade);
    void shoot(Actor&);
    bool advanceBurst(Actor&, bool);
    void sound(int id);
    int random(int n);
    Point move(Point, Point, double);
    Point moveActor(Point, Point, bool opensDoors);
};
}
