#include "assets/data.h"

#include <algorithm>
#include <fstream>
#include <stdexcept>

namespace tr {
namespace {
Bytes read(const std::filesystem::path& path) {
    std::ifstream input(path, std::ios::binary | std::ios::ate);
    const auto length = input.tellg();
    if (length <= 0 || length > 128 * 1024 * 1024)
        throw std::runtime_error("Missing or invalid file: " + path.u8string());
    Bytes bytes(static_cast<std::size_t>(length));
    input.seekg(0);
    if (!input.read(reinterpret_cast<char*>(bytes.data()), length))
        throw std::runtime_error("Short read: " + path.u8string());
    return bytes;
}
}
std::string upper(std::string text) {
    for (auto& ch : text)
        if (ch >= 'a' && ch <= 'z') ch -= 'a' - 'A';
    return text;
}

std::map<std::string, Bytes> Data::parse(const Bytes& file) {
    const auto invalid = [] {
        throw std::runtime_error("Invalid GLOBAL.BSA directory or payload");
    };
    if (file.size() < 2) invalid();
    const std::size_t count = file[0] + 256u * file[1];
    if (!count || count > (file.size() - 2) / 18) invalid();
    const auto end = file.size() - count * 18;
    std::size_t pos = 2;
    std::map<std::string, Bytes> result;
    for (auto record = end; record < file.size(); record += 18) {
        std::string name;
        for (auto i = record; i < record + 14 && file[i]; ++i) {
            const unsigned c = file[i];
            if (c < 33 || c > 126 || c == '/' || c == '\\' || c == ':') invalid();
            name.push_back(char(c));
        }
        name = upper(name);
        if (name.empty() || name.front() == '.' || name.back() == '.' || name.find("..") != name.npos)
            invalid();
        std::uint32_t size = 0;
        for (int i = 0; i < 4; ++i)
            size |= std::uint32_t(file[record + 14 + i]) << (8 * i);
        if (!size || size > end - pos ||
            !result.emplace(name, Bytes(file.begin() + pos, file.begin() + pos + size)).second)
            invalid();
        pos += size;
    }
    if (pos != end) invalid();
    return result;
}

Data::Data(const std::filesystem::path& directory) {
    for (const auto& entry : std::filesystem::directory_iterator(directory)) {
        if (!entry.is_regular_file()) continue;
        const auto key = upper(entry.path().filename().u8string());
        if (!files.emplace(key, entry.path()).second)
            throw std::runtime_error("Ambiguous DOS file name: " + key);
    }
    if (!has("GLOBAL.BSA") || !has("GAME.MIF")) throw std::runtime_error("Expected GLOBAL.BSA and GAME.MIF");
    archive = parse(read(files.at("GLOBAL.BSA")));
}
bool Data::has(std::string name) const {
    name = upper(name);
    return archive.count(name) || files.count(name);
}
const Bytes& Data::get(std::string name) const {
    name = upper(name);
    if (auto it = archive.find(name); it != archive.end()) return it->second;
    if (auto it = external.find(name); it != external.end()) return it->second;
    if (auto it = files.find(name); it != files.end())
        return external.emplace(name, read(it->second)).first->second;
    throw std::runtime_error("Missing resource: " + name);
}
std::vector<std::string> Data::names(std::string extension) const {
    std::vector<std::string> result;
    extension = upper(extension);
    if (!extension.empty() && extension[0] != '.') extension = "." + extension;
    const auto append = [&](const auto& source) {
        for (const auto& entry : source) {
            const auto& key = entry.first;
            if (key.size() >= extension.size() &&
                key.compare(key.size() - extension.size(), extension.size(), extension) == 0)
                result.push_back(key);
        }
    };
    append(archive);
    if (!extension.empty()) append(files);
    return result;
}
}
