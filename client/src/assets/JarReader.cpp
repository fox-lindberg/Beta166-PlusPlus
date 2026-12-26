// File: JarReader.cpp
// Role: Minimal ZIP Central Directory parser + raw inflate decompression for JAR assets.
#include "b166/client/assets/JarReader.hpp"

#include <zlib.h>

#include <fstream>

namespace b166::client {

namespace {
u16 readLE16(const u8* p) noexcept {
    return static_cast<u16>(p[0] | (p[1] << 8));
}

u32 readLE32(const u8* p) noexcept {
    return static_cast<u32>(p[0]) | (static_cast<u32>(p[1]) << 8) |
           (static_cast<u32>(p[2]) << 16) | (static_cast<u32>(p[3]) << 24);
}
} // namespace

JarReader::JarReader(const std::filesystem::path& jarPath) : path_(jarPath) {
    std::ifstream ifs(path_, std::ios::binary | std::ios::ate);
    if (!ifs) return;

    std::streamoff fileSize = ifs.tellg();
    if (fileSize < 22) return;

    // Locate End of Central Directory signature (0x06054b50) in the last 64 KiB.
    std::size_t searchLen = static_cast<std::size_t>(std::min<std::streamoff>(fileSize, 65557));
    std::vector<u8> tail(searchLen);
    ifs.seekg(fileSize - static_cast<std::streamoff>(searchLen), std::ios::beg);
    ifs.read(reinterpret_cast<char*>(tail.data()), static_cast<std::streamsize>(searchLen));

    std::size_t eocdPos = searchLen;
    for (std::size_t i = searchLen - 22; ; --i) {
        if (tail[i] == 0x50 && tail[i + 1] == 0x4B && tail[i + 2] == 0x05 && tail[i + 3] == 0x06) {
            eocdPos = i;
            break;
        }
        if (i == 0) break;
    }
    if (eocdPos >= searchLen) return;

    u16 totalEntries = readLE16(tail.data() + eocdPos + 10);
    u32 cdSize = readLE32(tail.data() + eocdPos + 12);
    u32 cdOffset = readLE32(tail.data() + eocdPos + 16);

    std::vector<u8> cd(cdSize);
    ifs.seekg(static_cast<std::streamoff>(cdOffset), std::ios::beg);
    ifs.read(reinterpret_cast<char*>(cd.data()), static_cast<std::streamsize>(cdSize));

    std::size_t off = 0;
    for (u16 i = 0; i < totalEntries && off + 46 <= cd.size(); ++i) {
        if (readLE32(cd.data() + off) != 0x02014B50) break;
        Entry e;
        e.method = readLE16(cd.data() + off + 10);
        e.compressedSize = readLE32(cd.data() + off + 20);
        e.uncompressedSize = readLE32(cd.data() + off + 24);
        u16 nameLen = readLE16(cd.data() + off + 28);
        u16 extraLen = readLE16(cd.data() + off + 30);
        u16 commentLen = readLE16(cd.data() + off + 32);
        e.localHeaderOffset = readLE32(cd.data() + off + 42);

        if (off + 46 + nameLen > cd.size()) break;
        std::string name(reinterpret_cast<const char*>(cd.data() + off + 46), nameLen);
        entries_[std::move(name)] = e;
        off += 46 + nameLen + extraLen + commentLen;
    }
    isOpen_ = true;
}

bool JarReader::hasEntry(const std::string& name) const noexcept {
    return entries_.find(name) != entries_.end();
}

std::vector<std::string> JarReader::listEntries() const {
    std::vector<std::string> out;
    out.reserve(entries_.size());
    for (const auto& [k, _] : entries_) out.push_back(k);
    return out;
}

std::optional<std::vector<u8>> JarReader::readEntry(const std::string& name) const {
    auto it = entries_.find(name);
    if (it == entries_.end()) return std::nullopt;
    const Entry& e = it->second;

    std::ifstream ifs(path_, std::ios::binary);
    if (!ifs) return std::nullopt;

    u8 lh[30]{};
    ifs.seekg(static_cast<std::streamoff>(e.localHeaderOffset), std::ios::beg);
    ifs.read(reinterpret_cast<char*>(lh), 30);
    if (readLE32(lh) != 0x04034B50) return std::nullopt;

    u16 nameLen = readLE16(lh + 26);
    u16 extraLen = readLE16(lh + 28);
    ifs.seekg(static_cast<std::streamoff>(e.localHeaderOffset) + 30 + nameLen + extraLen, std::ios::beg);

    std::vector<u8> comp(e.compressedSize);
    if (e.compressedSize > 0) {
        ifs.read(reinterpret_cast<char*>(comp.data()), static_cast<std::streamsize>(e.compressedSize));
    }

    if (e.method == 0) {
        return comp;
    }
    if (e.method == 8) {
        std::vector<u8> out(e.uncompressedSize);
        z_stream zs{};
        if (inflateInit2(&zs, -MAX_WBITS) != Z_OK) return std::nullopt;
        zs.next_in = reinterpret_cast<Bytef*>(comp.data());
        zs.avail_in = static_cast<uInt>(comp.size());
        zs.next_out = reinterpret_cast<Bytef*>(out.data());
        zs.avail_out = static_cast<uInt>(out.size());
        int ret = inflate(&zs, Z_FINISH);
        inflateEnd(&zs);
        if (ret != Z_STREAM_END) return std::nullopt;
        return out;
    }
    return std::nullopt;
}

} // namespace b166::client
