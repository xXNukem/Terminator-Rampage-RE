#include "audio/resources.h"
#include <algorithm>
namespace tr::ail {
namespace {
struct Effect {
    int rate{};
    Sample sample;
};

Effect decodeVoc(const Bytes& bytes) {
    Cursor stream(bytes);
    stream.tag("Creative Voice File\x1a");
    const auto header = stream.little(2);
    const auto version = stream.little(2);
    require(header >= 26 && stream.little(2) == ((0x1233u - version) & 65535u), "Bad VOC header");
    stream.skip(header - 26);

    // Every VOC in this release contains one mono type-1 block and an end marker.
    require(stream.read() == 1, "Unsupported VOC block");
    const auto size = stream.little(3);
    require(size > 2 && size + 1 == stream.remaining(), "Bad VOC length");
    const auto divisor = 256 - stream.read();
    require(stream.read() == 0, "Expected VOC PCM8");
    Effect result;
    result.rate = (1000000 + divisor / 2) / divisor;
    result.sample.pcm.reserve(size - 2);
    for (unsigned i = 2; i < size; ++i)
        result.sample.pcm.push_back((stream.read() - 128) / 128.f);
    require(stream.read() == 0, "Missing VOC end marker");
    return result;
}

} // namespace

Bank decodeBank(const Bytes& bytes) {
    Cursor directory(bytes);
    require(bytes.size() > 2 && (bytes.size() - 2) % 20 == 0, "Invalid AIL bank size");
    const auto records = 2 + (bytes.size() - 2) / 20 * 6;
    Bank bank;
    while (true) {
        const auto id = directory.little(2);
        if (id == 0xffff) break;
        const auto address = directory.little(4);
        require(address >= records && (address - records) % 14 == 0, "Bad AIL instrument address");
        Cursor record(bytes);
        record.skip(address);
        require(record.little(2) == 14, "Unsupported AIL instrument");
        Patch patch{};
        patch.note = record.read();
        for (Byte& value : patch.modulator)
            value = record.read();
        patch.connection = record.read();
        for (Byte& value : patch.carrier)
            value = record.read();
        require(bank.emplace(id, patch).second, "Duplicate AIL instrument");
    }
    require(!bank.empty() && directory.remaining() == bank.size() * 14, "Bad AIL instrument table");
    return bank;
}

Samples loadEffects(const Data& data) {
    Samples result;
    for (const auto& name : data.names("VOC")) {
        try {
            auto effect = decodeVoc(data.get(name));
            auto& group = result.byRate[effect.rate];
            result.index.emplace(name, std::make_pair(effect.rate, group.size()));
            group.push_back(std::move(effect.sample));
        } catch (const std::runtime_error& error) {
            throw std::runtime_error(name + ": " + error.what());
        }
    }
    return result;
}

std::string musicName(std::string name) {
    if (!name.empty() && name.find('.') == std::string::npos) name += ".XFM";
    return upper(std::move(name));
}

} // namespace tr::ail
