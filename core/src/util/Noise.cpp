// File: Noise.cpp
// Role: Faithful implementation of Beta 1.6.6 Perlin and Simplex noise generators,
//       preserving exact permutation wrapping, ySize==1 quirk, and wrap() semantics.
#include "b166/util/Noise.hpp"

#include <algorithm>
#include <cmath>

namespace b166 {

namespace {
constexpr i32 kSimplexGrad3[12][3] = {
    { 1,  1,  0}, {-1,  1,  0}, { 1, -1,  0}, {-1, -1,  0},
    { 1,  0,  1}, {-1,  0,  1}, { 1,  0, -1}, {-1,  0, -1},
    { 0,  1,  1}, { 0, -1,  1}, { 0,  1, -1}, { 0, -1, -1}
};

const double kF2 = 0.5 * (std::sqrt(3.0) - 1.0);
const double kG2 = (3.0 - std::sqrt(3.0)) / 6.0;

inline double fade(double t) noexcept {
    return t * t * t * (t * (t * 6.0 - 15.0) + 10.0);
}
} // namespace

// --- NoiseGeneratorPerlin ---

NoiseGeneratorPerlin::NoiseGeneratorPerlin() {
    JavaRandom rand;
    *this = NoiseGeneratorPerlin(rand);
}

NoiseGeneratorPerlin::NoiseGeneratorPerlin(JavaRandom& rand) {
    xCoord = rand.nextDouble() * 256.0;
    yCoord = rand.nextDouble() * 256.0;
    zCoord = rand.nextDouble() * 256.0;

    for (i32 i = 0; i < 256; ++i) {
        permutations_[i] = i;
    }
    for (i32 i = 0; i < 256; ++i) {
        i32 j = rand.nextInt(256 - i) + i;
        std::swap(permutations_[i], permutations_[j]);
        permutations_[i + 256] = permutations_[i];
    }
}

double NoiseGeneratorPerlin::grad2D(i32 hash, double x, double z) noexcept {
    // Matches Java NoiseGeneratorPerlin.func_4110_a verbatim.
    i32 h = hash & 15;
    double u = static_cast<double>(1 - ((h & 8) >> 3)) * x;
    double v = h < 4 ? 0.0 : (h != 12 && h != 14 ? z : x);
    return ((h & 1) == 0 ? u : -u) + ((h & 2) == 0 ? v : -v);
}

double NoiseGeneratorPerlin::grad(i32 hash, double x, double y, double z) noexcept {
    i32 h = hash & 15;
    double u = h < 8 ? x : y;
    double v = h < 4 ? y : (h != 12 && h != 14 ? z : x);
    return ((h & 1) == 0 ? u : -u) + ((h & 2) == 0 ? v : -v);
}

double NoiseGeneratorPerlin::generateNoise(double x, double y, double z) const noexcept {
    double px = x + xCoord;
    double py = y + yCoord;
    double pz = z + zCoord;
    i32 ix = static_cast<i32>(px);
    i32 iy = static_cast<i32>(py);
    i32 iz = static_cast<i32>(pz);
    if (px < static_cast<double>(ix)) --ix;
    if (py < static_cast<double>(iy)) --iy;
    if (pz < static_cast<double>(iz)) --iz;

    i32 X = ix & 255;
    i32 Y = iy & 255;
    i32 Z = iz & 255;
    px -= static_cast<double>(ix);
    py -= static_cast<double>(iy);
    pz -= static_cast<double>(iz);

    double u = fade(px);
    double v = fade(py);
    double w = fade(pz);

    i32 A  = permutations_[X] + Y;
    i32 AA = permutations_[A] + Z;
    i32 AB = permutations_[A + 1] + Z;
    i32 B  = permutations_[X + 1] + Y;
    i32 BA = permutations_[B] + Z;
    i32 BB = permutations_[B + 1] + Z;

    return lerp(w,
        lerp(v,
            lerp(u, grad(permutations_[AA],     px, py, pz),
                    grad(permutations_[BA],     px - 1.0, py, pz)),
            lerp(u, grad(permutations_[AB],     px, py - 1.0, pz),
                    grad(permutations_[BB],     px - 1.0, py - 1.0, pz))),
        lerp(v,
            lerp(u, grad(permutations_[AA + 1], px, py, pz - 1.0),
                    grad(permutations_[BA + 1], px - 1.0, py, pz - 1.0)),
            lerp(u, grad(permutations_[AB + 1], px, py - 1.0, pz - 1.0),
                    grad(permutations_[BB + 1], px - 1.0, py - 1.0, pz - 1.0))));
}

double NoiseGeneratorPerlin::generateNoise2D(double x, double y) const noexcept {
    return generateNoise(x, y, 0.0);
}

void NoiseGeneratorPerlin::populateNoiseArray(std::vector<double>& out,
                                              double xOffset, double yOffset, double zOffset,
                                              i32 xSize, i32 ySize, i32 zSize,
                                              double xScale, double yScale, double zScale,
                                              double noiseScale) const noexcept {
    double invScale = 1.0 / noiseScale;

    if (ySize == 1) {
        // Classic Beta 1.6.6 2D fast path: first corner uses grad2D, others use 3D grad with y=0.
        std::size_t idx = 0;
        for (i32 ix = 0; ix < xSize; ++ix) {
            double x = (xOffset + static_cast<double>(ix)) * xScale + xCoord;
            i32 xFloor = static_cast<i32>(x);
            if (x < static_cast<double>(xFloor)) --xFloor;
            i32 X = xFloor & 255;
            x -= static_cast<double>(xFloor);
            double u = fade(x);

            for (i32 iz = 0; iz < zSize; ++iz) {
                double z = (zOffset + static_cast<double>(iz)) * zScale + zCoord;
                i32 zFloor = static_cast<i32>(z);
                if (z < static_cast<double>(zFloor)) --zFloor;
                i32 Z = zFloor & 255;
                z -= static_cast<double>(zFloor);
                double w = fade(z);

                i32 A  = permutations_[X];
                i32 AA = permutations_[A] + Z;
                i32 B  = permutations_[X + 1];
                i32 BA = permutations_[B] + Z;

                double x1 = lerp(u, grad2D(permutations_[AA], x, z),
                                    grad(permutations_[BA], x - 1.0, 0.0, z));
                double x2 = lerp(u, grad(permutations_[AA + 1], x, 0.0, z - 1.0),
                                    grad(permutations_[BA + 1], x - 1.0, 0.0, z - 1.0));
                out[idx++] += lerp(w, x1, x2) * invScale;
            }
        }
        return;
    }

    // 3D path with cached Y-slice gradients.
    std::size_t idx = 0;
    i32 lastY = -1;
    double x1 = 0.0;
    double x2 = 0.0;
    double x3 = 0.0;
    double x4 = 0.0;

    for (i32 ix = 0; ix < xSize; ++ix) {
        double x = (xOffset + static_cast<double>(ix)) * xScale + xCoord;
        i32 xFloor = static_cast<i32>(x);
        if (x < static_cast<double>(xFloor)) --xFloor;
        i32 X = xFloor & 255;
        x -= static_cast<double>(xFloor);
        double u = fade(x);

        for (i32 iz = 0; iz < zSize; ++iz) {
            double z = (zOffset + static_cast<double>(iz)) * zScale + zCoord;
            i32 zFloor = static_cast<i32>(z);
            if (z < static_cast<double>(zFloor)) --zFloor;
            i32 Z = zFloor & 255;
            z -= static_cast<double>(zFloor);
            double w = fade(z);

            for (i32 iy = 0; iy < ySize; ++iy) {
                double y = (yOffset + static_cast<double>(iy)) * yScale + yCoord;
                i32 yFloor = static_cast<i32>(y);
                if (y < static_cast<double>(yFloor)) --yFloor;
                i32 Y = yFloor & 255;
                y -= static_cast<double>(yFloor);
                double v = fade(y);

                if (iy == 0 || Y != lastY) {
                    lastY = Y;
                    i32 A  = permutations_[X] + Y;
                    i32 AA = permutations_[A] + Z;
                    i32 AB = permutations_[A + 1] + Z;
                    i32 B  = permutations_[X + 1] + Y;
                    i32 BA = permutations_[B] + Z;
                    i32 BB = permutations_[B + 1] + Z;
                    x1 = lerp(u, grad(permutations_[AA],     x, y, z),
                                 grad(permutations_[BA],     x - 1.0, y, z));
                    x2 = lerp(u, grad(permutations_[AB],     x, y - 1.0, z),
                                 grad(permutations_[BB],     x - 1.0, y - 1.0, z));
                    x3 = lerp(u, grad(permutations_[AA + 1], x, y, z - 1.0),
                                 grad(permutations_[BA + 1], x - 1.0, y, z - 1.0));
                    x4 = lerp(u, grad(permutations_[AB + 1], x, y - 1.0, z - 1.0),
                                 grad(permutations_[BB + 1], x - 1.0, y - 1.0, z - 1.0));
                }

                double y1 = lerp(v, x1, x2);
                double y2 = lerp(v, x3, x4);
                out[idx++] += lerp(w, y1, y2) * invScale;
            }
        }
    }
}

// --- NoiseGeneratorOctaves ---

NoiseGeneratorOctaves::NoiseGeneratorOctaves(JavaRandom& rand, i32 octaves)
    : octaves_(octaves) {
    generators_.reserve(static_cast<std::size_t>(octaves));
    for (i32 i = 0; i < octaves; ++i) {
        generators_.emplace_back(rand);
    }
}

double NoiseGeneratorOctaves::sample2D(double x, double z) const noexcept {
    double total = 0.0;
    double freq = 1.0;
    for (i32 i = 0; i < octaves_; ++i) {
        total += generators_[i].generateNoise2D(x * freq, z * freq) / freq;
        freq /= 2.0;
    }
    return total;
}

std::vector<double>& NoiseGeneratorOctaves::generateNoiseOctaves(
    std::vector<double>& out,
    double xOffset, double yOffset, double zOffset,
    i32 xSize, i32 ySize, i32 zSize,
    double xScale, double yScale, double zScale) const {
    std::size_t total = static_cast<std::size_t>(xSize) * static_cast<std::size_t>(ySize) * static_cast<std::size_t>(zSize);
    out.assign(total, 0.0);

    double freq = 1.0;
    for (i32 i = 0; i < octaves_; ++i) {
        generators_[i].populateNoiseArray(out, xOffset, yOffset, zOffset,
                                          xSize, ySize, zSize,
                                          xScale * freq, yScale * freq, zScale * freq, freq);
        freq /= 2.0;
    }
    return out;
}

std::vector<double>& NoiseGeneratorOctaves::generateNoiseOctaves2D(
    std::vector<double>& out,
    i32 xOffset, i32 zOffset,
    i32 xSize, i32 zSize,
    double xScale, double zScale) const {
    return generateNoiseOctaves(out, static_cast<double>(xOffset), 10.0, static_cast<double>(zOffset),
                                xSize, 1, zSize, xScale, 1.0, zScale);
}

// --- NoiseGenerator2 (Simplex 2D) ---

NoiseGenerator2::NoiseGenerator2() {
    JavaRandom rand;
    *this = NoiseGenerator2(rand);
}

NoiseGenerator2::NoiseGenerator2(JavaRandom& rand) {
    xCoord = rand.nextDouble() * 256.0;
    yCoord = rand.nextDouble() * 256.0;
    zCoord = rand.nextDouble() * 256.0;

    for (i32 i = 0; i < 256; ++i) {
        permutations_[i] = i;
    }
    for (i32 i = 0; i < 256; ++i) {
        i32 j = rand.nextInt(256 - i) + i;
        std::swap(permutations_[i], permutations_[j]);
        permutations_[i + 256] = permutations_[i];
    }
}

void NoiseGenerator2::addNoise(std::vector<double>& out,
                               double xOffset, double zOffset,
                               i32 xSize, i32 zSize,
                               double xScale, double zScale,
                               double amplitude) const noexcept {
    std::size_t idx = 0;
    for (i32 ix = 0; ix < xSize; ++ix) {
        double xin = (xOffset + static_cast<double>(ix)) * xScale + xCoord;
        for (i32 iz = 0; iz < zSize; ++iz) {
            double yin = (zOffset + static_cast<double>(iz)) * zScale + yCoord;
            double s = (xin + yin) * kF2;
            i32 i = wrap(xin + s);
            i32 j = wrap(yin + s);
            double t = static_cast<double>(i + j) * kG2;
            double x0 = xin - (static_cast<double>(i) - t);
            double y0 = yin - (static_cast<double>(j) - t);

            i32 i1 = x0 > y0 ? 1 : 0;
            i32 j1 = x0 > y0 ? 0 : 1;

            double x1 = x0 - static_cast<double>(i1) + kG2;
            double y1 = y0 - static_cast<double>(j1) + kG2;
            double x2 = x0 - 1.0 + 2.0 * kG2;
            double y2 = y0 - 1.0 + 2.0 * kG2;

            i32 ii = i & 255;
            i32 jj = j & 255;
            i32 gi0 = permutations_[ii + permutations_[jj]] % 12;
            i32 gi1 = permutations_[ii + i1 + permutations_[jj + j1]] % 12;
            i32 gi2 = permutations_[ii + 1 + permutations_[jj + 1]] % 12;

            double n0 = 0.0;
            double t0 = 0.5 - x0 * x0 - y0 * y0;
            if (t0 >= 0.0) {
                t0 *= t0;
                n0 = t0 * t0 * dot(kSimplexGrad3[gi0], x0, y0);
            }

            double n1 = 0.0;
            double t1 = 0.5 - x1 * x1 - y1 * y1;
            if (t1 >= 0.0) {
                t1 *= t1;
                n1 = t1 * t1 * dot(kSimplexGrad3[gi1], x1, y1);
            }

            double n2 = 0.0;
            double t2 = 0.5 - x2 * x2 - y2 * y2;
            if (t2 >= 0.0) {
                t2 *= t2;
                n2 = t2 * t2 * dot(kSimplexGrad3[gi2], x2, y2);
            }

            out[idx++] += 70.0 * (n0 + n1 + n2) * amplitude;
        }
    }
}

// --- NoiseGeneratorOctaves2 ---

NoiseGeneratorOctaves2::NoiseGeneratorOctaves2(JavaRandom& rand, i32 octaves)
    : octaves_(octaves) {
    generators_.reserve(static_cast<std::size_t>(octaves));
    for (i32 i = 0; i < octaves; ++i) {
        generators_.emplace_back(rand);
    }
}

std::vector<double>& NoiseGeneratorOctaves2::generateNoise(
    std::vector<double>& out,
    double xOffset, double zOffset,
    i32 xSize, i32 zSize,
    double xScale, double zScale,
    double freqFactor) const {
    return generateNoise(out, xOffset, zOffset, xSize, zSize, xScale, zScale, freqFactor, 0.5);
}

std::vector<double>& NoiseGeneratorOctaves2::generateNoise(
    std::vector<double>& out,
    double xOffset, double zOffset,
    i32 xSize, i32 zSize,
    double xScale, double zScale,
    double freqFactor, double ampFactor) const {
    xScale /= 1.5;
    zScale /= 1.5;
    std::size_t needed = static_cast<std::size_t>(xSize) * static_cast<std::size_t>(zSize);
    out.assign(needed, 0.0);

    double ampDiv = 1.0;
    double freq = 1.0;
    for (i32 i = 0; i < octaves_; ++i) {
        generators_[i].addNoise(out, xOffset, zOffset, xSize, zSize,
                                xScale * freq, zScale * freq, 0.55 / ampDiv);
        freq *= freqFactor;
        ampDiv *= ampFactor;
    }
    return out;
}

} // namespace b166
