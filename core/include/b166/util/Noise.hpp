// File: Noise.hpp
// Role: Exact ports of Beta 1.6.6 Perlin, Octave Perlin, Simplex 2D, and Octave Simplex noise.
#pragma once

#include "b166/util/JavaRandom.hpp"
#include "b166/util/Types.hpp"

#include <array>
#include <vector>

namespace b166 {

class NoiseGeneratorPerlin {
public:
    NoiseGeneratorPerlin();
    explicit NoiseGeneratorPerlin(JavaRandom& rand);

    double generateNoise(double x, double y, double z) const noexcept;
    double generateNoise2D(double x, double y) const noexcept;

    void populateNoiseArray(std::vector<double>& out,
                            double xOffset, double yOffset, double zOffset,
                            i32 xSize, i32 ySize, i32 zSize,
                            double xScale, double yScale, double zScale,
                            double noiseScale) const noexcept;

    double xCoord = 0.0;
    double yCoord = 0.0;
    double zCoord = 0.0;

private:
    static double lerp(double t, double a, double b) noexcept { return a + t * (b - a); }
    static double grad2D(i32 hash, double x, double z) noexcept;
    static double grad(i32 hash, double x, double y, double z) noexcept;

    std::array<i32, 512> permutations_{};
};

class NoiseGeneratorOctaves {
public:
    NoiseGeneratorOctaves(JavaRandom& rand, i32 octaves);

    double sample2D(double x, double z) const noexcept;

    std::vector<double>& generateNoiseOctaves(std::vector<double>& out,
                                              double xOffset, double yOffset, double zOffset,
                                              i32 xSize, i32 ySize, i32 zSize,
                                              double xScale, double yScale, double zScale) const;

    // Matches Java NoiseGeneratorOctaves.func_4109_a (yOffset fixed at 10.0, ySize = 1).
    std::vector<double>& generateNoiseOctaves2D(std::vector<double>& out,
                                                i32 xOffset, i32 zOffset,
                                                i32 xSize, i32 zSize,
                                                double xScale, double zScale) const;

private:
    std::vector<NoiseGeneratorPerlin> generators_;
    i32 octaves_ = 0;
};

class NoiseGenerator2 {
public:
    NoiseGenerator2();
    explicit NoiseGenerator2(JavaRandom& rand);

    void addNoise(std::vector<double>& out,
                  double xOffset, double zOffset,
                  i32 xSize, i32 zSize,
                  double xScale, double zScale,
                  double amplitude) const noexcept;

    double xCoord = 0.0;
    double yCoord = 0.0;
    double zCoord = 0.0;

private:
    static i32 wrap(double v) noexcept { return v > 0.0 ? static_cast<i32>(v) : static_cast<i32>(v) - 1; }
    static double dot(const i32* g, double x, double y) noexcept {
        return static_cast<double>(g[0]) * x + static_cast<double>(g[1]) * y;
    }

    std::array<i32, 512> permutations_{};
};

class NoiseGeneratorOctaves2 {
public:
    NoiseGeneratorOctaves2(JavaRandom& rand, i32 octaves);

    std::vector<double>& generateNoise(std::vector<double>& out,
                                       double xOffset, double zOffset,
                                       i32 xSize, i32 zSize,
                                       double xScale, double zScale,
                                       double freqFactor) const;

    std::vector<double>& generateNoise(std::vector<double>& out,
                                       double xOffset, double zOffset,
                                       i32 xSize, i32 zSize,
                                       double xScale, double zScale,
                                       double freqFactor, double ampFactor) const;

private:
    std::vector<NoiseGenerator2> generators_;
    i32 octaves_ = 0;
};

} // namespace b166
