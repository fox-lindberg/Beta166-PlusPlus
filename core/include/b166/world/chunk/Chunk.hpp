// File: Chunk.hpp
// Role: Beta 1.6.6 16x128x16 chunk storage (X-Z-Y layout), heightmap, light, and NBT I/O.
#pragma once

#include "b166/nbt/NBT.hpp"
#include "b166/util/Types.hpp"
#include "b166/world/chunk/NibbleArray.hpp"

#include <array>
#include <vector>

namespace b166 {

class Chunk {
public:
    static constexpr std::size_t kBlockCount = 16 * 128 * 16; // 32768

    Chunk(i32 xPos, i32 zPos);
    Chunk(std::vector<u8> blockData, i32 xPos, i32 zPos);

    static constexpr std::size_t index(i32 x, i32 y, i32 z) noexcept {
        return static_cast<std::size_t>((x << 11) | (z << 7) | y);
    }

    i32 getBlockID(i32 x, i32 y, i32 z) const noexcept {
        return blocks[index(x, y, z)];
    }

    void setBlockID(i32 x, i32 y, i32 z, i32 id) noexcept {
        blocks[index(x, y, z)] = static_cast<u8>(id);
        isModified = true;
    }

    i32 getBlockMetadata(i32 x, i32 y, i32 z) const noexcept { return data.getNibble(x, y, z); }
    void setBlockMetadata(i32 x, i32 y, i32 z, i32 meta) noexcept {
        data.setNibble(x, y, z, meta);
        isModified = true;
    }

    i32 getSavedLightValue(bool isSkyLight, i32 x, i32 y, i32 z) const noexcept {
        return isSkyLight ? skylightMap.getNibble(x, y, z) : blocklightMap.getNibble(x, y, z);
    }

    void setLightValue(bool isSkyLight, i32 x, i32 y, i32 z, i32 value) noexcept {
        if (isSkyLight) skylightMap.setNibble(x, y, z, value);
        else blocklightMap.setNibble(x, y, z, value);
        isModified = true;
    }

    i32 getHeightValue(i32 x, i32 z) const noexcept {
        return heightMap[static_cast<std::size_t>((z << 4) | x)];
    }

    void generateSkylightMap();
    void relightBlock(i32 x, i32 y, i32 z);

    // McRegion Level compound serialization.
    nbt::NBTTagCompound writeToNBT() const;
    static Chunk readFromNBT(const nbt::NBTTagCompound& levelTag);

    i32 xPosition = 0;
    i32 zPosition = 0;
    std::vector<u8> blocks;
    NibbleArray data;
    NibbleArray skylightMap;
    NibbleArray blocklightMap;
    std::array<u8, 256> heightMap{};
    i32 lowestBlockHeight = 0;
    bool isTerrainPopulated = false;
    bool isModified = false;
    i64 lastSaveTime = 0;
};

} // namespace b166
