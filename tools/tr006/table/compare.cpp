// Compare the native table and lamp selectors with private TR-005 captures.
#include "simulation/lighting.h"
#include "simulation/shade_table.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>

namespace {
namespace fs = std::filesystem;
const fs::path lab = "research/tr005";

tr::Bytes capture(const fs::path& path, std::size_t length) {
    std::ifstream input(path, std::ios::binary);
    tr::Bytes bytes(length);
    if (!input.read(reinterpret_cast<char*>(bytes.data()), std::streamsize(length)) || input.peek() != EOF)
        throw std::runtime_error("Invalid capture " + path.string());
    return bytes;
}

void compare(const tr::Data& data) {
    const auto table = tr::shadeTable(data);
    std::size_t entries = 0;
    for (int level = 1; level <= 32; ++level) {
        const auto dir = lab / "turn" / std::to_string(level) / "dos";
        for (int angle = 1; angle <= 3; ++angle) {
            const auto shot = capture(dir / ("SHOT0" + std::to_string(angle) + ".RAW"), 75044);
            for (std::size_t row = 0; row < table.size(); ++row) {
                for (std::size_t k = 0; k < table[row].size(); ++k) {
                    if (shot.at(67368 + 256 * row + k) != table[row][k])
                        throw std::runtime_error("Mismatch at level " + std::to_string(level) + ", view " +
                                                 std::to_string(angle) + ", row " + std::to_string(row) +
                                                 ", index " + std::to_string(k));
                    ++entries;
                }
            }
        }
    }
    std::cout << entries << " DOS table entries\n";

    const auto levels = tr::parseLevels(data, data.get("GAME.MIF"));
    std::array<unsigned, 64> flags{};
    unsigned matched = 0;
    for (const auto& map : levels) {
        tr::Bytes bytes;
        const int run = map.number == 4    ? 0
                        : map.number == 13 ? 2
                        : map.number == 24 ? 4
                        : map.number == 32 ? 6
                                           : -1;
        if (run >= 0) {
            std::ifstream input(lab / "ai" / ("dos" + std::to_string(run)) / "dos" / "READ.RAW",
                                std::ios::binary);
            bytes.resize(65537);
            if (!input.read(reinterpret_cast<char*>(bytes.data()), std::streamsize(bytes.size())))
                throw std::runtime_error("Missing DOS data segment");
        }
        for (const auto& flat : map.flats) {
            ++flags.at(flat.flags);
            if (bytes.empty()) continue;
            if (bytes.at(2 + 0x8bb3 + 5 * flat.flat) != flat.flags)
                throw std::runtime_error("Flat flag mismatch in level " + std::to_string(map.number));
            ++matched;
        }
    }
    for (std::size_t i = 0; i < flags.size(); ++i)
        if (flags[i]) std::cout << flags[i] << " flats with F:" << i << '\n';
    std::cout << matched << " flags checked against live DOS records\n";

    // The five color probes store one CFA record per draw. Use the same
    // measured coordinates and fire state but recompute light and colour.
    std::ifstream pixels(lab / "hits" / "palette.csv");
    std::string line;
    std::getline(pixels, line);
    unsigned draws = 0, visible = 0, transparent = 0, unchanged = 0;
    std::array<unsigned, 16> rows{};
    while (std::getline(pixels, line)) {
        std::istringstream input(line);
        std::array<std::string, 12> fields;
        for (auto& field : fields)
            if (!std::getline(input, field, ',')) throw std::runtime_error("Missing pixel data");
        const std::string& series = fields[0];
        const auto tick = std::stoul(fields[1]);
        const auto& raw = fields[11];
        const auto file = "SHOT" + std::to_string(100 + tick / 8).substr(1) + ".RAW";
        const auto shot = capture(lab / "hits" / series / "dos" / file, 4096);
        const auto start = (tick / 2 % 4) * 1024;
        const auto word = [&](std::size_t i) {
            return shot.at(start + i) + 256 * shot.at(start + i + 1);
        };
        const auto sprite = [&](unsigned i) {
            return word(432 + 2 * i);
        };
        if (word(0) != int(tick) || word(2) != 1 || sprite(18) != sprite(2) || sprite(19) != sprite(4) ||
            fields[2] != "1" || raw.size() % 2 || raw.size() > 400)
            throw std::runtime_error("Unsynchronised CFA draw");
        tr::lighting::Field lamps;
        lamps.bind(levels.at(series == "color0" ? 12 : series == "color10" ? 31 : 23));
        tr::Actor actor;
        actor.pos = {sprite(2) / 128., sprite(4) / 128.};
        actor.item = series == "color0" ? 14 : series == "color9" ? 17 : series == "color10" ? 18 : 16;
        actor.pose = (sprite(23) & 0x400) ? 1 : 0;
        actor.attackFrame = sprite(20);
        lamps.observe(actor);
        const double x = word(6) / 128., y = word(8) / 128.;
        lamps.at(x, y, false, {x, y});
        const auto row = lamps.selector(sprite(18), sprite(19));
        const auto& translation = table.at(row);
        if (!std::equal(translation.begin(), translation.end(), shot.begin() + start + 680))
            throw std::runtime_error("CFA row mismatch in " + series + " tick " + fields[1]);
        ++rows.at(row);
        const int first = std::max(0, int(std::int16_t(sprite(10))));
        for (int i = 0; i < 200; ++i) {
            const int offset = 2 * (i - first);
            const int prior = shot.at(start + 480 + i);
            int value = prior;
            if (offset >= 0 && std::size_t(offset) < raw.size()) {
                const auto texel = std::stoul(raw.substr(offset, 2), nullptr, 16);
                if (texel) {
                    value = translation.at(texel);
                    ++visible;
                    if (value == prior) ++unchanged;
                } else {
                    ++transparent;
                }
            }
            if (shot.at(start + 232 + i) != value)
                throw std::runtime_error("CFA colour mismatch in " + series + " tick " + fields[1]);
        }
        ++draws;
    }
    if (draws != 230) throw std::runtime_error("Incomplete CFA series");
    std::cout << draws << " CFA draws, " << visible << " opaque (" << unchanged << " unchanged), "
              << transparent << " transparent\n";
    for (std::size_t i = 0; i < rows.size(); ++i)
        if (rows[i]) std::cout << "row " << i << " used " << rows[i] << " times\n";
}

void radial() {
    unsigned count = 0;
    int radius, d, source, plane;
    while (std::cin >> radius >> d >> source >> plane) {
        if (radius < 300 || radius > 1500 || d < 0 || d > radius + 1 ||
            tr::lighting::sourceRow(d, radius) != source || tr::lighting::planeRow(d, radius) != plane)
            throw std::runtime_error("Light mismatch at radius " + std::to_string(radius) + ", distance " +
                                     std::to_string(d));
        ++count;
    }
    if (count != 6658) throw std::runtime_error("Missing radial records");
    std::cout << count * 2 << " radial results checked against DOS\n";
}

// Standard lighting mode only. dos.py sends one C339h result per record.
void walls() {
    unsigned count = 0;
    int ax, ay, bx, by, x, y, lx, ly;
    unsigned rowA, rowB;
    while (std::cin >> ax >> ay >> bx >> by >> x >> y >> lx >> ly >> rowA >> rowB) {
        tr::lighting::Field lamps;
        const tr::Point eye{x / 128., y / 128.};
        const tr::Point a{ax / 128., ay / 128.}, b{bx / 128., by / 128.};
        lamps.observe(tr::ImpactLight{{lx / 128., ly / 128.}, 500, 6});
        lamps.at(eye.x, eye.y, false, eye);
        if (lamps.wall(a, b, 0) != rowA || lamps.wall(a, b, 1) != rowB)
            throw std::runtime_error("Wall mismatch at record " + std::to_string(count));
        ++count;
    }
    if (count != 750) throw std::runtime_error("Missing C339h records");
    std::cout << count * 2 << " wall endpoints checked against DOS\n";
}
}

int main(int argc, char** argv) {
    try {
        if (argc == 2 && std::string(argv[1]) == "--walls")
            walls();
        else if (argc == 2 && std::string(argv[1]) == "--radial")
            radial();
        else
            compare(tr::Data("research/tr006/original"));
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
