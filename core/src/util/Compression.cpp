// File: Compression.cpp
// Role: zlib/gzip stream compression wrappers matching Java GZIP/Deflater/Inflater streams.
#include "b166/util/Compression.hpp"

#include <zlib.h>

#include <array>
#include <stdexcept>

namespace b166::Compression {

namespace {
std::vector<u8> compressWithWindowBits(const u8* data, std::size_t size, int level, int windowBits) {
    z_stream zs{};
    if (deflateInit2(&zs, level, Z_DEFLATED, windowBits, 8, Z_DEFAULT_STRATEGY) != Z_OK) {
        throw std::runtime_error("deflateInit2 failed");
    }

    zs.next_in = const_cast<Bytef*>(reinterpret_cast<const Bytef*>(data));
    zs.avail_in = static_cast<uInt>(size);

    std::vector<u8> out;
    std::array<u8, 16384> chunk{};
    int ret = Z_OK;
    do {
        zs.next_out = reinterpret_cast<Bytef*>(chunk.data());
        zs.avail_out = static_cast<uInt>(chunk.size());
        ret = deflate(&zs, Z_FINISH);
        if (ret != Z_OK && ret != Z_STREAM_END) {
            deflateEnd(&zs);
            throw std::runtime_error("deflate failed");
        }
        std::size_t produced = chunk.size() - zs.avail_out;
        out.insert(out.end(), chunk.begin(), chunk.begin() + static_cast<std::ptrdiff_t>(produced));
    } while (ret != Z_STREAM_END);

    deflateEnd(&zs);
    return out;
}

std::vector<u8> decompressWithWindowBits(const u8* data, std::size_t size, int windowBits) {
    z_stream zs{};
    if (inflateInit2(&zs, windowBits) != Z_OK) {
        throw std::runtime_error("inflateInit2 failed");
    }

    zs.next_in = const_cast<Bytef*>(reinterpret_cast<const Bytef*>(data));
    zs.avail_in = static_cast<uInt>(size);

    std::vector<u8> out;
    std::array<u8, 16384> chunk{};
    int ret = Z_OK;
    do {
        zs.next_out = reinterpret_cast<Bytef*>(chunk.data());
        zs.avail_out = static_cast<uInt>(chunk.size());
        ret = inflate(&zs, 0);
        if (ret != Z_OK && ret != Z_STREAM_END) {
            inflateEnd(&zs);
            throw std::runtime_error("inflate failed");
        }
        std::size_t produced = chunk.size() - zs.avail_out;
        out.insert(out.end(), chunk.begin(), chunk.begin() + static_cast<std::ptrdiff_t>(produced));
    } while (ret != Z_STREAM_END);

    inflateEnd(&zs);
    return out;
}
} // namespace

std::vector<u8> gzipCompress(const u8* data, std::size_t size, int level) {
    return compressWithWindowBits(data, size, level, 15 + 16);
}

std::vector<u8> gzipDecompress(const u8* data, std::size_t size) {
    return decompressWithWindowBits(data, size, 15 + 16);
}

std::vector<u8> zlibCompress(const u8* data, std::size_t size, int level) {
    return compressWithWindowBits(data, size, level, 15);
}

std::vector<u8> zlibDecompress(const u8* data, std::size_t size) {
    return decompressWithWindowBits(data, size, 15);
}

} // namespace b166::Compression
