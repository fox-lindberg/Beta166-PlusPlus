// File: test_registries.cpp
// Role: Unit tests for Phase 2 Materials, Blocks (0..96), Items, and FurnaceRecipes.
#include "b166/block/Block.hpp"
#include "b166/item/Item.hpp"
#include "b166/recipe/FurnaceRecipes.hpp"

#include <gtest/gtest.h>

using namespace b166;

TEST(BlockRegistryTest, Beta166KeyBlocksAndQuirks) {
    Block::init();
    ASSERT_NE(Block::get(Block::STONE), nullptr);
    EXPECT_FLOAT_EQ(Block::get(Block::STONE)->blockHardness, 1.5f);
    EXPECT_FLOAT_EQ(Block::get(Block::BEDROCK)->blockHardness, -1.0f);
    EXPECT_FLOAT_EQ(Block::get(Block::OBSIDIAN)->blockResistance, 6000.0f);

    // Beta 1.6.6 quirk: lavaMoving hardness is 0.0f while lavaStill is 100.0f.
    EXPECT_FLOAT_EQ(Block::get(Block::LAVA_MOVING)->blockHardness, 0.0f);
    EXPECT_FLOAT_EQ(Block::get(Block::LAVA_STILL)->blockHardness, 100.0f);

    // No pistons in Beta 1.6.6.
    EXPECT_EQ(Block::get(29), nullptr);
    EXPECT_EQ(Block::get(33), nullptr);
    EXPECT_EQ(Block::get(34), nullptr);
    EXPECT_EQ(Block::get(36), nullptr);

    // April Fools lockedChest (95) and newly added trapdoor (96).
    ASSERT_NE(Block::get(Block::LOCKED_CHEST), nullptr);
    EXPECT_EQ(Block::lightValue[Block::LOCKED_CHEST], 15);
    EXPECT_TRUE(Block::tickOnLoad[Block::LOCKED_CHEST]);
    ASSERT_NE(Block::get(Block::TRAPDOOR), nullptr);
    EXPECT_FALSE(Block::opaqueCubeLookup[Block::TRAPDOOR]);
}

TEST(ItemRegistryTest, ShiftedIndicesAndQuirks) {
    Item::init();
    // Diamond internal name is "item.emerald" in Beta 1.6.6.
    ASSERT_NE(Item::get(256 + 8), nullptr);
    EXPECT_EQ(Item::get(256 + 8)->itemName, "item.emerald");

    // Records 13 and cat.
    ASSERT_NE(Item::get(2256), nullptr);
    ASSERT_NE(Item::get(2257), nullptr);
    EXPECT_EQ(Item::get(2256)->maxStackSize, 1);

    // Beta 1.6.6 food stacks to 1 (except cookies which stack to 8).
    EXPECT_EQ(Item::get(256 + 64)->maxStackSize, 1);
    EXPECT_EQ(Item::get(256 + 101)->maxStackSize, 8);

    // ItemStack NBT round-trip.
    ItemStack stack(256 + 95, 16, 4);
    auto tag = stack.writeToNBT();
    ItemStack restored = ItemStack::readFromNBT(tag);
    EXPECT_EQ(restored.itemID, 256 + 95);
    EXPECT_EQ(restored.stackSize, 16);
    EXPECT_EQ(restored.itemDamage, 4);
}

TEST(FurnaceRecipesTest, AllTenBeta166Recipes) {
    Block::init();
    Item::init();
    const auto& fr = FurnaceRecipes::smelting();
    EXPECT_EQ(fr.list().size(), 10U);
    auto res = fr.getSmeltingResult(Block::LOG);
    ASSERT_TRUE(res.has_value());
    EXPECT_EQ(res->itemID, 256 + 7);
    EXPECT_EQ(res->itemDamage, 1); // charcoal
}
