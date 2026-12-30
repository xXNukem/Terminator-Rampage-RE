#include "persistence/save.h"
#include "persistence/storage.h"
#include "simulation/game.h"
#include "simulation/dos_angles.h"
#include "simulation/random.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <limits>
#include <stdexcept>
#include <string>
#include <system_error>
#include <type_traits>
#include <utility>
#include <vector>

namespace tr {
namespace {
namespace fs = std::filesystem;
constexpr std::uint32_t signature = 0x56535254; // TRSV on disk
constexpr std::uint32_t version = 4;
constexpr std::size_t maxBytes = 16 * 1024 * 1024;
static_assert(sizeof(double) == 8 && std::numeric_limits<double>::is_iec559);
static_assert(sizeof(int) == 4 && sizeof(unsigned) == 4);

void verify(bool ok) {
    if (!ok) throw std::runtime_error("Invalid or incompatible Rampage save");
}

// Detect accidental damage and mismatched map revisions. This is a local
// consistency check. Every count and reference is also checked after decoding.
std::uint32_t checksum(const Bytes& data) {
    std::uint32_t hash = 2166136261u;
    for (auto byte : data)
        hash = (hash ^ byte) * 16777619u;
    return hash;
}

struct Writer {
    Bytes bytes;
    void put(std::uint32_t value) {
        for (int shift = 0; shift < 32; shift += 8)
            bytes.push_back(std::uint8_t(value >> shift));
    }
    void put(int value) { put(std::uint32_t(value)); }
    void put(bool value) { bytes.push_back(value ? 1 : 0); }
    void put(double value) {
        std::uint64_t raw;
        std::memcpy(&raw, &value, sizeof(raw));
        put(std::uint32_t(raw));
        put(std::uint32_t(raw >> 32));
    }
    void put(Point point) {
        put(point.x);
        put(point.y);
    }
    void put(const std::string& value) {
        put(std::uint32_t(value.size()));
        bytes.insert(bytes.end(), value.begin(), value.end());
    }
    void put(const Bytes& data) { bytes.insert(bytes.end(), data.begin(), data.end()); }
    template <class... T> void operator()(const T&... fields) { (put(fields), ...); }
};

struct Reader {
    const Bytes& bytes;
    std::size_t pos{};
    std::uint32_t word() {
        verify(bytes.size() - pos >= 4);
        std::uint32_t value = 0;
        for (int shift = 0; shift < 32; shift += 8)
            value |= std::uint32_t(bytes[pos++]) << shift;
        return value;
    }
    void get(std::uint32_t& value) { value = word(); }
    void get(int& value) {
        const auto raw = word();
        value = raw < 0x80000000u ? int(raw) : -1 - int(~raw);
    }
    void get(bool& value) {
        verify(pos < bytes.size() && bytes[pos] <= 1);
        value = bytes[pos++] != 0;
    }
    void get(double& value) {
        std::uint64_t raw = word();
        raw |= std::uint64_t(word()) << 32;
        std::memcpy(&value, &raw, sizeof(value));
        verify(std::isfinite(value));
    }
    void get(Point& point) {
        get(point.x);
        get(point.y);
    }
    void get(std::string& value) {
        const auto length = word();
        verify(length <= 24 && length <= bytes.size() - pos);
        value.assign(bytes.begin() + pos, bytes.begin() + pos + length);
        pos += length;
    }
    void get(Bytes& data) {
        verify(data.size() <= bytes.size() - pos);
        std::copy_n(bytes.data() + pos, data.size(), data.begin());
        pos += data.size();
    }
    template <class... T> void operator()(T&... fields) { (get(fields), ...); }
};

std::uint32_t campaignId(const std::vector<Level>& levels, bool legacy) {
    Writer writer;
    for (const auto& map : levels) {
        writer(map.number, map.width, map.height);
        for (const auto& cell : map.cells)
            writer(std::uint32_t(cell.map1) | (std::uint32_t(cell.flor) << 16));
        for (const auto& placement : map.entities) {
            // TRSV1 used a one-based FLOR index on level 9's D114 diagonal.
            const bool old = legacy && map.number == 9 && placement.x == 58.5f && placement.y == 53.5f &&
                             placement.item == 19;
            writer(double(placement.x), double(placement.y), old ? 21 : placement.item,
                   placement.flat - int(old));
        }
    }
    return checksum(writer.bytes);
}

template <class IO> void expected(IO& io, std::size_t value) {
    verify(value <= std::numeric_limits<std::uint32_t>::max());
    auto serialized = std::uint32_t(value);
    io(serialized);
    verify(serialized == value);
}

void checkPosition(const Level& map, Point point) {
    verify(point.x >= 0 && point.x < map.width && point.y >= 0 && point.y < map.height);
}

template <class IO, class PlayerType>
void playerFields(IO& io, PlayerType& player, const Level& map, bool legacy) {
    io(player.pose.pos, player.pose.angle, player.health, player.armor, player.weapon, player.owned,
       player.parts, player.grenade, player.heat, player.cooldown, player.flash, player.hurt, player.raise,
       player.score, player.kills, player.shots, player.hits);
    for (auto& ammo : player.ammo) {
        io(ammo);
        verify(ammo >= 0 && ammo <= 1000000);
    }
    io(player.autofire, player.power, player.unlimited, player.invulnerable);
    if (!legacy) {
        io(player.energy, player.modes, player.bob, player.detonation, player.trigger);
        verify(player.energy >= 0 && player.energy <= 1000 && !(player.modes & ~0x8c) && player.bob >= 0 &&
               player.bob < 16 * cycleTicks && player.detonation >= 0 && player.detonation <= cycleTicks);
        for (int i = 0; i < 10; ++i) {
            io(player.zones[i]);
            verify(player.zones[i] >= 0 && player.zones[i] <= zoneMaximum[i]);
        }
        auto stats = [&](auto& counts) {
            for (auto& n : counts) {
                io(n);
                verify(n >= 0 && n <= 65535);
            }
        };
        stats(player.fired);
        stats(player.landed);
        stats(player.destroyed);
    } else if constexpr (std::is_same_v<IO, Reader>) {
        verify(player.armor >= 0 && player.armor <= 100 && player.heat >= 0 && player.heat <= 100);
        int residue = 0;
        for (int i = 0; i < 10; ++i) {
            residue += zoneMaximum[i] * player.armor;
            player.zones[i] = residue / 100;
            residue %= 100;
        }
        player.energy = 1000 - player.heat * 10;
        player.modes = player.autofire ? 0x8c : 0;
    }
    verify(player.power >= 1 && player.power <= 4);
    checkPosition(map, player.pose.pos);
    verify(std::abs(player.pose.angle) <= 1e9 && player.weapon >= 0 && player.weapon < int(weapons.size()));
    verify(player.owned >= 0 && player.owned < 256 && (player.owned & (1 << player.weapon)));
    verify(player.parts >= 0 && player.parts <= allParts);
    verify(player.grenade >= 2 && player.grenade <= 4 && player.heat >= 0 && player.heat <= 100);
    for (int value : {player.health, player.armor, player.grenade, player.heat, player.cooldown, player.flash,
                      player.hurt, player.raise, player.score, player.kills, player.shots, player.hits})
        verify(value >= -1000000 && value <= 1000000000);
}

bool aimsOpen(vortex::SlidingOpening motion) {
    // closing() is false at rest even if an open command is pending.
    motion.advance(1);
    return motion.travel() != 0 && !motion.closing();
}

void doorFields(Writer& io, const Door& door) {
    io(door.index, door.hold, door.motion.travel(), aimsOpen(door.motion));
}

void doorFields(Reader& io, Door& door) {
    int index{};
    unsigned travel{};
    bool opening{};
    io(index, door.hold, travel, opening);
    verify(door.index == index && travel <= doorTicks && std::abs(double(door.hold)) <= 1000000);
    door.motion = vortex::SlidingOpening(doorTicks, travel, opening);
}

template <class IO, class FloorType>
void floorFields(IO& io, FloorType& floor, const Level& map, bool legacy) {
    io(floor.card);
    expected(io, floor.seen.size());
    io(floor.seen);
    verify(std::all_of(floor.seen.begin(), floor.seen.end(), [](auto cell) { return cell <= 1; }));
    expected(io, floor.doors.size());
    for (auto& door : floor.doors) {
        doorFields(io, door);
        if constexpr (std::is_same_v<IO, Reader>) {
            if (legacy) {
                verify(door.motion.travel() <= 32);
                door.motion = vortex::SlidingOpening(doorTicks, (door.motion.travel() * doorTicks + 16) / 32,
                                                     aimsOpen(door.motion));
                door.hold = 0;
            }
        }
    }
    if (!legacy) {
        auto count = std::uint32_t(floor.loot.size());
        io(count);
        verify(count <= map.cells.size());
        if constexpr (std::is_same_v<IO, Reader>) floor.loot.resize(count);
        Bytes occupied(map.cells.size());
        for (auto& d : floor.loot) {
            io(d.index, d.flat);
            verify(d.index >= 0 && std::size_t(d.index) < map.cells.size() && !occupied[d.index]);
            occupied[d.index] = 1;
            verify(d.flat >= 0 && std::size_t(d.flat) < map.flats.size());
            const int item = map.flats[d.flat].item;
            verify(item >= 7 && item <= 11);
        }
    }
    expected(io, floor.actors.size());
    verify(floor.actors.size() == map.entities.size());
    for (std::size_t i = 0; i < floor.actors.size(); ++i) {
        auto& actor = floor.actors[i];
        io(actor.pos, actor.item, actor.hp, actor.cooldown, actor.alarm, actor.pose, actor.age, actor.angle,
           actor.gone);
        checkPosition(map, actor.pos);
        const int original = map.entities[i].item;
        if (!legacy) {
            io(actor.transformed, actor.alerted, actor.recovery, actor.dropped, actor.burst,
               actor.attackFrame);
            verify(actor.burst >= 0 && actor.burst <= 21 && actor.attackFrame >= 0 && actor.attackFrame <= 9);
            verify(actor.recovery >= 0 && actor.recovery <= 20 * cycleTicks);
        } else if constexpr (std::is_same_v<IO, Reader>) {
            if (map.number == 9 && map.entities[i].x == 58.5f && map.entities[i].y == 53.5f &&
                original == 19 && actor.item == 21)
                actor.item = 19;
            if (original == 15 && actor.item == 14) {
                actor.item = 15;
                actor.transformed = true;
            }
            actor.alerted = actor.alarm > 0;
            actor.dropped = actor.gone || actor.pose == 3;
        }
        verify(actor.item == original || (original == 15 && actor.item == 14));
        verify(std::abs(actor.angle) <= 1e9 && actor.pose >= 0 && actor.pose <= 6);
        for (int value : {actor.hp, actor.cooldown, actor.alarm, actor.pose, actor.age})
            verify(value >= -1000000 && value <= 1000000000);
    }
}

// Preserve the old byte representation whenever TRSV3 describes the
// complete continuation, including unmodified historical saves.
bool needsExtendedState(const Game& game) {
    const auto& state = game.state;
    const auto eye = dosPivot(state.player.pose);
    if (state.pursuit.floor || !state.impacts.empty() || state.randomSeed != dosRandom::seed ||
        (state.randomDraws != dosRandom::linear && state.randomDraws >= dosRandom::period) ||
        game.lampOrigin.x != eye.x || game.lampOrigin.y != eye.y)
        return true;
    for (const auto& floor : state.floors)
        for (const auto& actor : floor.actors)
            if (actor.viewDirection != 5 || actor.flightHeading || actor.sighted) return true;
    return false;
}

template <class IO, class Session> void transfer(IO& io, Session& game, Point& lampOrigin) {
    auto& state = game.state;
    const auto& levels = game.levels;
    expected(io, signature);
    auto format = version;
    if constexpr (std::is_same_v<IO, Writer>)
        if (!needsExtendedState(game)) format = 3;
    io(format);
    verify(format >= 1 && format <= version);
    const bool legacy = format == 1;
    expected(io, campaignId(levels, legacy));
    // Every historical stream starts odd and multiplies by an odd number.
    // Even TRSV3 values carry the draw count needed to resume the DOS queue.
    std::uint32_t random{};
    if constexpr (std::is_same_v<IO, Writer>) {
        if (format >= 4) {
            random = state.randomDraws;
        } else if (state.randomDraws == dosRandom::linear ||
                   state.random != dosRandom::stateAt(state.randomDraws)) {
            verify(state.random & 1);
            random = state.random;
        } else {
            verify(state.randomDraws <= 0x7fffffffu);
            random = state.randomDraws << 1;
        }
    }
    io(state.number, state.difficulty, state.combat, state.ticks, random, state.won);
    if (format >= 4) {
        io(state.randomSeed, state.random, lampOrigin);
        if constexpr (std::is_same_v<IO, Reader>) state.randomDraws = random;
        verify(state.randomSeed & 1);
        if (random == dosRandom::linear)
            verify(state.random & 1);
        else
            verify(random < dosRandom::period + 512 &&
                   state.random == dosRandom::stateAt(random, state.randomSeed));
    } else if constexpr (std::is_same_v<IO, Reader>) {
        const bool legacyStream = format < 3 || (random & 1);
        state.randomDraws = legacyStream ? dosRandom::linear : random >> 1;
        state.random = legacyStream ? random : dosRandom::stateAt(state.randomDraws);
    }
    verify(state.number > 0 && std::size_t(state.number) <= levels.size());
    verify(state.difficulty >= 0 && state.difficulty <= 3 && std::abs(double(state.combat)) <= 1000000);
    const auto& map = levels[state.number - 1];
    if (format >= 4) {
        auto& p = state.pursuit;
        io(p.floor, p.x, p.y, p.door, p.wide, p.low, p.high);
        verify(p.floor >= 0 && p.floor <= int(levels.size()));
        if (p.floor) {
            const auto& origin = levels[p.floor - 1];
            verify(p.x >= 0 && p.x < origin.width && p.y >= 0 && p.y < origin.height);
            verify(p.door >= -1 && p.door < int(origin.cells.size()));
        }
        auto count = std::uint32_t(state.impacts.size());
        io(count);
        verify(count <= 32);
        if constexpr (std::is_same_v<IO, Reader>) state.impacts.resize(count);
        for (auto& impact : state.impacts) {
            io(impact.pos, impact.radius, impact.ticks);
            checkPosition(map, impact.pos);
            verify(impact.radius == 300 || impact.radius == 500 || impact.radius == 1000);
            verify(impact.ticks > 0 && impact.ticks <= 256 * cycleTicks);
        }
    }
    if (!legacy) {
        io(state.target);
        verify(state.target >= -1 && state.target < int(map.entities.size()));
    }
    playerFields(io, state.player, map, legacy);
    if (format >= 4)
        checkPosition(map, lampOrigin);
    else
        lampOrigin = dosPivot(state.player.pose);
    if (format >= 3) {
        auto& p = state.player;
        io(state.callsign, state.description, p.pendingGun, p.fallOffset, p.fallSpeed);
        const auto printable = [](const auto& text) {
            return std::all_of(text.begin(), text.end(),
                               [](unsigned char ch) { return ch >= 32 && ch <= 126; });
        };
        verify(!state.callsign.empty() && state.callsign.size() <= 9 && printable(state.callsign));
        verify(state.description.size() <= 24 && printable(state.description));
        verify(p.pendingGun == -1 ||
               (p.pendingGun >= 0 && p.pendingGun < 8 && (p.owned & (1 << p.pendingGun)) && p.raise > 0 &&
                p.raise <= weapons[p.weapon].lift * cycleTicks));
        verify(p.fallOffset >= 0 && p.fallOffset <= 127 && p.fallSpeed >= 4 && p.fallSpeed <= 128 &&
               !(p.fallSpeed & (p.fallSpeed - 1)));
    }
    verify(state.floors.size() == levels.size());
    expected(io, levels.size());
    for (std::size_t i = 0; i < levels.size(); ++i) {
        floorFields(io, state.floors[i], levels[i], legacy);
        if (format >= 3)
            for (auto& actor : state.floors[i].actors) {
                io(actor.destination);
                checkPosition(levels[i], actor.destination);
                if (format >= 4) {
                    io(actor.viewDirection, actor.flightHeading, actor.sighted);
                    verify(actor.viewDirection >= -3 && actor.viewDirection <= 5);
                    verify(actor.flightHeading >= 0 && actor.flightHeading < 512);
                }
            }
    }

    verify(state.rounds.size() <= 4096);
    auto rounds = std::uint32_t(state.rounds.size());
    io(rounds);
    verify(rounds <= 4096);
    if constexpr (std::is_same_v<IO, Reader>) state.rounds.resize(rounds);
    for (auto& round : state.rounds) {
        io(round.pos, round.speed, round.life, round.kind);
        checkPosition(map, round.pos);
        verify(std::abs(round.speed.x) < 100 && std::abs(round.speed.y) < 100);
        verify(round.life > 0 && round.life <= 1000000 && round.kind >= 2 && round.kind <= 4);
    }
}

} // namespace

void save(const Game& game, const fs::path& path) {
    Writer writer;
    auto lampOrigin = game.lampOrigin;
    transfer(writer, game, lampOrigin);
    writer.put(checksum(writer.bytes));
    verify(writer.bytes.size() <= maxBytes);
    storage::publish(path, writer.bytes);
}

void load(Game& game, const fs::path& path) {
    std::ifstream in(path, std::ios::binary | std::ios::ate);
    const std::streamoff size = in.tellg();
    verify(size >= 16 && size <= std::streamoff(maxBytes));
    Bytes bytes(static_cast<std::size_t>(size));
    in.seekg(0);
    verify(bool(in.read(reinterpret_cast<char*>(bytes.data()), size)));
    const auto savedChecksum = Reader{bytes, bytes.size() - 4}.word();
    bytes.resize(bytes.size() - 4);
    verify(checksum(bytes) == savedChecksum);

    // Rebuild a fresh layout so invalid lengths cannot drive allocations or
    // change the active game. Preserve the renderer's monotonic revision.
    Game restored(game.levels);
    Reader reader{bytes};
    Point lampOrigin{};
    transfer(reader, restored, lampOrigin);
    verify(reader.pos == bytes.size());
    restored.rebuild();
    game.state = std::move(restored.state);
    game.notice.clear();
    game.noticeTicks = 0;
    game.sounds.clear();
    game.shotIndex = -1;
    game.rebuild();
    game.lampOrigin = lampOrigin;
}
} // namespace tr
