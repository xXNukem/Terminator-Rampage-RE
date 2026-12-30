#include "simulation/levels.h"

#include "assets/codec.h"
#include "simulation/geometry.h"
#include "render/lighting.h"
#include <cmath>

#include <vortex/core/math/constants.h>
#include <vortex/world/navigation.h>

#include <algorithm>
#include <array>
#include <cstddef>
#include <stdexcept>
#include <string>
#include <vector>

namespace tr {
namespace {

void check(bool valid, const std::string& reason) {
    if (!valid) throw std::runtime_error("Level test - " + reason);
}

template <class Run> void rejects(Run run) {
    try {
        run();
    } catch (const std::exception&) {
        return;
    }
    throw std::runtime_error("Accepted a malformed level");
}

void checkMalformed(const Data& data) {
    const auto& original = data.get("GAME.MIF");
    check(original.size() == 155896, "MIF byte count");
    for (std::size_t count : {0, 5, 65, 75, 135, 155895}) {
        rejects([&] { parseLevels(data, Bytes(original.begin(), original.begin() + count)); });
    }

    // MHDR width, first LEVL length, INFO filename, NUMF and MAP1 decoded size.
    for (std::size_t index : {27, 71, 108, 128, 135}) {
        auto bad = original;
        bad[index] ^= 0x40;
        rejects([&] { parseLevels(data, bad); });
    }
    const auto* stream = original.data() + 137;
    rejects([&] { decodeType8(stream, 3796, 20000); });
    rejects([&] { decodeType8(stream, 3797, 65536); });
    auto extra = original;
    extra.push_back(0);
    rejects([&] { parseLevels(data, extra); });
}

void checkGeometry(const Level& level) {
    const int width = level.width;
    const auto count = level.cells.size();
    std::vector<bool> passable(count, false);
    for (std::size_t k = 0; k < count; ++k) {
        const auto& c = level.cells[k];
        passable[k] = c.wall < 0 || c.door >= 0;
        check(!level.materials.at(c.floor).file.empty(), "Floor reference");
        if (c.wall >= 0) check(!level.materials.at(c.wall).file.empty(), "Wall reference");
        if (c.door >= 0) check(c.door < 4 && !c.exit && c.wall >= 0, "Door reference");
        if (c.exit) check(c.wall >= 0, "Unmarked exit");
    }
    for (const auto& e : level.entities) {
        check(e.x > 0 && e.y > 0 && e.x < level.width && e.y < level.height, "Flat outside map");
        check(e.file == level.flats.at(e.flat).file, "Flat declaration mismatch");
        if (e.flags & 1) passable[static_cast<int>(e.y) * width + static_cast<int>(e.x)] = false;
    }
    const int start = static_cast<int>(level.startY) * width + static_cast<int>(level.startX);
    check(passable.at(start), "Blocked spawn");
    const auto seen = vortex::navigation::reachable(count, start, [&](std::size_t k, auto visit) {
        // Only interior cells can be passable. Doors are considered open for this structural test.
        check(k >= std::size_t(width) && k + width < count && k % width != 0 && (k + 1) % width != 0,
              "Leaking map boundary");
        for (int step : {1, -1, width, -width}) {
            const int next = static_cast<int>(k) + step;
            if (passable.at(next)) visit(next);
        }
    });
    const auto area = std::count(seen.begin(), seen.end(), true);
    check(area > 100 && area < 10000, "Invalid area at spawn " + level.name);
    if (level.number == 15) {
        check(seen[66 * width + 19] && !seen[65 * width + 83], "Expected two separate zones on 15");
    }
}

void checkVolumes(const std::vector<Level>& levels) {
    std::array<int, 4> doorTypes{};
    std::array<int, 2> diagonals{};
    int edges = 0, grates = 0, tall = 0, raised = 0, steps = 0, overhead = 0, high = 0;
    int opened = 0, closed = 0;
    for (const auto& map : levels) {
        tall += map.ceilingZ == 200;
        for (const auto& e : map.entities) {
            if (e.elevation) {
                ++raised;
                const auto& cell = map.at(int(e.x), int(e.y));
                check(e.elevation == cell.topZ, "FLOR did not inherit the box top");
                check(e.anchorZ(map.ceilingZ) < map.ceilingZ, "Fixture beyond ceiling");
            }
        }
        for (std::size_t k = 0; k < map.cells.size(); ++k) {
            const auto& cell = map.cells[k];
            if (cell.cap >= 0) {
                check(cell.side >= 0 && cell.baseZ >= 0 && cell.topZ > cell.baseZ &&
                          cell.topZ <= map.ceilingZ,
                      "Invalid BOX bounds");
                const int code = cell.map1 >> 8;
                const int base = (code % 8 * 100 / 8) * map.boxScale / 256;
                const int thickness = (((code / 8 + 1) * 100 + 8) / 16) * map.boxScale / 256;
                check(cell.baseZ == base && cell.topZ == base + thickness, "BOX height or scale");
                check(cell.floor == cell.flor >> 8, "BOX replaced FLOR");
                const bool pass = map.canStep({}, cell);
                check((cell.wall < 0) == pass, "BOX center passage");
                if (!pass)
                    ++high;
                else if (cell.baseZ > Level::eyeUnits)
                    ++overhead;
                else
                    ++steps;
                opened += pass && (cell.map1 >> 8) > 32;
                closed += !pass && (cell.map1 >> 8) <= 32;
            }
            if (cell.diagonal >= 0) ++diagonals.at(cell.diagonal);
            edges += cell.edge >= 0;
            grates += cell.transparent;
            if (cell.door < 0) continue;
            ++doorTypes.at(cell.door);
            Door d{int(k)};
            const auto p = geometry::doorPose(map, d, {0, 0});
            check(p.count == (cell.door == 3 ? 2u : 1u) && p.parts[0].top == map.ceilingZ,
                  "Closed leaf coverage");
            const auto& frame = p.parts[0].line;
            d.motion.aim(true);
            d.motion.advance(doorTicks / 2);
            const auto half = geometry::doorPose(map, d, {0, 0});
            check(half.count == (cell.door == 3 ? 2u : 1u), "Wrong door leaf count");
            const auto& leaf = half.parts[0];
            const auto length = [](vortex::Segment s) {
                return std::hypot(s.b.x - s.a.x, s.b.y - s.a.y);
            };
            const double t = 7. * d.motion.travel() / (8 * doorTicks);
            check(length(frame) * p.count == 1, "Bad door width");
            if (cell.door == 0) {
                check(std::abs(length(leaf.line) - 1) < 1e-8 && frame.a.x == leaf.line.a.x &&
                          frame.a.y == leaf.line.a.y &&
                          std::abs(vortex::orientedLineDistance(frame.a, frame.b, leaf.line.b)) > .5,
                      "Hinge pivot or rotation");
            } else if (cell.door == 2) {
                check(length(leaf.line) == 1 && std::abs(leaf.bottom - t * map.ceilingZ) < 1e-8 &&
                          leaf.top == map.ceilingZ && leaf.height < 1,
                      "Vertical door clearance and cropping");
            } else {
                double width = 0;
                for (const auto& part : half)
                    width += length(part.line);
                check(std::abs(width + t - 1) < 1e-8, "Sliding door coverage");
                if (cell.door == 3) check(half.parts[1].u == .5, "Split door repeated left artwork");
            }
            d.motion.advance(doorTicks);
            const auto open = geometry::doorPose(map, d, {0, 0});
            const auto& end = open.parts[0];
            if (cell.door == 0) {
                check(std::abs(vortex::orientedLineDistance(frame.a, frame.b, end.line.b)) > .999,
                      "Open hinge does not rest against jamb");
            } else if (cell.door == 2) {
                check(end.bottom == map.ceilingZ * .875 && end.height == .125, "Overhead door frame");
            } else {
                check(length(end.line) * open.count == .125, "Sliding frame at phase seven");
                if (cell.door == 1) check(end.u == .875, "Sliding door moved in reverse");
            }
        }
    }
    check(doorTypes == std::array<int, 4>{1031, 24, 621, 302}, "Door families");
    check(diagonals == std::array<int, 2>{789, 900} && edges == 210 && grates == 21, "Special walls");
    check(tall == 9 && raised == 163 && overhead == 676 && steps == 1199 && high == 4375,
          "Vertical inventory");
    check(opened == 862 && closed == 196, "BOX passage changes");
    const auto& low = levels.at(3).at(87, 26);
    const auto& highRoom = levels.at(8).at(26, 8);
    const auto& bridge = levels.at(19).at(12, 1);
    check(low.topZ == 38 && highRoom.topZ == 76 && bridge.baseZ == 146 && bridge.topZ == 194,
          "CEILING fixed-point scale");
    check(levels.at(3).canStep({}, low) && !levels.at(8).canStep({}, highRoom) &&
              levels.at(19).canStep({}, bridge),
          "Low stairs and suspended platforms");
    const auto& ninth = levels.at(8).entities;
    check(std::any_of(
              ninth.begin(), ninth.end(),
              [](const auto& f) { return f.x == 58.5f && f.y == 53.5f && f.item == 19 && f.elevation == 0; }),
          "D114 FLOR direct index");
}

void checkLighting(const std::vector<Level>& levels) {
    std::array<int, 6> radii{};
    std::array<int, 4> facing{};
    // Independent INT 1Ch dump of DS:7AA0h on each of the 32 floors.
    std::uint32_t hash = 2166136261u;
    const auto word = [&](int value) {
        hash = (hash ^ unsigned(value)) * 16777619u;
    };
    for (const auto& map : levels) {
        const auto sources = lighting::sources(map);
        word(int(sources.size()));
        for (const auto& lamp : sources) {
            ++radii.at(lamp.radius / 160);
            word(lamp.x);
            word(lamp.y);
            word(lamp.radius * 8 / 5);
        }
        std::vector<bool> edges(map.materials.size());
        for (const auto& c : map.cells) {
            if (c.edge < 0) continue;
            check((c.map1 >> 8) == 0xa0 && (c.map1 & 63) == c.edge + 1 && c.wall == -1, "A0 slot");
            edges.at(c.edge) = true;
            ++facing[(c.map1 >> 6) & 3];
        }
        for (const auto& c : map.cells)
            for (int material : {c.wall, c.floor, c.side, c.cap, map.ceiling})
                check(material < 0 || !edges.at(material), "A0 material is also used unmirrored");
    }
    check(hash == 0x98b65d3du, "DOS XY and raw radii on all floors");
    check(radii == std::array<int, 6>{0, 0, 287, 55, 192, 92}, "MAP1 lamp ranges");
    check(facing == std::array<int, 4>{51, 39, 61, 59}, "A0 orientations");
    const auto& map = levels.front();
    const auto lamps = lighting::sources(map);
    check(lamps.size() == 36 && lamps.at(2).x == 2880 && lamps.at(2).y == 1856 && lamps.at(2).radius == 800,
          "DOS first-floor light table");
    check(lighting::distance(-256, 128) == 288 && lighting::shade(549, 1100) == 0 &&
              lighting::shade(550, 1100) == 1 && lighting::shade(1053, 1100) == 12 &&
              lighting::shade(1054, 1100) == lighting::ambient,
          "DOS light row thresholds");
    for (int radius : {300, 320, 480, 500, 640, 800, 1000, 1100, 1500}) {
        const int half = radius / 2;
        check(lighting::planeRow(half, radius) == 0 && lighting::planeRow(half + 1, radius) == 0 &&
                  lighting::planeRow(radius - 1, radius) == 12 && lighting::planeRow(radius, radius) == 13,
              "Plane endpoint selector");
        const int boundary = half + (half / 13) * 12;
        check(lighting::sourceRow(boundary - 1, radius) == 12 &&
                  lighting::sourceRow(boundary, radius) == 14 && lighting::shade(boundary, radius) == 12 &&
                  lighting::shade(2048, radius) == 12,
              "C459h must clamp an exhausted source to the last translation");
    }
    lighting::Field light;
    light.bind(map);
    const auto& initial = light.at(16.5, 28.5, false, {16.5, 28.5});
    check(initial.sampleWorld(16.5, 28.5) == 0 && initial.sampleWorld(22.5, 14.5) == 0 &&
              initial.sampleWorld(31., 28.5) == lighting::ambient,
          "Nearby lamp and player overlap");
    check(light.activeCount() == 7, "Active light table");
    light.at(19.5, 28.5, false, {16.5, 28.5});
    check(light.activeCount() == 7, "EE26h changed the table within a sector");
    light.bind(levels[10]);
    const auto& normal = light.at(78.5, 17.5, false, {78.5, 17.5});
    check(normal.sampleWorld(78.5, 22.5) == lighting::shade(640, 1100), "Player reach or stale lamp");
    check(light.at(78.5, 17.5, true, {78.5, 17.5}).sampleWorld(78.5, 22.5) == 0 &&
              light.at(78.5, 17.5, false, {78.5, 17.5}).sampleWorld(78.5, 22.5) > 0,
          "Muzzle light did not expire");
    Actor shooter{{78.5, 27.5}, 16, 150};
    shooter.pose = 1;
    shooter.attackFrame = 8;
    const auto row = [&] {
        light.observe(shooter);
        return light.at(78.5, 17.5, false, {78.5, 17.5}).sampleWorld(78.5, 27.5);
    };
    check(row() == 0, "Missing Meta-Borg flash");
    shooter.attackFrame = 9;
    check(row() == lighting::ambient, "Flash persisted past CFA frame 8");
    shooter = Actor{{78.5, 27.5}, 13, 0};
    shooter.pose = 3;
    shooter.age = 12 * cycleTicks - 1;
    check(row() == 0, "Seeker explosion disappeared");
    ++shooter.age;
    check(row() == lighting::ambient, "Seeker explosion persisted");
    Game sparks(levels, 11);
    sparks.impactLight({78.5, 27.5}, 500, 2);
    for (int i = 0; i < 2 * cycleTicks; ++i) {
        check(sparks.state.impacts.size() == 1, "Short impact");
        light.observe(sparks.state.impacts.front());
        check(light.at(78.5, 17.5, false, {78.5, 17.5}).sampleWorld(78.5, 27.5) == 0, "Unlit wall impact");
        sparks.tick({});
    }
    check(sparks.state.impacts.empty() && row() == lighting::ambient, "Stale impact");
    Game cache(levels, 22);
    cache.lampOrigin = {12490. / 128, 7752. / 128};
    cache.tick({});
    check(cache.lampOrigin.x == 12490. / 128, "Equal zone sums changed lamps");
    cache.state.player.pose.pos = {30.5, 30.5};
    cache.tick({});
    check(cache.lampOrigin.x < 31, "Stale sector after moving");
}

void checkLandings(const std::vector<Level>& levels) {
    int arrivals = 0;
    for (const auto& map : levels) {
        Game game(levels, map.number);
        for (int k = 0; k < int(map.cells.size()); ++k) {
            const auto& lift = map.cells[k];
            if (!lift.exit) continue;
            const auto& next = levels.at(map.number - 1 + lift.exit);
            int sides = 0;
            for (int d : {1, -1, map.width, -map.width}) {
                const int index = k + d;
                if (index < 0 || index >= int(map.cells.size()) ||
                    std::abs(k % map.width - index % map.width) > 1 || map.cells[index].wall >= 0)
                    continue;
                ++sides;
                const auto& arrival = next.cells.at(index);
                check(arrival.wall < 0 && arrival.cap < 0, "Incompatible elevator landing");
                game.state.number = map.number;
                game.floor().card = true;
                auto& pose = game.state.player.pose;
                const int row = index / map.width;
                const Point p{index % map.width + .556, row + .411};
                const double dir = std::atan2(-d / map.width, -d % map.width);
                pose = {p, dir + vortex::math::pi / 4 + .01};
                game.rebuild();
                game.tick({0, 0, 0, true});
                check(game.state.number == map.number, "Elevator accepted a different cardinal");
                const double yaw = dir - .23;
                pose.angle = yaw;
                game.tick({0, 0, 0, true});
                check(game.state.number == next.number && pose.pos.x == p.x && pose.pos.y == p.y &&
                          std::abs(std::cos(pose.angle - yaw) + 1.) < 1e-10,
                      "Elevator changed position or did not turn around");
                ++arrivals;
            }
            check(sides == 1, "Ambiguous elevator landing");
        }
    }
    check(arrivals == 72, "Missing elevator directions");
    Game game(levels);
    game.state.player.pose = {{97.47, 60.57}, 0};
    game.floor().card = true;
    for (int i = 0; i < walkTicks && game.state.number == 1; ++i)
        game.tick({1});
    const auto& pose = game.state.player.pose;
    check(game.state.number == 2 && std::abs(pose.pos.x - 97.6875) < .001 && pose.pos.y == 60.57 &&
              std::abs(pose.angle) == vortex::math::pi,
          "Walk against elevator panel");
}

void checkFall(const std::vector<Level>& levels) {
    for (int start : {0, cycleTicks}) {
        Game game(levels, 4);
        auto& p = game.state.player;
        p.pose = {{88.99, 26.5}, 0};
        check(game.level().at(88, 26).topZ == 38 && !game.level().at(89, 26).topZ, "Step fixture");
        game.state.ticks = start;
        game.tick({1});
        check(p.pose.pos.x > 89 && p.fallOffset == 38 && p.fallSpeed == 4, "Fall changed initial Z");
        const int fromOdd[] = {34, 26, 18, 2, 0};
        const int fromEven[] = {34, 30, 22, 14, 0};
        for (int i = 0; i < 5; ++i) {
            for (int j = i == 0 ? 1 : 0; j < cycleTicks; ++j)
                game.tick({});
            check(p.fallOffset == (start ? fromEven[i] : fromOdd[i]), "Fall speed or phase");
        }
        check(p.fallSpeed == 4, "Fall did not stop");
        game.tick({-1});
        check(p.pose.pos.x < 89 && !p.fallOffset, "Elevated floor did not raise player");
    }
}

void checkSight(const std::vector<Level>& levels) {
    Game game(levels);
    check(!game.visible({46.2, 8.7}, {46.7, 8.2}) && game.visible({46.2, 8.7}, {46.3, 8.6}),
          "D0 diagonal contacts");
    check(!game.visible({52.2, 8.2}, {52.8, 8.8}) && game.visible({52.2, 8.2}, {52.4, 8.2}),
          "D1 diagonal contacts");
    auto& doors = game.floor().doors;
    auto d = std::find_if(doors.begin(), doors.end(), [](const auto& door) { return door.index == 2819; });
    check(d != doors.end(), "First door absent");
    const auto closed = geometry::doorPose(game.level(), *d, {16.5, 28.5});
    check(closed.parts[0].line.a.x == 19 && closed.parts[0].line.b.x == 19,
          "First door moved from front of tile");
    check(!game.visible({18.5, 28.5}, {20.5, 28.5}), "Shot through a closed door");
    game.state.player.pose = {{18.6874, 28.5}, 0};
    Input walk;
    walk.forward = 1;
    game.tick(walk);
    check(game.state.player.pose.pos.x < 18.688, "Walked through a closed door");
    d->motion.aim(true);
    d->motion.advance(cycleTicks);
    game.rebuild();
    game.tick(walk);
    check(game.state.player.pose.pos.x > 18.70 && !game.clear(19, 28),
          "Phase one must allow passage while the door is still opening");
    d->motion.advance(doorTicks);
    game.rebuild();
    check(game.visible({18.5, 28.5}, {20.5, 28.5}), "Open passage occluded");
}
void checkDoorAudio(const Level& first) {
    // Isolate the first door at (19,28), three cells from the starting tile.
    // DOS uses separate cue tables at DAC7h and DAFFh.
    std::vector<Level> map{first};
    map.front().entities.clear();
    constexpr const char* names[] = {"SWC.VOC", "SLC.VOC", "UPC.VOC", "SPC.VOC"};
    for (int kind = 0; kind < 4; ++kind) {
        map.front().cells[2819].door = kind;
        Game game(map);
        auto& doors = game.floor().doors;
        auto it = std::find_if(doors.begin(), doors.end(), [](const Door& d) { return d.index == 2819; });
        check(it != doors.end(), "Missing door sound fixture");
        it->motion.aim(true);
        it->motion.advance(doorTicks);
        for (unsigned step = 1; step <= doorTicks + 1; ++step) {
            game.tick({});
            if (step == (kind == 0 ? doorTicks : 1u))
                check(game.sounds.size() == 1 && game.sounds.front() == names[kind], "Closing cue");
            else
                check(game.sounds.empty(), "Unexpected or repeated closing cue");
        }
    }
}
} // namespace

void testLevels(const Data& data) {
    const auto levels = loadLevels(data);
    check(levels.size() == 32, "Expected 32 playable records");
    const auto& first = levels.front();
    check(first.name == "Cyberdyne Ground Level" && first.startX == 16.5f && first.startY == 28.5f,
          "First MHDR start");
    check(first.at(19, 28).door == 0 && first.at(19, 28).map1 == 0xb031 &&
              first.materials.at(first.at(19, 28).wall).file == "DSW02L01.IMG",
          "First door");
    check(first.at(39, 98).exit == 1 && first.at(98, 60).exit == 1, "First pair of stairs");
    check(first.sounds.at(0) == "45.VOC" && first.sounds.at(42) == "SEEKV.VOC", "INF sound table");
    check(levels.back().name == "Substructural Level 32", "Final playable record");
    int doors = 0, transitions = 0, actors = 0, hostiles = 0, pickups = 0;
    std::array<int, 64> itemCounts{};
    for (const auto& l : levels) {
        check(l.cells.size() == 10000 && l.width == 100 && l.height == 100, "Map dimensions");
        check(l.numf > l.ceiling && l.ceiling >= 0 && l.numf > 0 && l.name != "BAD", "NUMF or NAME");
        checkGeometry(l);
        for (const auto& m : l.materials) {
            check(data.has(m.file) && m.frame >= 0, "Missing material");
            if (m.file.find(".SET") != std::string::npos)
                check((m.frame + 1) * 4096u <= data.get(m.file).size(), "SET frame out of range");
        }
        for (std::size_t k = 0; k < l.cells.size(); ++k) {
            const auto& c = l.cells[k];
            doors += c.door >= 0;
            if (c.exit > 0) {
                ++transitions;
                check(levels.at(l.number).cells.at(k).exit == -1, "Broken transition");
            }
        }
        for (const auto& e : l.entities) {
            ++actors;
            ++itemCounts.at(e.item);
            if (e.item >= 12 && e.item <= 18)
                ++hostiles;
            else if (e.item)
                ++pickups;
            if (e.item == 18) check(l.number == 32 && e.x == 48.5f && e.y == 50.5f, "Meta-Node");
        }
    }
    check(doors == 1978 && transitions == 36, "Door or stair inventory");
    check(actors == 10430 && pickups == 918 && hostiles == 3126, "Entity inventory");
    check(itemCounts[18] == 1 && itemCounts[25] == 23, "Boss and card inventory");
    for (int part = 26; part <= 39; ++part)
        check(itemCounts[part] > 0, "Missing V-TEC component");
    rejects([&] { first.at(-1, 1); });
    checkMalformed(data);
    checkVolumes(levels);
    checkSight(levels);
    checkLighting(levels);
    checkLandings(levels);
    checkFall(levels);
    checkDoorAudio(first);
}
} // namespace tr
