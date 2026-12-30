#include "simulation/shade_table.h"

#include <array>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <string>
#include <system_error>

namespace tr {
namespace {
namespace fs = std::filesystem;

struct TableFixture {
    fs::path directory;
    TableFixture() {
        const auto key = std::chrono::steady_clock::now().time_since_epoch().count();
        directory = fs::temp_directory_path() / ("rampage-table-test-" + std::to_string(key));
        if (!fs::create_directory(directory)) throw std::runtime_error("Cannot reserve table test directory");
    }
    ~TableFixture() {
        std::error_code ignored;
        fs::remove_all(directory, ignored);
    }
    void write(const char* name, const Bytes& bytes) const {
        std::ofstream out(directory / name, std::ios::binary);
        out.write(reinterpret_cast<const char*>(bytes.data()), std::streamsize(bytes.size()));
        out.close();
        if (!out) throw std::runtime_error("Cannot write table fixture");
    }
};

void testUnavailableTable() {
    TableFixture fixture;
    Bytes bsa(21);
    bsa[0] = bsa[17] = 1;
    bsa[3] = 'A';
    fixture.write("GLOBAL.BSA", bsa);
    fixture.write("GAME.MIF", {0});
    const auto identity = shadeTable(Data(fixture.directory));
    for (const auto& row : identity)
        for (std::size_t n = 0; n < row.size(); ++n)
            if (row[n] != n) throw std::runtime_error("Missing table did not preserve source indices");
    for (const auto length : {2, 69044}) {
        Bytes bad(length);
        bad[0] = 'M';
        bad[1] = 'Z';
        fixture.write("RAMPAGE.EXE", bad);
        const Data damaged(fixture.directory);
        try {
            shadeTable(damaged);
        } catch (const std::runtime_error&) {
            continue;
        }
        throw std::runtime_error("Accepted damaged RAMPAGE.EXE shade table");
    }
}
}

void testTable(const Data& data) {
    // Per-row FNV-1a fingerprints from the 96 conventional-memory DOS
    // captures, independent of the executable reader and the renderer.
    constexpr std::array<std::uint32_t, 16> expected{0x90a458c5u, 0xf5477a63u, 0xac0ebea8u, 0x1bc4e766u,
                                                     0xe1488608u, 0xc248ae9cu, 0x159919e2u, 0x46182b7eu,
                                                     0x2aacc2c4u, 0xf7bc0cbfu, 0x30c388bbu, 0x1bb29c30u,
                                                     0x26e6455du, 0x177363c5u, 0x177363c5u, 0xe6a1d1c5u};
    const auto table = shadeTable(data);
    for (std::size_t row = 0; row < table.size(); ++row) {
        std::uint32_t hash = 2166136261u;
        for (std::size_t index = 0; index < table[row].size(); ++index) {
            const auto value = table[row][index];
            hash = (hash ^ value) * 16777619u;
            if (row < 13) {
                if ((row == 0 || index < 16) && value != index)
                    throw std::runtime_error("DOS identity or protected colour changed");
                if (index >= 16 && value < 16) throw std::runtime_error("Shade entered protected range");
            } else if (value != (row == 15 || index < 16 ? 0 : 112)) {
                throw std::runtime_error("DOS terminal shade rows changed");
            }
        }
        if (hash != expected[row]) throw std::runtime_error("DOS shade row " + std::to_string(row));
    }
    testUnavailableTable();
}
}
