#pragma once
#include "assets/data.h"
#include <chrono>
#include <filesystem>
#include <fstream>
#include <stdexcept>
namespace tr::storage {
namespace fs = std::filesystem;
struct Pending {
    fs::path directory;
    fs::path file;
    ~Pending() {
        std::error_code ignored;
        fs::remove(file, ignored);
        fs::remove(directory, ignored);
    }
};

inline void publish(const fs::path& path, const Bytes& bytes) {
    if (!path.parent_path().empty()) fs::create_directories(path.parent_path());
    const auto stamp = std::chrono::steady_clock::now().time_since_epoch().count();
    auto directory = path;
    directory += ".pending-" + std::to_string(stamp);
    if (!fs::create_directory(directory)) throw std::runtime_error("Cannot reserve temporary file");
    Pending pending{directory, directory / "snapshot"};
    std::ofstream out(pending.file, std::ios::binary);
    out.write(reinterpret_cast<const char*>(bytes.data()), std::streamsize(bytes.size()));
    out.close();
    if (!out) throw std::runtime_error("Failed to write Rampage file");
    // Same filesystem, atomic replacement. Never remove the previous slot first.
    fs::rename(pending.file, path);
}
}
