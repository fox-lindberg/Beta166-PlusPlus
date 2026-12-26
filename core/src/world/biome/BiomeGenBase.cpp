// File: BiomeGenBase.cpp
// Role: Exact Beta 1.6.6 biome definitions and 64x64 climate lookup table.
#include "b166/world/biome/BiomeGenBase.hpp"
#include "b166/block/Block.hpp"

#include <array>

namespace b166 {

BiomeGenBase BiomeGenBase::rainforest;
BiomeGenBase BiomeGenBase::swampland;
BiomeGenBase BiomeGenBase::seasonalForest;
BiomeGenBase BiomeGenBase::forest;
BiomeGenBase BiomeGenBase::savanna;
BiomeGenBase BiomeGenBase::shrubland;
BiomeGenBase BiomeGenBase::taiga;
BiomeGenBase BiomeGenBase::desert;
BiomeGenBase BiomeGenBase::plains;
BiomeGenBase BiomeGenBase::iceDesert;
BiomeGenBase BiomeGenBase::tundra;
BiomeGenBase BiomeGenBase::hell;
BiomeGenBase BiomeGenBase::sky;

namespace {
std::array<const BiomeGenBase*, 4096> gBiomeLookup{};
bool gInitialized = false;
} // namespace

const BiomeGenBase* BiomeGenBase::getBiome(float temp, float humidity) noexcept {
    // Exact Beta 1.6.6 climate decision tree (BiomeGenBase.getBiome).
    humidity *= temp;
    if (temp < 0.1f) return &tundra;
    if (humidity < 0.2f) {
        if (temp < 0.5f) return &tundra;
        if (temp < 0.95f) return &savanna;
        return &desert;
    }
    if (humidity > 0.5f && temp < 0.7f) return &swampland;
    if (temp < 0.5f) return &taiga;
    if (temp < 0.97f) return humidity < 0.35f ? &shrubland : &forest;
    if (humidity < 0.45f) return &plains;
    if (humidity < 0.9f) return &seasonalForest;
    return &rainforest;
}

void BiomeGenBase::init() {
    if (gInitialized) return;
    Block::init();

    rainforest     = {"Rainforest",      588342,   Block::GRASS, Block::DIRT, 2094168,  false, true};
    swampland      = {"Swampland",       522674,   Block::GRASS, Block::DIRT, 9154376,  false, true};
    seasonalForest = {"Seasonal Forest", 10215459, Block::GRASS, Block::DIRT, 5169201,  false, true};
    forest         = {"Forest",          353825,   Block::GRASS, Block::DIRT, 5159473,  false, true};
    savanna        = {"Savanna",         14278691, Block::GRASS, Block::DIRT, 5169201,  false, true};
    shrubland      = {"Shrubland",       10595616, Block::GRASS, Block::DIRT, 5169201,  false, true};
    taiga          = {"Taiga",           3060051,  Block::GRASS, Block::DIRT, 8107825,  true,  true};
    desert         = {"Desert",          16421912, Block::SAND,  Block::SAND, 5169201,  false, false};
    plains         = {"Plains",          16767248, Block::GRASS, Block::DIRT, 5169201,  false, true};
    iceDesert      = {"Ice Desert",      16772499, Block::SAND,  Block::SAND, 12899129, true,  false};
    tundra         = {"Tundra",          5762041,  Block::GRASS, Block::DIRT, 12899129, true,  true};
    hell           = {"Hell",            16711680, Block::GRASS, Block::DIRT, 5169201,  false, false};
    sky            = {"Sky",             8421631,  Block::GRASS, Block::DIRT, 5169201,  false, false};

    for (i32 t = 0; t < 64; ++t) {
        for (i32 h = 0; h < 64; ++h) {
            gBiomeLookup[static_cast<std::size_t>(t + h * 64)] =
                getBiome(static_cast<float>(t) / 63.0f, static_cast<float>(h) / 63.0f);
        }
    }
    gInitialized = true;
}

const BiomeGenBase* BiomeGenBase::getBiomeFromLookup(double temp, double humidity) noexcept {
    i32 t = static_cast<i32>(temp * 63.0);
    i32 h = static_cast<i32>(humidity * 63.0);
    if (t < 0) t = 0;
    if (t > 63) t = 63;
    if (h < 0) h = 0;
    if (h > 63) h = 63;
    return gBiomeLookup[static_cast<std::size_t>(t + h * 64)];
}

} // namespace b166
