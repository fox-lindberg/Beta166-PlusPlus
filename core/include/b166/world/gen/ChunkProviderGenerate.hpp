// File: ChunkProviderGenerate.hpp
// Role: Beta 1.6.6 Overworld base terrain and biome surface generator.
#pragma once

#include "b166/util/JavaRandom.hpp"
#include "b166/util/Noise.hpp"
#include "b166/util/Types.hpp"
#include "b166/world/biome/WorldChunkManager.hpp"
#include "b166/world/chunk/Chunk.hpp"

#include <vector>

namespace b166 {

class ChunkProviderGenerate {
public:
    ChunkProviderGenerate(i64 worldSeed, WorldChunkManager& chunkManager);

    Chunk provideChunk(i32 chunkX, i32 chunkZ);

    void generateTerrain(i32 chunkX, i32 chunkZ, std::vector<u8>& blocks,
                         const std::vector<double>& temps);
    void replaceBlocksForBiome(i32 chunkX, i32 chunkZ, std::vector<u8>& blocks,
                               const std::vector<const BiomeGenBase*>& biomes);

private:
    std::vector<double>& initializeNoiseField(std::vector<double>& out,
                                              i32 xPos, i32 yPos, i32 zPos,
                                              i32 xSize, i32 ySize, i32 zSize);

    i64 seed_ = 0;
    WorldChunkManager& chunkManager_;
    JavaRandom rand_;

    NoiseGeneratorOctaves minLimitPerlin_;
    NoiseGeneratorOctaves maxLimitPerlin_;
    NoiseGeneratorOctaves mainPerlin_;
    NoiseGeneratorOctaves sandGravelPerlin_;
    NoiseGeneratorOctaves stoneDepthPerlin_;
    NoiseGeneratorOctaves scaleNoise_;
    NoiseGeneratorOctaves depthNoise_;
    NoiseGeneratorOctaves mobSpawnerNoise_;

    std::vector<double> noiseField_;
    std::vector<double> sandNoise_;
    std::vector<double> gravelNoise_;
    std::vector<double> stoneNoise_;
    std::vector<double> mainNoiseBuf_;
    std::vector<double> minLimitBuf_;
    std::vector<double> maxLimitBuf_;
    std::vector<double> scaleBuf_;
    std::vector<double> depthBuf_;
};

} // namespace b166
