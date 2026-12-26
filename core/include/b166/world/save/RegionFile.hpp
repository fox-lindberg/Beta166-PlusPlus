// File: RegionFile.hpp
// Role: Beta 1.6.6 McRegion (.mcr) 32x32 chunk container with 4 KiB sector allocation,
//       GZIP (v1) / ZLIB (v2) read support, and ZLIB (v2) write support.
#pragma once

#include "b166/nbt/NBT.hpp"
#include "b166/util/Types.hpp"

#include <array>
#include <filesystem>
#include <fstream>
#include <mutex>
#include <optional>
#include <vector>

namespace b166::save {

class RegionFile {
public:
    static constexpr i32 kSectorBytes = 4096;
    static constexpr i32 kRegionDim   = 32;

    explicit RegionFile(const std::filesystem::path& path);
    ~RegionFile();

    RegionFile(const RegionFile&) = delete;
    RegionFile& operator=(const RegionFile&) = delete;

    bool isChunkSaved(i32 chunkX, i32 chunkZ) const noexcept;
    std::optional<std::vector<u8>> readChunkRaw(i32 chunkX, i32 chunkZ);
    bool writeChunkRaw(i32 chunkX, i32 chunkZ, const std::vector<u8>& uncompressedNbt);

    std::optional<nbt::NBTTagCompound> readChunkNBT(i32 chunkX, i32 chunkZ);
    bool writeChunkNBT(i32 chunkX, i32 chunkZ, const nbt::NBTTagCompound& root);

    i32 getSizeDelta() noexcept;
    void close();

private:
    static bool outOfBounds(i32 x, i32 z) noexcept {
        return x < 0 || x >= kRegionDim || z < 0 || z >= kRegionDim;
    }

    i32 getOffset(i32 x, i32 z) const noexcept { return offsets_[x + z * kRegionDim]; }
    void setOffset(i32 x, i32 z, i32 val);
    void setTimestamp(i32 x, i32 z, i32 timestamp);
    void writeSectorData(i32 sectorNumber, const u8* compressed, std::size_t length);

    std::filesystem::path path_;
    std::fstream file_;
    mutable std::mutex mutex_;
    std::array<i32, 1024> offsets_{};
    std::array<i32, 1024> timestamps_{};
    std::vector<bool> sectorFree_;
    i32 sizeDelta_ = 0;
};

} // namespace b166::save
