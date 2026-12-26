// File: JavaRandom.hpp
// Role: Exact bit-compatible implementation of java.util.Random (48-bit LCG).
#pragma once

#include "b166/util/Types.hpp"

namespace b166 {

class JavaRandom {
public:
    JavaRandom() noexcept;
    explicit JavaRandom(i64 seed) noexcept;

    void setSeed(i64 seed) noexcept;

    i32 nextInt() noexcept;
    i32 nextInt(i32 bound) noexcept;
    i64 nextLong() noexcept;
    bool nextBoolean() noexcept;
    float nextFloat() noexcept;
    double nextDouble() noexcept;
    double nextGaussian() noexcept;

    i64 rawSeed() const noexcept { return seed_; }

private:
    static constexpr u64 kMultiplier = 0x5DEECE66DULL;
    static constexpr u64 kAddend     = 0xBULL;
    static constexpr u64 kMask       = (1ULL << 48) - 1ULL;

    i32 next(int bits) noexcept;

    u64 seed_ = 0;
    double nextNextGaussian_ = 0.0;
    bool haveNextNextGaussian_ = false;
};

} // namespace b166
