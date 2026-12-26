// File: WorldChunkManager.hpp
// Role: Beta 1.6.6 climate noise generator (temperature, humidity, variation) & biome lookup.
#pragma once

#include "b166/util/Noise.hpp"
#include "b166/util/Types.hpp"
#include "b166/world/biome/BiomeGenBase.hpp"

#include <vector>

namespace b166 {

class WorldChunkManager {
public:
    explicit WorldChunkManager(i64 worldSeed);

    const BiomeGenBase* getBiomeGenAt(i32 x, i32 z);
    std::vector<const BiomeGenBase*>& loadBlockGeneratorData(i32 x, i32 z, i32 width, i32 depth);

    std::vector<double> temperature;
    std::vector<double> humidity;
    std::vector<double> variation;
    std::vector<const BiomeGenBase*> biomes;

private:
    NoiseGeneratorOctaves2 tempNoise_;
    NoiseGeneratorOctaves2 humidNoise_;
    NoiseGeneratorOctaves2 variationNoise_;
};

} // namespace b166
