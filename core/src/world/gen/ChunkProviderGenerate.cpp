// File: ChunkProviderGenerate.cpp
// Role: Exact port of Beta 1.6.6 Overworld density field, trilinear interpolation,
//       biome surface replacement, sandstone under sand, and bedrock floor.
#include "b166/world/gen/ChunkProviderGenerate.hpp"
#include "b166/block/Block.hpp"

namespace b166 {

ChunkProviderGenerate::ChunkProviderGenerate(i64 worldSeed, WorldChunkManager& chunkManager)
    : seed_(worldSeed)
    , chunkManager_(chunkManager)
    , rand_(worldSeed)
    , minLimitPerlin_(rand_, 16)
    , maxLimitPerlin_(rand_, 16)
    , mainPerlin_(rand_, 8)
    , sandGravelPerlin_(rand_, 4)
    , stoneDepthPerlin_(rand_, 4)
    , scaleNoise_(rand_, 10)
    , depthNoise_(rand_, 16)
    , mobSpawnerNoise_(rand_, 8) {
    Block::init();
    BiomeGenBase::init();
    (void)seed_;
}

Chunk ChunkProviderGenerate::provideChunk(i32 chunkX, i32 chunkZ) {
    i64 cSeed = wrapAdd64(wrapMul64(static_cast<i64>(chunkX), 341873128712LL),
                          wrapMul64(static_cast<i64>(chunkZ), 132897987541LL));
    rand_.setSeed(cSeed);

    std::vector<u8> blocks(Chunk::kBlockCount, 0);
    auto& biomes = chunkManager_.loadBlockGeneratorData(chunkX * 16, chunkZ * 16, 16, 16);
    generateTerrain(chunkX, chunkZ, blocks, chunkManager_.temperature);
    replaceBlocksForBiome(chunkX, chunkZ, blocks, biomes);

    Chunk chunk(std::move(blocks), chunkX, chunkZ);
    chunk.generateSkylightMap();
    return chunk;
}

std::vector<double>& ChunkProviderGenerate::initializeNoiseField(
    std::vector<double>& out,
    i32 xPos, i32 yPos, i32 zPos,
    i32 xSize, i32 ySize, i32 zSize) {
    out.resize(static_cast<std::size_t>(xSize * ySize * zSize));

    constexpr double kCoordScale = 684.412;
    constexpr double kHeightScale = 684.412;
    const auto& temps = chunkManager_.temperature;
    const auto& humids = chunkManager_.humidity;

    scaleNoise_.generateNoiseOctaves2D(scaleBuf_, xPos, zPos, xSize, zSize, 1.121, 1.121);
    depthNoise_.generateNoiseOctaves2D(depthBuf_, xPos, zPos, xSize, zSize, 200.0, 200.0);
    mainPerlin_.generateNoiseOctaves(mainNoiseBuf_,
        static_cast<double>(xPos), static_cast<double>(yPos), static_cast<double>(zPos),
        xSize, ySize, zSize,
        kCoordScale / 80.0, kHeightScale / 160.0, kCoordScale / 80.0);
    minLimitPerlin_.generateNoiseOctaves(minLimitBuf_,
        static_cast<double>(xPos), static_cast<double>(yPos), static_cast<double>(zPos),
        xSize, ySize, zSize,
        kCoordScale, kHeightScale, kCoordScale);
    maxLimitPerlin_.generateNoiseOctaves(maxLimitBuf_,
        static_cast<double>(xPos), static_cast<double>(yPos), static_cast<double>(zPos),
        xSize, ySize, zSize,
        kCoordScale, kHeightScale, kCoordScale);

    std::size_t idx3D = 0;
    std::size_t idx2D = 0;
    i32 stride = 16 / xSize;

    for (i32 ix = 0; ix < xSize; ++ix) {
        i32 sx = ix * stride + stride / 2;
        for (i32 iz = 0; iz < zSize; ++iz) {
            i32 sz = iz * stride + stride / 2;
            double temp = temps[static_cast<std::size_t>(sx * 16 + sz)];
            double humid = humids[static_cast<std::size_t>(sx * 16 + sz)] * temp;
            double biomeFactor = 1.0 - humid;
            biomeFactor *= biomeFactor;
            biomeFactor *= biomeFactor;
            biomeFactor = 1.0 - biomeFactor;

            double scale = (scaleBuf_[idx2D] + 256.0) / 512.0;
            scale *= biomeFactor;
            if (scale > 1.0) scale = 1.0;

            double depth = depthBuf_[idx2D] / 8000.0;
            if (depth < 0.0) depth = -depth * 0.3;
            depth = depth * 3.0 - 2.0;
            if (depth < 0.0) {
                depth /= 2.0;
                if (depth < -1.0) depth = -1.0;
                depth /= 1.4;
                depth /= 2.0;
                scale = 0.0;
            } else {
                if (depth > 1.0) depth = 1.0;
                depth /= 8.0;
            }

            if (scale < 0.0) scale = 0.0;
            scale += 0.5;
            depth = depth * static_cast<double>(ySize) / 16.0;
            double baseHeight = static_cast<double>(ySize) / 2.0 + depth * 4.0;
            ++idx2D;

            for (i32 iy = 0; iy < ySize; ++iy) {
                double yOffset = (static_cast<double>(iy) - baseHeight) * 12.0 / scale;
                if (yOffset < 0.0) yOffset *= 4.0;

                double minV = minLimitBuf_[idx3D] / 512.0;
                double maxV = maxLimitBuf_[idx3D] / 512.0;
                double selector = (mainNoiseBuf_[idx3D] / 10.0 + 1.0) / 2.0;

                double density = 0.0;
                if (selector < 0.0) density = minV;
                else if (selector > 1.0) density = maxV;
                else density = minV + (maxV - minV) * selector;

                density -= yOffset;
                if (iy > ySize - 4) {
                    double fadeTop = static_cast<double>(static_cast<float>(iy - (ySize - 4)) / 3.0f);
                    density = density * (1.0 - fadeTop) + (-10.0) * fadeTop;
                }
                out[idx3D++] = density;
            }
        }
    }
    return out;
}

void ChunkProviderGenerate::generateTerrain(i32 chunkX, i32 chunkZ, std::vector<u8>& blocks,
                                            const std::vector<double>& temps) {
    constexpr i32 kSubX = 4;
    constexpr i32 kSeaLevel = 64;
    constexpr i32 kSizeX = kSubX + 1;
    constexpr i32 kSizeY = 17;
    constexpr i32 kSizeZ = kSubX + 1;

    initializeNoiseField(noiseField_, chunkX * kSubX, 0, chunkZ * kSubX, kSizeX, kSizeY, kSizeZ);

    auto at = [&](i32 x, i32 z, i32 y) -> double {
        return noiseField_[static_cast<std::size_t>((x * kSizeZ + z) * kSizeY + y)];
    };

    for (i32 cx = 0; cx < kSubX; ++cx) {
        for (i32 cz = 0; cz < kSubX; ++cz) {
            for (i32 cy = 0; cy < 16; ++cy) {
                constexpr double kInv8 = 0.125;
                double d000 = at(cx,     cz,     cy);
                double d001 = at(cx,     cz + 1, cy);
                double d100 = at(cx + 1, cz,     cy);
                double d101 = at(cx + 1, cz + 1, cy);

                double step000 = (at(cx,     cz,     cy + 1) - d000) * kInv8;
                double step001 = (at(cx,     cz + 1, cy + 1) - d001) * kInv8;
                double step100 = (at(cx + 1, cz,     cy + 1) - d100) * kInv8;
                double step101 = (at(cx + 1, cz + 1, cy + 1) - d101) * kInv8;

                for (i32 ySub = 0; ySub < 8; ++ySub) {
                    i32 y = cy * 8 + ySub;
                    constexpr double kInv4 = 0.25;
                    double dx0 = d000;
                    double dx1 = d001;
                    double stepX0 = (d100 - d000) * kInv4;
                    double stepX1 = (d101 - d001) * kInv4;

                    for (i32 xSub = 0; xSub < 4; ++xSub) {
                        i32 x = cx * 4 + xSub;
                        std::size_t blockIdx = Chunk::index(x, y, cz * 4);
                        double dz = dx0;
                        double stepZ = (dx1 - dx0) * kInv4;

                        for (i32 zSub = 0; zSub < 4; ++zSub) {
                            i32 z = cz * 4 + zSub;
                            double temp = temps[static_cast<std::size_t>(x * 16 + z)];
                            u8 id = Block::AIR;
                            if (y < kSeaLevel) {
                                id = (temp < 0.5 && y >= kSeaLevel - 1) ? Block::ICE : Block::WATER_STILL;
                            }
                            if (dz > 0.0) {
                                id = Block::STONE;
                            }
                            blocks[blockIdx] = id;
                            blockIdx += 128;
                            dz += stepZ;
                        }
                        dx0 += stepX0;
                        dx1 += stepX1;
                    }
                    d000 += step000;
                    d001 += step001;
                    d100 += step100;
                    d101 += step101;
                }
            }
        }
    }
}

void ChunkProviderGenerate::replaceBlocksForBiome(i32 chunkX, i32 chunkZ, std::vector<u8>& blocks,
                                                  const std::vector<const BiomeGenBase*>& biomes) {
    constexpr i32 kSeaLevel = 64;
    constexpr double kScale = 1.0 / 32.0;

    sandGravelPerlin_.generateNoiseOctaves(sandNoise_,
        static_cast<double>(chunkX * 16), static_cast<double>(chunkZ * 16), 0.0,
        16, 16, 1, kScale, kScale, 1.0);
    sandGravelPerlin_.generateNoiseOctaves(gravelNoise_,
        static_cast<double>(chunkX * 16), 109.0134, static_cast<double>(chunkZ * 16),
        16, 1, 16, kScale, 1.0, kScale);
    stoneDepthPerlin_.generateNoiseOctaves(stoneNoise_,
        static_cast<double>(chunkX * 16), static_cast<double>(chunkZ * 16), 0.0,
        16, 16, 1, kScale * 2.0, kScale * 2.0, kScale * 2.0);

    for (i32 x = 0; x < 16; ++x) {
        for (i32 z = 0; z < 16; ++z) {
            const BiomeGenBase* biome = biomes[static_cast<std::size_t>(x + z * 16)];
            bool isSand = sandNoise_[static_cast<std::size_t>(x + z * 16)] + rand_.nextDouble() * 0.2 > 0.0;
            bool isGravel = gravelNoise_[static_cast<std::size_t>(x + z * 16)] + rand_.nextDouble() * 0.2 > 3.0;
            i32 depth = static_cast<i32>(stoneNoise_[static_cast<std::size_t>(x + z * 16)] / 3.0 + 3.0 + rand_.nextDouble() * 0.25);

            i32 remaining = -1;
            u8 top = biome->topBlock;
            u8 filler = biome->fillerBlock;

            for (i32 y = 127; y >= 0; --y) {
                std::size_t idx = static_cast<std::size_t>((z * 16 + x) * 128 + y);
                if (y <= rand_.nextInt(5)) {
                    blocks[idx] = Block::BEDROCK;
                } else {
                    u8 existing = blocks[idx];
                    if (existing == Block::AIR) {
                        remaining = -1;
                    } else if (existing == Block::STONE) {
                        if (remaining == -1) {
                            if (depth <= 0) {
                                top = Block::AIR;
                                filler = Block::STONE;
                            } else if (y >= kSeaLevel - 4 && y <= kSeaLevel + 1) {
                                top = biome->topBlock;
                                filler = biome->fillerBlock;
                                if (isGravel) {
                                    top = Block::AIR;
                                    filler = Block::GRAVEL;
                                }
                                if (isSand) {
                                    top = Block::SAND;
                                    filler = Block::SAND;
                                }
                            }
                            if (y < kSeaLevel && top == Block::AIR) {
                                top = Block::WATER_STILL;
                            }
                            remaining = depth;
                            blocks[idx] = (y >= kSeaLevel - 1) ? top : filler;
                        } else if (remaining > 0) {
                            --remaining;
                            blocks[idx] = filler;
                            if (remaining == 0 && filler == Block::SAND) {
                                remaining = rand_.nextInt(4);
                                filler = Block::SANDSTONE;
                            }
                        }
                    }
                }
            }
        }
    }
}

} // namespace b166
