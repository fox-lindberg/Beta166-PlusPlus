// File: WorldInfo.hpp
// Role: Exact port of Beta 1.6.6 WorldInfo (level.dat Data compound metadata).
#pragma once

#include "b166/nbt/NBT.hpp"
#include "b166/util/Types.hpp"

#include <optional>
#include <string>

namespace b166::save {

class WorldInfo {
public:
    WorldInfo() = default;
    explicit WorldInfo(const nbt::NBTTagCompound& tag);
    WorldInfo(i64 seed, std::string levelName);

    nbt::NBTTagCompound toNBTTagCompound() const;

    i64 randomSeed = 0;
    i32 spawnX = 0;
    i32 spawnY = 0;
    i32 spawnZ = 0;
    i64 worldTime = 0;
    i64 lastTimePlayed = 0;
    i64 sizeOnDisk = 0;
    std::string levelName;
    i32 saveVersion = 19132; // Beta 1.3–1.8 McRegion format version
    i32 dimension = 0;
    bool raining = false;
    i32 rainTime = 0;
    bool thundering = false;
    i32 thunderTime = 0;
    std::optional<nbt::NBTTagCompound> playerTag;
};

} // namespace b166::save
