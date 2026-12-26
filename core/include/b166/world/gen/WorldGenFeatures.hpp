// File: WorldGenFeatures.hpp
// Role: Beta 1.6.6 worldgen decorators (WorldGenMinable and WorldGenClay with
//       the authentic Beta 1.6 X-for-Z diagonal clay bug preserved verbatim).
#pragma once

#include "b166/util/JavaRandom.hpp"
#include "b166/util/Types.hpp"

#include <functional>

namespace b166 {

struct BlockAccessor {
    std::function<i32(i32, i32, i32)> getBlockId;
    std::function<void(i32, i32, i32, i32)> setBlock;
};

class WorldGenMinable {
public:
    WorldGenMinable(i32 blockId, i32 count) noexcept
        : minableBlockId_(blockId), numberOfBlocks_(count) {}

    bool generate(BlockAccessor& world, JavaRandom& rand, i32 x, i32 y, i32 z) const;

private:
    i32 minableBlockId_ = 0;
    i32 numberOfBlocks_ = 0;
};

class WorldGenClay {
public:
    explicit WorldGenClay(i32 count) noexcept : numberOfBlocks_(count) {}

    // Preserves Beta 1.6.6 WorldGenClay.java lines 36-37: Z loop bounds mistakenly use X (var20).
    bool generate(BlockAccessor& world, JavaRandom& rand, i32 x, i32 y, i32 z) const;

private:
    i32 numberOfBlocks_ = 0;
};

} // namespace b166
