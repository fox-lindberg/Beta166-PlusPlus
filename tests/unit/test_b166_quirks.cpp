// File: test_b166_quirks.cpp
// Role: Phase 8 regression suite verifying authentic Beta 1.6.6 quirks, remnants, and bugs.
#include "b166/block/Block.hpp"
#include "b166/item/Item.hpp"
#include "b166/nbt/NBT.hpp"
#include "b166/util/Vec3D.hpp"
#include "b166/world/biome/BiomeGenBase.hpp"
#include "b166/world/gen/WorldGenFeatures.hpp"

#include <gtest/gtest.h>
#include <map>
#include <tuple>

using namespace b166;

TEST(Beta166QuirksTest, BlockAndItemQuirks) {
    Block::init();
    Item::init();

    // 1. lavaMoving hardness is 0.0f while lavaStill is 100.0f.
    EXPECT_FLOAT_EQ(Block::get(Block::LAVA_MOVING)->blockHardness, 0.0f);
    EXPECT_FLOAT_EQ(Block::get(Block::LAVA_STILL)->blockHardness, 100.0f);

    // 2. No pistons in Beta 1.6.6 (IDs 29, 33, 34, 36 are null).
    for (i32 id : {29, 33, 34, 36}) {
        EXPECT_EQ(Block::get(id), nullptr);
    }

    // 3. April Fools lockedChest (95) remnant and Beta 1.6 trapdoor (96).
    ASSERT_NE(Block::get(Block::LOCKED_CHEST), nullptr);
    EXPECT_EQ(Block::lightValue[Block::LOCKED_CHEST], 15);
    EXPECT_TRUE(Block::tickOnLoad[Block::LOCKED_CHEST]);
    ASSERT_NE(Block::get(Block::TRAPDOOR), nullptr);

    // 4. Diamond internal name is "item.emerald".
    EXPECT_EQ(Item::get(256 + 8)->itemName, "item.emerald");

    // 5. Food stacks to 1, except cookies which stack to 8.
    EXPECT_EQ(Item::get(256 + 4)->maxStackSize, 1);   // apple
    EXPECT_EQ(Item::get(256 + 41)->maxStackSize, 1);  // bread
    EXPECT_EQ(Item::get(256 + 101)->maxStackSize, 8); // cookie
}

TEST(Beta166QuirksTest, MathAndNBTQuirks) {
    // 6. Vec3D.subtract(other) returns (other - this).
    Vec3D res = Vec3D(10.0, 0.0, 0.0).subtract(Vec3D(3.0, 0.0, 0.0));
    EXPECT_DOUBLE_EQ(res.xCoord, -7.0);

    // 7. Empty NBTTagList writes element type TAG_Byte (1), not TAG_End (0).
    nbt::NBTTagCompound root;
    root.setTagList("empty", nbt::NBTTagList{});
    auto decoded = nbt::CompressedStreamTools::readGzipped(nbt::CompressedStreamTools::writeGzipped(root));
    EXPECT_EQ(decoded.getTagList("empty").elementType(), nbt::TagType::Byte);
}

TEST(Beta166QuirksTest, UnusedBiomesAndClayDiagonalBug) {
    BiomeGenBase::init();
    // 8. Unused iceDesert and unfinished sky biomes exist.
    EXPECT_EQ(BiomeGenBase::iceDesert.biomeName, "Ice Desert");
    EXPECT_TRUE(BiomeGenBase::iceDesert.enableSnow);
    EXPECT_EQ(BiomeGenBase::sky.biomeName, "Sky");

    // 9. WorldGenClay Beta 1.6 bug: Z bounds mistakenly use X (cx), so clay never
    //    generates at far-off-diagonal Z coordinates (x=0, z=500).
    std::map<std::tuple<i32, i32, i32>, i32> placed;
    BlockAccessor acc;
    acc.getBlockId = [](i32 x, i32 y, i32 z) -> i32 {
        if (x == 0 && y == 60 && z == 500) return Block::WATER_STILL;
        return Block::SAND;
    };
    acc.setBlock = [&](i32 x, i32 y, i32 z, i32 id) {
        placed[{x, y, z}] = id;
    };

    JavaRandom rng(404LL);
    WorldGenClay clay(32);
    EXPECT_TRUE(clay.generate(acc, rng, 0, 60, 500));
    EXPECT_TRUE(placed.empty()) << "WorldGenClay should miss off-diagonal Z due to Beta 1.6 X-for-Z bug";
}
