#pragma once

#include "assets/data.h"

#include <cstdint>
#include <map>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

namespace tr {
struct TargetMasks;

struct Material {
    std::string file; // Uppercase IMG/SET
    int frame = 0;    // Zero-based 64x64 image within a SET
};

struct Cell {
    int wall = -1; // -1 is empty. Otherwise index in Level::materials
    int floor = 0; // Index in Level::materials
    int door = -1; // -1 ordinary, 0 swing, 1 slide, 2 up, 3 split
    int exit = 0;  // -1 to previous level, +1 to next
    bool transparent = false;
    int baseZ = 0, topZ = 0; // Solid box interval in DOS units. Empty for other tiles.
    int cap = -1;            // BOXCAP material if applicable
    int side = -1;           // BOXSIDE material if applicable
    int edge = -1;           // Texture on a traversable oriented edge (Axxx)
    int diagonal = -1;       // 0/1 when a D0xx/D1xx diagonal is present
    std::uint16_t map1 = 0;
    std::uint16_t flor = 0;
};

struct Placement {
    float x = 0, y = 0;
    std::string file;
    int item = 0; // 0 scenery, 1-6 guns, 7-11 ammo, 12-18 hostile, 19-24 aid, 25 card, 26-39 VTEC
    int flags = 0;
    int offsetY = 0;
    int hp = 0;
    int sound = -1;
    int next = -1;
    int flat = -1;
    int elevation = 0; // Absolute Z in DOS units for additional flats on boxes
    int anchorZ(int ceilingZ) const {
        // Prefer the ceiling or the explicit offset when adding both
        // origins would put the entire fixture outside the playable room.
        const int base = (flags & 32) ? ceilingZ : elevation;
        return base - offsetY >= ceilingZ && offsetY < 0 ? -offsetY : base - offsetY;
    }
};

struct Level {
    int number = 0; // 1..32
    std::string name;
    std::string info;
    int width = 0, height = 0;
    int numf = 0;
    static constexpr int cellUnits = 128, eyeUnits = 60, stepUnits = 48;
    // 1094Fh uses the same lookup for the sight test through a moving door.
    int boxBase(int high) const {
        constexpr int bases[] = {0, 12, 25, 37, 50, 62, 75, 87};
        return bases[high & 7] * boxScale / 256;
    }
    int boxHeight(int high) const {
        constexpr int sizes[] = {6, 13, 19, 25, 31, 38, 44, 50, 56, 63, 69, 75, 81, 88, 94, 100};
        return sizes[(high >> 3) & 15] * boxScale / 256;
    }
    int ceilingZ = 100, boxScale = 256;           // Vertical units, then an 8.8 multiplier.
    int ceiling = 0;                              // Index in materials
    float startX = 0, startY = 0, startAngle = 0; // Cell units, radians (+x is 0, +y is pi/2)
    std::vector<Material> materials;
    std::vector<Cell> cells; // x + y * width, coordinates measured from cell edges
    std::vector<Placement> entities;
    std::vector<Placement> flats; // INF declarations, including animation variants
    std::map<int, std::string> sounds;
    std::shared_ptr<const TargetMasks> targets;
    // Center-to-center from ground or a supported box. Treat doors as open.
    // The thin diagonal cannot contain a center, but has two traversable sides.
    int supportZ(const Cell& c) const { return c.baseZ > eyeUnits ? 0 : c.topZ; }
    bool canStep(const Cell& from, const Cell& to) const;
    const Cell& at(int x, int y) const {
        if (x < 0 || y < 0 || x >= width || y >= height) throw std::out_of_range("Level cell");
        return cells.at(y * width + x);
    }
};

// Decode the 32 playable levels, verifying the final BAD block separately.
std::vector<Level> loadLevels(const Data& data);

// Same validation and conversion with an explicitly supplied GAME.MIF byte buffer.
std::vector<Level> parseLevels(const Data& data, const Bytes& mif);

} // namespace tr
