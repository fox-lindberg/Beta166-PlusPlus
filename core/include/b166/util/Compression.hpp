// File: Compression.hpp
// Role: Thin zlib and gzip buffer compression/decompression helpers using system zlib.
#pragma once

#include "b166/util/Types.hpp"

#include <cstddef>
#include <vector>

namespace b166::Compression {

std::vector<u8> gzipCompress(const u8* data, std::size_t size, int level = 6);
std::vector<u8> gzipDecompress(const u8* data, std::size_t size);

std::vector<u8> zlibCompress(const u8* data, std::size_t size, int level = 6);
std::vector<u8> zlibDecompress(const u8* data, std::size_t size);

inline std::vector<u8> gzipCompress(const std::vector<u8>& in, int level = 6) {
    return gzipCompress(in.data(), in.size(), level);
}
inline std::vector<u8> gzipDecompress(const std::vector<u8>& in) {
    return gzipDecompress(in.data(), in.size());
}
inline std::vector<u8> zlibCompress(const std::vector<u8>& in, int level = 6) {
    return zlibCompress(in.data(), in.size(), level);
}
inline std::vector<u8> zlibDecompress(const std::vector<u8>& in) {
    return zlibDecompress(in.data(), in.size());
}

} // namespace b166::Compression
