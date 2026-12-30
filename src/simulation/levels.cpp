#include "simulation/levels.h"

#include "assets/codec.h"
#include "simulation/target.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace tr {
namespace {

void require(bool valid, const std::string& reason) {
    if (!valid) throw std::runtime_error(reason);
}

std::uint16_t word(const std::uint8_t* src) {
    return static_cast<std::uint16_t>(src[0] | (src[1] << 8));
}

// A chunk can consume its own payload only, never any of its parent's other records.
struct Chunk {
    const std::uint8_t* bytes;
    std::size_t length;

    Chunk take(const std::string& tag) {
        require(length >= 6 && std::equal(tag.begin(), tag.end(), bytes), "Expected " + tag);
        const auto size = word(bytes + 4);
        require(size <= length - 6, "Truncated " + tag);
        const Chunk result{bytes + 6, size};
        length -= 6 + size;
        bytes += 6 + size;
        return result;
    }

    std::string text() const {
        const auto end = std::find(bytes, bytes + length, 0);
        require(end != bytes && end != bytes + length, "Missing or unterminated MIF name");
        require(std::all_of(bytes, end, [](int c) { return c >= 32 && c <= 126; }), "Invalid MIF name");
        return std::string(bytes, end);
    }

    Bytes layer(int cells) const {
        require(length > 2 && word(bytes) == 2 * cells, "Invalid layer dimensions");
        return decodeType8(bytes + 2, length - 2, 2 * cells);
    }
};

std::string infText(const Bytes& raw) {
    // Same text encoding as Arena's archived INF. The sequence wraps at 256 bytes.
    constexpr std::array<unsigned, 8> pattern{0xea, 0x7b, 0x4e, 0xbd, 0x19, 0xc9, 0x38, 0x99};
    require(!raw.empty() && raw.size() <= 65535, "Invalid INF length");
    std::string text(raw.size(), ' ');
    for (std::size_t i = 0; i < raw.size(); ++i) {
        const auto mask = static_cast<std::uint8_t>(i + pattern[i % pattern.size()]);
        text[i] = static_cast<char>(raw[i] ^ mask);
    }
    return text;
}

struct Attributes {
    int door = -1;
    int exit = 0;
    bool transparent = false;
};

struct Catalog {
    std::vector<Attributes> properties;
    std::map<int, int> sides;
    std::map<int, int> caps;
};

int number(std::istream& line, int lo, int hi) {
    int value = 0;
    require((line >> value) && value >= lo && value <= hi, "Invalid INF parameter");
    return value;
}

Placement flat(std::string file, std::istream& line, int item, int id) {
    Placement result;
    result.item = item;
    result.file = std::move(file);
    result.flat = id;
    char field = 0;
    while (line >> field) {
        require(line.get() == ':', "Malformed flat modifier");
        switch (field) {
        case 'Y':
            result.offsetY = number(line, -255, 255);
            break;
        case 'H':
            result.hp = number(line, 0, 32767);
            break;
        case 'F':
            result.flags = number(line, 0, 63);
            break;
        case 'N':
            result.next = number(line, 0, 255);
            break;
        case 'S':
            result.sound = number(line, 0, 255);
            break;
        default:
            throw std::runtime_error("Unknown INF flat modifier");
        }
    }
    return result;
}

Catalog readCatalog(const Data& data, Level& level) {
    std::istringstream input(infText(data.get(level.info)));
    Catalog catalog;
    std::string section, row;
    Attributes attributes;
    int item = 0;
    int ceiling = -1;
    while (std::getline(input, row)) {
        const auto comment = row.find('#');
        if (comment != std::string::npos) row.resize(comment);
        std::istringstream line(upper(row));
        std::string token;
        if (!(line >> token)) continue;
        const int slot = static_cast<int>(level.materials.size());

        if (token[0] == '@') {
            section = token;
            if (section == "@WALLS") require(slot == level.numf, "NUMF disagrees with @FLOORS");
            continue;
        }
        if (token[0] == '*') {
            if (token == "*CEILING") {
                ceiling = slot;
                // The DOS reader falls back to 100 for a missing height and
                // leaves the table unchanged when the scale is omitted.
                if (line >> std::ws && !line.eof()) level.ceilingZ = number(line, 61, 1024);
                if (line >> std::ws && !line.eof()) level.boxScale = number(line, 32, 1024);
                require(line.eof() || (line >> std::ws).eof(), "Unexpected CEILING options");
            } else if (token == "*LEVELUP")
                attributes.exit = -1;
            else if (token == "*LEVELDOWN")
                attributes.exit = 1;
            else if (token == "*TRANS")
                attributes.transparent = true;
            else if (token == "*DOOR")
                attributes.door = number(line, 0, 3);
            else if (token == "*BOXSIDE")
                catalog.sides[number(line, 0, 15)] = slot;
            else if (token == "*BOXCAP")
                catalog.caps[number(line, 0, 15)] = slot;
            else if (token == "*ITEM")
                item = number(line, 0, 63);
            else
                throw std::runtime_error("Unknown INF directive " + token);
            continue;
        }

        // A leading '-' hides a flat in the original editor. It still consumes an index.
        if (token.front() == '-') token.erase(0, 1);
        require(data.has(token), "Missing INF asset " + token);
        if (section == "@SOUND") {
            const int id = number(line, 0, 255);
            require(level.sounds.emplace(id, token).second, "Duplicate INF sound");
        } else if (section == "@FLATS") {
            require(level.flats.size() < 256, "Too many INF flats");
            level.flats.push_back(flat(token, line, item, static_cast<int>(level.flats.size())));
            item = 0;
        } else if (section == "@FLOORS" || section == "@WALLS") {
            const auto& file = data.get(token);
            int frames = 1;
            if (token.size() >= 4 && token.compare(token.size() - 4, 4, ".SET") == 0) {
                require(!file.empty() && file.size() % 4096 == 0, "Invalid SET " + token);
                frames = static_cast<int>(file.size() / 4096);
            }
            require(slot + frames < 256, "Too many materials");
            for (int i = 0; i < frames; ++i) {
                level.materials.push_back({token, i});
                catalog.properties.push_back(attributes);
            }
            attributes = {};
        } else {
            throw std::runtime_error("Unknown INF section " + section);
        }
    }
    require(ceiling >= 0 && ceiling < level.numf && level.numf < static_cast<int>(level.materials.size()),
            "Invalid floor or ceiling table");
    for (auto& entry : level.flats) {
        require(entry.next < static_cast<int>(level.flats.size()), "Invalid flat effect");
        if (entry.sound >= 0 && !level.sounds.count(entry.sound)) {
            // The archive omits the corresponding @SOUND row on these four floors.
            require(level.number >= 13 && level.number <= 16 && entry.file == "VIDEOCM1.CFA" &&
                        entry.sound == 28,
                    "Invalid flat sound");
            entry.sound = -1;
        }
    }
    level.ceiling = ceiling;
    return catalog;
}

void place(Level& level, int index, int position, int elevation) {
    auto entry = level.flats.at(index);
    entry.x = static_cast<float>(position % level.width) + 0.5f;
    const int row = position / level.width;
    entry.y = static_cast<float>(row) + 0.5f;
    entry.elevation = elevation;
    level.entities.push_back(std::move(entry));
}

void decodeCell(Level& level, int index, const Catalog& catalog) {
    auto& cell = level.cells[index];
    const int value = cell.map1;
    const int high = value >> 8;
    const int low = value & 255;
    cell.floor = cell.flor >> 8;
    if (cell.floor >= level.numf) throw std::runtime_error("Invalid floor index");

    if (value && high == low && high < 128) {
        cell.wall = low - 1;
        cell.exit = catalog.properties.at(cell.wall).exit;
    } else if (value && high < 128) {
        cell.side = catalog.sides.at(low & 15);
        cell.cap = catalog.caps.at(low >> 4);
        // GAME.RAW 1094Fh, DS:89A6 and DS:89D6. The MAP1-only tables
        // are scaled independently (FC73h) before adding the thickness.
        cell.baseZ = level.boxBase(high);
        cell.topZ = cell.baseZ + level.boxHeight(high);
        require(cell.topZ > cell.baseZ && cell.topZ <= level.ceilingZ, "Invalid box interval");
        // Preserve the actual FLOR surface under the box, including bridges.
        if (!level.canStep(Cell{}, cell)) cell.wall = cell.side;
    } else if (high == 0x80) {
        place(level, low, index, 0);
    } else if (high == 0x90) {
        cell.wall = low - 1;
        require(catalog.properties.at(cell.wall).transparent, "Invalid TRANS reference");
        cell.transparent = true;
    } else if (high == 0xa0) {
        // Edge markers must allow passage. The exact visual rule remains uncertain.
        cell.edge = (low & 63) - 1;
        require(cell.edge >= 0 && cell.edge < static_cast<int>(level.materials.size()), "Invalid edge");
    } else if (high == 0xb0) {
        cell.wall = (low & 63) - 1;
        cell.door = low >> 6;
        require(cell.door == catalog.properties.at(cell.wall).door, "Door kind disagrees with INF");
    } else if (high == 0xd0 || high == 0xd1) {
        if (!low) throw std::runtime_error("Invalid diagonal wall");
        cell.wall = low - 1;
        cell.diagonal = high & 1;
    } else if (value) {
        throw std::runtime_error("Unknown MAP1 cell");
    }
    if (cell.wall >= static_cast<int>(level.materials.size())) throw std::runtime_error("Invalid wall index");
    if (cell.flor & 255) {
        // DD45h decrements a FLOR index on a positive MAP1 cell only.
        // On level 9 a D114 diagonal instead carries a direct flat index.
        const bool onTop = value && high < 128;
        const int z = high == low && onTop ? level.ceilingZ : cell.topZ;
        place(level, (cell.flor & 255) - int(onTop), index, z);
    }
}

void entrance(Level& level, int index) {
    const int x = index % level.width;
    const int y = index / level.width;
    for (int offset : {-level.width, 1, level.width, -1}) {
        const int next = index + offset;
        if (next < 0 || next >= static_cast<int>(level.cells.size())) continue;
        const int dx = next % level.width - x;
        const int dy = next / level.width - y;
        if (std::abs(dx) > 1 || level.cells[next].map1 != 0) continue;
        level.startX = static_cast<float>(x + dx) + 0.5f;
        level.startY = static_cast<float>(y + dy) + 0.5f;
        level.startAngle = std::atan2(static_cast<float>(dy), static_cast<float>(dx));
        return;
    }
    throw std::runtime_error("No clear square next to level entrance");
}

void build(Level& level, const Data& data, const Bytes& map, const Bytes& floors) {
    const auto catalog = readCatalog(data, level);
    int up = -1, down = -1;
    level.cells.resize(level.width * level.height);
    for (int i = 0; i < level.width * level.height; ++i) {
        auto& cell = level.cells[i];
        cell.map1 = word(map.data() + i * 2);
        cell.flor = word(floors.data() + i * 2);
        decodeCell(level, i, catalog);
        if (cell.exit < 0) up = i;
        if (cell.exit > 0) down = i;
        if (i < level.width || i >= (level.height - 1) * level.width || i % level.width == 0 ||
            i % level.width == level.width - 1)
            require(cell.wall >= 0 && cell.door < 0, "Unsealed level boundary");
    }
    require((up < 0) == (level.number == 1) && (down < 0) == (level.number == 32), "Invalid exits");
    if (up >= 0) entrance(level, up);
    const int x = static_cast<int>(level.startX), y = static_cast<int>(level.startY);
    require(level.at(x, y).map1 == 0, "Invalid start");
}

} // namespace

bool Level::canStep(const Cell& from, const Cell& to) const {
    if (to.cap < 0) return to.wall < 0 || to.door >= 0;
    // 10849h. A raised box above the eye leaves a passage underneath.
    const int eye = supportZ(from) + eyeUnits;
    if (to.baseZ > eye) return true;
    return to.topZ + eyeUnits < ceilingZ && to.topZ + eyeUnits - eye <= stepUnits;
}

std::vector<Level> parseLevels(const Data& data, const Bytes& mif) {
    Chunk input{mif.data(), mif.size()};
    const Chunk header = input.take("MHDR");
    require(header.length == 61 && header.bytes[1] == 1 && header.bytes[18] == 0 && header.bytes[19] == 33,
            "Unsupported MIF header");
    const int width = word(header.bytes + 21), height = word(header.bytes + 23);
    require(width == 100 && height == 100, "Unsupported MIF dimensions");
    std::vector<Level> result;
    result.reserve(32);
    for (int n = 1; n <= 33; ++n) {
        try {
            auto record = input.take("LEVL");
            Level level;
            level.number = n;
            level.width = width;
            level.height = height;
            level.name = record.take("NAME").text();
            level.info = record.take("INFO").text();
            const auto numf = record.take("NUMF");
            require(numf.length == 1 && numf.bytes[0] > 0, "Invalid NUMF");
            level.numf = numf.bytes[0];
            const auto map = record.take("MAP1").layer(width * height);
            const auto floors = record.take("FLOR").layer(width * height);
            require(!record.length, "Unexpected LEVL data");
            if (n == 33) {
                require(level.name == "BAD" && level.info == result[21].info &&
                            level.numf == result[21].numf && map == floors &&
                            std::all_of(map.begin(), map.end(), [](int v) { return v == 0; }),
                        "Unexpected final LEVL");
                continue;
            }

            require(upper(level.info) == "LEVEL" + std::to_string(n) + ".INF", "Invalid INFO");
            if (n == 1) {
                level.startX = word(header.bytes + 2) / 128.0f;
                level.startY = word(header.bytes + 10) / 128.0f;
            }
            build(level, data, map, floors);
            if (n > 1) {
                for (std::size_t i = 0; i < level.cells.size(); ++i) {
                    if ((level.cells[i].exit < 0) != (result.back().cells[i].exit > 0))
                        throw std::runtime_error("Unpaired stairs or elevator");
                }
            }
            result.push_back(std::move(level));
        } catch (const std::exception& e) {
            throw std::runtime_error("GAME.MIF level " + std::to_string(n) + " - " + e.what());
        }
    }
    require(!input.length, "Unexpected trailing MIF data");
    return result;
}

std::vector<Level> loadLevels(const Data& data) {
    auto levels = parseLevels(data, data.get("GAME.MIF"));
    attachMasks(data, levels);
    return levels;
}

} // namespace tr
