// File: WorldGenFeatures.cpp
// Role: Faithful ports of Beta 1.6.6 WorldGenMinable and buggy WorldGenClay.
#include "b166/world/gen/WorldGenFeatures.hpp"
#include "b166/block/Block.hpp"
#include "b166/util/MathHelper.hpp"

namespace b166 {

namespace {
constexpr float kPiF = 3.14159265f;
} // namespace

bool WorldGenMinable::generate(BlockAccessor& world, JavaRandom& rand, i32 x, i32 y, i32 z) const {
    float angle = rand.nextFloat() * kPiF;
    double x0 = static_cast<double>(static_cast<float>(x + 8) + MathHelper::sin(angle) * static_cast<float>(numberOfBlocks_) / 8.0f);
    double x1 = static_cast<double>(static_cast<float>(x + 8) - MathHelper::sin(angle) * static_cast<float>(numberOfBlocks_) / 8.0f);
    double z0 = static_cast<double>(static_cast<float>(z + 8) + MathHelper::cos(angle) * static_cast<float>(numberOfBlocks_) / 8.0f);
    double z1 = static_cast<double>(static_cast<float>(z + 8) - MathHelper::cos(angle) * static_cast<float>(numberOfBlocks_) / 8.0f);
    double y0 = static_cast<double>(y + rand.nextInt(3) + 2);
    double y1 = static_cast<double>(y + rand.nextInt(3) + 2);

    for (i32 i = 0; i <= numberOfBlocks_; ++i) {
        double cx = x0 + (x1 - x0) * static_cast<double>(i) / static_cast<double>(numberOfBlocks_);
        double cy = y0 + (y1 - y0) * static_cast<double>(i) / static_cast<double>(numberOfBlocks_);
        double cz = z0 + (z1 - z0) * static_cast<double>(i) / static_cast<double>(numberOfBlocks_);
        double spread = rand.nextDouble() * static_cast<double>(numberOfBlocks_) / 16.0;
        double radXZ = static_cast<double>(MathHelper::sin(static_cast<float>(i) * kPiF / static_cast<float>(numberOfBlocks_)) + 1.0f) * spread + 1.0;
        double radY = radXZ;

        i32 minX = MathHelper::floor_double(cx - radXZ / 2.0);
        i32 minY = MathHelper::floor_double(cy - radY / 2.0);
        i32 minZ = MathHelper::floor_double(cz - radXZ / 2.0);
        i32 maxX = MathHelper::floor_double(cx + radXZ / 2.0);
        i32 maxY = MathHelper::floor_double(cy + radY / 2.0);
        i32 maxZ = MathHelper::floor_double(cz + radXZ / 2.0);

        for (i32 bx = minX; bx <= maxX; ++bx) {
            double dx = (static_cast<double>(bx) + 0.5 - cx) / (radXZ / 2.0);
            if (dx * dx >= 1.0) continue;
            for (i32 by = minY; by <= maxY; ++by) {
                double dy = (static_cast<double>(by) + 0.5 - cy) / (radY / 2.0);
                if (dx * dx + dy * dy >= 1.0) continue;
                for (i32 bz = minZ; bz <= maxZ; ++bz) {
                    double dz = (static_cast<double>(bz) + 0.5 - cz) / (radXZ / 2.0);
                    if (dx * dx + dy * dy + dz * dz < 1.0 && world.getBlockId(bx, by, bz) == Block::STONE) {
                        world.setBlock(bx, by, bz, minableBlockId_);
                    }
                }
            }
        }
    }
    return true;
}

bool WorldGenClay::generate(BlockAccessor& world, JavaRandom& rand, i32 x, i32 y, i32 z) const {
    i32 startId = world.getBlockId(x, y, z);
    if (startId != Block::WATER_MOVING && startId != Block::WATER_STILL) {
        return false;
    }

    float angle = rand.nextFloat() * kPiF;
    double x0 = static_cast<double>(static_cast<float>(x + 8) + MathHelper::sin(angle) * static_cast<float>(numberOfBlocks_) / 8.0f);
    double x1 = static_cast<double>(static_cast<float>(x + 8) - MathHelper::sin(angle) * static_cast<float>(numberOfBlocks_) / 8.0f);
    double z0 = static_cast<double>(static_cast<float>(z + 8) + MathHelper::cos(angle) * static_cast<float>(numberOfBlocks_) / 8.0f);
    double z1 = static_cast<double>(static_cast<float>(z + 8) - MathHelper::cos(angle) * static_cast<float>(numberOfBlocks_) / 8.0f);
    double y0 = static_cast<double>(y + rand.nextInt(3) + 2);
    double y1 = static_cast<double>(y + rand.nextInt(3) + 2);

    for (i32 i = 0; i <= numberOfBlocks_; ++i) {
        double cx = x0 + (x1 - x0) * static_cast<double>(i) / static_cast<double>(numberOfBlocks_);
        double cy = y0 + (y1 - y0) * static_cast<double>(i) / static_cast<double>(numberOfBlocks_);
        double cz = z0 + (z1 - z0) * static_cast<double>(i) / static_cast<double>(numberOfBlocks_);
        double spread = rand.nextDouble() * static_cast<double>(numberOfBlocks_) / 16.0;
        double radXZ = static_cast<double>(MathHelper::sin(static_cast<float>(i) * kPiF / static_cast<float>(numberOfBlocks_)) + 1.0f) * spread + 1.0;
        double radY = radXZ;

        i32 minX = MathHelper::floor_double(cx - radXZ / 2.0);
        i32 maxX = MathHelper::floor_double(cx + radXZ / 2.0);
        i32 minY = MathHelper::floor_double(cy - radY / 2.0);
        i32 maxY = MathHelper::floor_double(cy + radY / 2.0);
        // Authentic Beta 1.6.6 bug: Z bounds use cx instead of cz!
        i32 minZ = MathHelper::floor_double(cx - radXZ / 2.0);
        i32 maxZ = MathHelper::floor_double(cx + radXZ / 2.0);

        for (i32 bx = minX; bx <= maxX; ++bx) {
            for (i32 by = minY; by <= maxY; ++by) {
                for (i32 bz = minZ; bz <= maxZ; ++bz) {
                    double dx = (static_cast<double>(bx) + 0.5 - cx) / (radXZ / 2.0);
                    double dy = (static_cast<double>(by) + 0.5 - cy) / (radY / 2.0);
                    double dz = (static_cast<double>(bz) + 0.5 - cz) / (radXZ / 2.0);
                    if (dx * dx + dy * dy + dz * dz < 1.0 && world.getBlockId(bx, by, bz) == Block::SAND) {
                        world.setBlock(bx, by, bz, Block::BLOCK_CLAY);
                    }
                }
            }
        }
    }
    return true;
}

} // namespace b166
