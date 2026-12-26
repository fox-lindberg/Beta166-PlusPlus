// File: JavaRandom.cpp
// Role: Implementation of java.util.Random matching OpenJDK 8 bit-for-bit.
#include "b166/util/JavaRandom.hpp"

#include <atomic>
#include <chrono>
#include <cmath>
#include <stdexcept>

namespace b166 {

namespace {
// Matches java.util.Random.seedUniquifier() initial multiplier sequence.
std::atomic<u64> gSeedUniquifier{8682522807148012ULL};

u64 nextSeedUniquifier() noexcept {
    u64 current = gSeedUniquifier.load(std::memory_order_relaxed);
    while (true) {
        u64 next = current * 181783497276652981ULL;
        if (gSeedUniquifier.compare_exchange_weak(current, next, std::memory_order_relaxed)) {
            return next;
        }
    }
}
} // namespace

JavaRandom::JavaRandom() noexcept {
    auto now = std::chrono::steady_clock::now().time_since_epoch();
    u64 nanos = static_cast<u64>(std::chrono::duration_cast<std::chrono::nanoseconds>(now).count());
    setSeed(static_cast<i64>(nextSeedUniquifier() ^ nanos));
}

JavaRandom::JavaRandom(i64 seed) noexcept {
    setSeed(seed);
}

void JavaRandom::setSeed(i64 seed) noexcept {
    seed_ = (static_cast<u64>(seed) ^ kMultiplier) & kMask;
    haveNextNextGaussian_ = false;
}

i32 JavaRandom::next(int bits) noexcept {
    seed_ = (seed_ * kMultiplier + kAddend) & kMask;
    return static_cast<i32>(seed_ >> (48 - bits));
}

i32 JavaRandom::nextInt() noexcept {
    return next(32);
}

i32 JavaRandom::nextInt(i32 bound) noexcept {
    // Match Java's power-of-two fast path and rejection loop for unbiased distribution.
    if (bound <= 0) {
        return 0;
    }
    if ((bound & -bound) == bound) {
        i64 prod = static_cast<i64>(bound) * static_cast<i64>(next(31));
        return static_cast<i32>(prod >> 31);
    }

    i32 bits = 0;
    i32 val = 0;
    do {
        bits = next(31);
        val = bits % bound;
    } while (wrapAdd32(wrapSub32(bits, val), bound - 1) < 0);
    return val;
}

i64 JavaRandom::nextLong() noexcept {
    // Matches Java: ((long)(next(32)) << 32) + next(32) with sign-extended second term.
    i64 hi = static_cast<i64>(next(32)) << 32;
    i64 lo = static_cast<i64>(next(32));
    return wrapAdd64(hi, lo);
}

bool JavaRandom::nextBoolean() noexcept {
    return next(1) != 0;
}

float JavaRandom::nextFloat() noexcept {
    return static_cast<float>(next(24)) / static_cast<float>(1 << 24);
}

double JavaRandom::nextDouble() noexcept {
    i64 hi = static_cast<i64>(next(26)) << 27;
    i64 lo = static_cast<i64>(next(27));
    return static_cast<double>(hi + lo) * 0x1.0p-53;
}

double JavaRandom::nextGaussian() noexcept {
    // Marsaglia polar method with cached spare sample, matching java.util.Random.
    if (haveNextNextGaussian_) {
        haveNextNextGaussian_ = false;
        return nextNextGaussian_;
    }

    double v1 = 0.0;
    double v2 = 0.0;
    double s = 0.0;
    do {
        v1 = 2.0 * nextDouble() - 1.0;
        v2 = 2.0 * nextDouble() - 1.0;
        s = v1 * v1 + v2 * v2;
    } while (s >= 1.0 || s == 0.0);

    double multiplier = std::sqrt(-2.0 * std::log(s) / s);
    nextNextGaussian_ = v2 * multiplier;
    haveNextNextGaussian_ = true;
    return v1 * multiplier;
}

} // namespace b166
