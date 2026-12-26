// File: Chunk.cpp
// Role: Chunk skylight/heightmap calculation and McRegion Level NBT serialization.
#include "b166/world/chunk/Chunk.hpp"
#include "b166/block/Block.hpp"

namespace b166 {

Chunk::Chunk(i32 xPos, i32 zPos)
    : xPosition(xPos)
    , zPosition(zPos)
    , blocks(kBlockCount, 0)
    , data(kBlockCount)
    , skylightMap(kBlockCount)
    , blocklightMap(kBlockCount) {}

Chunk::Chunk(std::vector<u8> blockData, i32 xPos, i32 zPos)
    : xPosition(xPos)
    , zPosition(zPos)
    , blocks(std::move(blockData))
    , data(kBlockCount)
    , skylightMap(kBlockCount)
    , blocklightMap(kBlockCount) {
    if (blocks.size() != kBlockCount) {
        blocks.resize(kBlockCount, 0);
    }
}

void Chunk::generateSkylightMap() {
    i32 lowest = 127;
    for (i32 x = 0; x < 16; ++x) {
        for (i32 z = 0; z < 16; ++z) {
            i32 y = 127;
            std::size_t colBase = static_cast<std::size_t>((x << 11) | (z << 7));
            while (y > 0 && Block::lightOpacity[blocks[colBase + static_cast<std::size_t>(y - 1)]] == 0) {
                --y;
            }
            heightMap[static_cast<std::size_t>((z << 4) | x)] = static_cast<u8>(y);
            if (y < lowest) lowest = y;

            // Fill direct skylight down through translucent/air columns.
            i32 light = 15;
            i32 ly = 127;
            do {
                light -= Block::lightOpacity[blocks[colBase + static_cast<std::size_t>(ly)]];
                if (light > 0) {
                    skylightMap.setNibble(x, ly, z, light);
                }
                --ly;
            } while (ly > 0 && light > 0);
        }
    }
    lowestBlockHeight = lowest;
    isModified = true;
}

void Chunk::relightBlock(i32 x, i32 y, i32 z) {
    i32 oldHeight = heightMap[static_cast<std::size_t>((z << 4) | x)];
    i32 newHeight = oldHeight;
    if (y > oldHeight) newHeight = y;

    std::size_t colBase = static_cast<std::size_t>((x << 11) | (z << 7));
    while (newHeight > 0 && Block::lightOpacity[blocks[colBase + static_cast<std::size_t>(newHeight - 1)]] == 0) {
        --newHeight;
    }
    if (newHeight == oldHeight) return;

    heightMap[static_cast<std::size_t>((z << 4) | x)] = static_cast<u8>(newHeight);
    if (newHeight < lowestBlockHeight) lowestBlockHeight = newHeight;

    i32 light = 15;
    for (i32 ly = 127; ly >= 0; --ly) {
        light -= Block::lightOpacity[blocks[colBase + static_cast<std::size_t>(ly)]];
        if (light < 0) light = 0;
        skylightMap.setNibble(x, ly, z, light);
    }
    isModified = true;
}

nbt::NBTTagCompound Chunk::writeToNBT() const {
    nbt::NBTTagCompound level;
    level.setInteger("xPos", xPosition);
    level.setInteger("zPos", zPosition);
    level.setLong("LastUpdate", lastSaveTime);
    level.setByteArray("Blocks", blocks);
    level.setByteArray("Data", data.data);
    level.setByteArray("SkyLight", skylightMap.data);
    level.setByteArray("BlockLight", blocklightMap.data);
    level.setByteArray("HeightMap", std::vector<u8>(heightMap.begin(), heightMap.end()));
    level.setBoolean("TerrainPopulated", isTerrainPopulated);
    level.setTagList("Entities", nbt::NBTTagList{});
    level.setTagList("TileEntities", nbt::NBTTagList{});
    return level;
}

Chunk Chunk::readFromNBT(const nbt::NBTTagCompound& level) {
    Chunk c(level.getInteger("xPos"), level.getInteger("zPos"));
    c.lastSaveTime = level.getLong("LastUpdate");
    c.isTerrainPopulated = level.getBoolean("TerrainPopulated");

    auto b = level.getByteArray("Blocks");
    if (b.size() == kBlockCount) c.blocks = std::move(b);

    auto d = level.getByteArray("Data");
    if (d.size() == kBlockCount / 2) c.data.data = std::move(d);

    auto sl = level.getByteArray("SkyLight");
    if (sl.size() == kBlockCount / 2) c.skylightMap.data = std::move(sl);

    auto bl = level.getByteArray("BlockLight");
    if (bl.size() == kBlockCount / 2) c.blocklightMap.data = std::move(bl);

    auto hm = level.getByteArray("HeightMap");
    if (hm.size() == 256) {
        std::copy(hm.begin(), hm.end(), c.heightMap.begin());
    } else {
        c.generateSkylightMap();
    }
    return c;
}

} // namespace b166
