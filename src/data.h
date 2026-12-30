#pragma once
#include <cstdint>
#include <filesystem>
#include <map>
#include <string>
#include <vector>

namespace tr {
using Bytes = std::vector<std::uint8_t>;
std::string upper(std::string text);

class Data {
public:
    explicit Data(const std::filesystem::path& directory);
    const Bytes& get(std::string name) const;
    bool has(std::string name) const;
    std::vector<std::string> names(std::string extension) const; // "IMG", "FLC", etc.
    std::size_t count() const { return archive.size(); }
    static std::map<std::string, Bytes> parse(const Bytes& file);

private:
    std::map<std::string, Bytes> archive;
    std::map<std::string, std::filesystem::path> files;
    mutable std::map<std::string, Bytes> external;
};
}
