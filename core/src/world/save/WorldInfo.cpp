// File: WorldInfo.cpp
// Role: NBT serialization/deserialization for Beta 1.6.6 level.dat WorldInfo.
#include "b166/world/save/WorldInfo.hpp"

#include <chrono>

namespace b166::save {

namespace {
i64 currentEpochMillis() noexcept {
    auto now = std::chrono::system_clock::now().time_since_epoch();
    return std::chrono::duration_cast<std::chrono::milliseconds>(now).count();
}
} // namespace

WorldInfo::WorldInfo(const nbt::NBTTagCompound& tag)
    : randomSeed(tag.getLong("RandomSeed"))
    , spawnX(tag.getInteger("SpawnX"))
    , spawnY(tag.getInteger("SpawnY"))
    , spawnZ(tag.getInteger("SpawnZ"))
    , worldTime(tag.getLong("Time"))
    , lastTimePlayed(tag.getLong("LastPlayed"))
    , sizeOnDisk(tag.getLong("SizeOnDisk"))
    , levelName(tag.getString("LevelName"))
    , saveVersion(tag.getInteger("version"))
    , raining(tag.getBoolean("raining"))
    , rainTime(tag.getInteger("rainTime"))
    , thundering(tag.getBoolean("thundering"))
    , thunderTime(tag.getInteger("thunderTime")) {
    if (tag.hasKey("Player")) {
        playerTag = tag.getCompoundTag("Player");
        dimension = playerTag->getInteger("Dimension");
    }
}

WorldInfo::WorldInfo(i64 seed, std::string name)
    : randomSeed(seed), levelName(std::move(name)) {}

nbt::NBTTagCompound WorldInfo::toNBTTagCompound() const {
    nbt::NBTTagCompound tag;
    tag.setLong("RandomSeed", randomSeed);
    tag.setInteger("SpawnX", spawnX);
    tag.setInteger("SpawnY", spawnY);
    tag.setInteger("SpawnZ", spawnZ);
    tag.setLong("Time", worldTime);
    tag.setLong("SizeOnDisk", sizeOnDisk);
    tag.setLong("LastPlayed", currentEpochMillis());
    tag.setString("LevelName", levelName);
    tag.setInteger("version", saveVersion);
    tag.setInteger("rainTime", rainTime);
    tag.setBoolean("raining", raining);
    tag.setInteger("thunderTime", thunderTime);
    tag.setBoolean("thundering", thundering);
    if (playerTag.has_value()) {
        tag.setCompoundTag("Player", *playerTag);
    }
    return tag;
}

} // namespace b166::save
