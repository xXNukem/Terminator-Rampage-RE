#pragma once
#include <filesystem>
namespace tr {
struct Game;
void save(const Game&, const std::filesystem::path&);
void load(Game&, const std::filesystem::path&);
} // namespace tr
