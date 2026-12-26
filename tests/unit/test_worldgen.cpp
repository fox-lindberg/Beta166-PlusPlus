// File: test_worldgen.cpp
// Role: Unit tests for Phase 3 Chunk, NibbleArray, Biomes, and Overworld terrain generation.
#include "b166/block/Block.hpp"
#include "b166/world/biome/BiomeGenBase.hpp"
#include "b166/world/biome/WorldChunkManager.hpp"
#include "b166/world/chunk/Chunk.hpp"
#include "b166/world/gen/ChunkProviderGenerate.hpp"

#include <gtest/gtest.h>

using namespace b166;

TEST(ChunkTest, NibbleAndNBTRoundTrip) {
    Block::init();
    Chunk chunk(3, -4);
    chunk.setBlockID(5, 64, 7, Block::STONE);
    chunk.setBlockMetadata(5, 64, 7, 13);
    chunk.setLightValue(false, 5, 64, 7, 9);
    chunk.generateSkylightMap();

    EXPECT_EQ(chunk.getBlockID(5, 64, 7), Block::STONE);
    EXPECT_EQ(chunk.getBlockMetadata(5, 64, 7), 13);
    EXPECT_EQ(chunk.getSavedLightValue(false, 5, 64, 7), 9);
    EXPECT_EQ(chunk.getHeightValue(5, 7), 65);

    auto levelTag = chunk.writeToNBT();
    Chunk restored = Chunk::readFromNBT(levelTag);
    EXPECT_EQ(restored.xPosition, 3);
    EXPECT_EQ(restored.zPosition, -4);
    EXPECT_EQ(restored.getBlockID(5, 64, 7), Block::STONE);
    EXPECT_EQ(restored.getBlockMetadata(5, 64, 7), 13);
    EXPECT_EQ(restored.getSavedLightValue(false, 5, 64, 7), 9);
}

TEST(BiomeTest, LookupTableAndRemnants) {
    BiomeGenBase::init();
    EXPECT_EQ(BiomeGenBase::getBiome(0.05f, 0.5f), &BiomeGenBase::tundra);
    EXPECT_EQ(BiomeGenBase::getBiome(0.99f, 0.99f), &BiomeGenBase::rainforest);
    EXPECT_EQ(BiomeGenBase::iceDesert.topBlock, Block::SAND);
    EXPECT_TRUE(BiomeGenBase::iceDesert.enableSnow);
    EXPECT_EQ(BiomeGenBase::sky.biomeName, "Sky");
}

TEST(WorldGenTest, Seed404OverworldChunkIsDeterministicAndValid) {
    Block::init();
    WorldChunkManager wcm1(404LL);
    ChunkProviderGenerate gen1(404LL, wcm1);
    Chunk c1 = gen1.provideChunk(0, 0);

    WorldChunkManager wcm2(404LL);
    ChunkProviderGenerate gen2(404LL, wcm2);
    Chunk c2 = gen2.provideChunk(0, 0);

    EXPECT_EQ(c1.blocks, c2.blocks);

    // Every column at y=0 must be bedrock in Beta 1.6.6.
    for (i32 x = 0; x < 16; ++x) {
        for (i32 z = 0; z < 16; ++z) {
            EXPECT_EQ(c1.getBlockID(x, 0, z), Block::BEDROCK);
        }
    }

    // Must contain stone and either air or water.
    std::size_t stoneCount = 0;
    std::size_t airCount = 0;
    for (u8 b : c1.blocks) {
        if (b == Block::STONE) ++stoneCount;
        if (b == Block::AIR) ++airCount;
    }
    EXPECT_GT(stoneCount, 1000U);
    EXPECT_GT(airCount, 1000U);
}
