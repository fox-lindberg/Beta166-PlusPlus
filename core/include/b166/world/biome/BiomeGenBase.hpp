// File: BiomeGenBase.hpp
// Role: All 13 Beta 1.6.6 biomes (including unused iceDesert and sky) and 64x64 lookup table.
#pragma once

#include "b166/util/Types.hpp"

#include <string>

namespace b166 {

struct BiomeGenBase {
    std::string biomeName;
    i32 color = 0;
    u8 topBlock = 2;    // Block::GRASS
    u8 fillerBlock = 3; // Block::DIRT
    i32 foliageColor = 5169201;
    bool enableSnow = false;
    bool enableRain = true;

    bool canSpawnLightningBolt() const noexcept { return enableSnow ? false : enableRain; }

    static void init();
    static const BiomeGenBase* getBiomeFromLookup(double temp, double humidity) noexcept;
    static const BiomeGenBase* getBiome(float temp, float humidity) noexcept;

    // All 13 Beta 1.6.6 static biomes.
    static BiomeGenBase rainforest;
    static BiomeGenBase swampland;
    static BiomeGenBase seasonalForest;
    static BiomeGenBase forest;
    static BiomeGenBase savanna;
    static BiomeGenBase shrubland;
    static BiomeGenBase taiga;
    static BiomeGenBase desert;
    static BiomeGenBase plains;
    static BiomeGenBase iceDesert; // Unused remnant in Beta 1.6.6
    static BiomeGenBase tundra;
    static BiomeGenBase hell;
    static BiomeGenBase sky;       // Unused Sky Dimension remnant
};

} // namespace b166
