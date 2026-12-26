// File: WorldChunkManager.cpp
// Role: Exact port of Beta 1.6.6 WorldChunkManager climate math.
#include "b166/world/biome/WorldChunkManager.hpp"
#include "b166/util/JavaRandom.hpp"

namespace b166 {

namespace {
NoiseGeneratorOctaves2 makeOctaves2(i64 seed, i32 octaves) {
    JavaRandom r(seed);
    return NoiseGeneratorOctaves2(r, octaves);
}
} // namespace

WorldChunkManager::WorldChunkManager(i64 worldSeed)
    : tempNoise_(makeOctaves2(wrapMul64(worldSeed, 9871LL), 4))
    , humidNoise_(makeOctaves2(wrapMul64(worldSeed, 39811LL), 4))
    , variationNoise_(makeOctaves2(wrapMul64(worldSeed, 543321LL), 2)) {
    BiomeGenBase::init();
}

const BiomeGenBase* WorldChunkManager::getBiomeGenAt(i32 x, i32 z) {
    return loadBlockGeneratorData(x, z, 1, 1)[0];
}

std::vector<const BiomeGenBase*>& WorldChunkManager::loadBlockGeneratorData(
    i32 x, i32 z, i32 width, i32 depth) {
    std::size_t total = static_cast<std::size_t>(width) * static_cast<std::size_t>(depth);
    biomes.resize(total);

    // Note: matches Beta 1.6.6 quirk passing (width, width) to noise generators.
    tempNoise_.generateNoise(temperature, static_cast<double>(x), static_cast<double>(z),
                             width, width, static_cast<double>(0.025f), static_cast<double>(0.025f), 0.25);
    humidNoise_.generateNoise(humidity, static_cast<double>(x), static_cast<double>(z),
                              width, width, static_cast<double>(0.05f), static_cast<double>(0.05f), 1.0 / 3.0);
    variationNoise_.generateNoise(variation, static_cast<double>(x), static_cast<double>(z),
                                  width, width, 0.25, 0.25, 0.5882352941176471);

    std::size_t idx = 0;
    for (i32 ix = 0; ix < width; ++ix) {
        for (i32 iz = 0; iz < depth; ++iz) {
            double v = variation[idx] * 1.1 + 0.5;
            double wt = 0.01;
            double t = (temperature[idx] * 0.15 + 0.7) * (1.0 - wt) + v * wt;
            double wh = 0.002;
            double h = (humidity[idx] * 0.15 + 0.5) * (1.0 - wh) + v * wh;
            t = 1.0 - (1.0 - t) * (1.0 - t);

            if (t < 0.0) t = 0.0;
            if (h < 0.0) h = 0.0;
            if (t > 1.0) t = 1.0;
            if (h > 1.0) h = 1.0;

            temperature[idx] = t;
            humidity[idx] = h;
            biomes[idx] = BiomeGenBase::getBiomeFromLookup(t, h);
            ++idx;
        }
    }
    return biomes;
}

} // namespace b166
