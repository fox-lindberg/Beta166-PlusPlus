// File: FurnaceRecipes.cpp
// Role: All 10 exact Beta 1.6.6 smelting recipes.
#include "b166/recipe/FurnaceRecipes.hpp"
#include "b166/block/Block.hpp"

namespace b166 {

const FurnaceRecipes& FurnaceRecipes::smelting() {
    static const FurnaceRecipes instance;
    return instance;
}

FurnaceRecipes::FurnaceRecipes() {
    addSmelting(Block::ORE_IRON,    ItemStack(256 + 9));      // iron ingot
    addSmelting(Block::ORE_GOLD,    ItemStack(256 + 10));     // gold ingot
    addSmelting(Block::ORE_DIAMOND, ItemStack(256 + 8));      // diamond
    addSmelting(Block::SAND,        ItemStack(Block::GLASS)); // glass
    addSmelting(256 + 63,           ItemStack(256 + 64));     // raw -> cooked porkchop
    addSmelting(256 + 93,           ItemStack(256 + 94));     // raw -> cooked fish
    addSmelting(Block::COBBLESTONE, ItemStack(Block::STONE)); // stone
    addSmelting(256 + 81,           ItemStack(256 + 80));     // clay -> brick
    addSmelting(Block::CACTUS,      ItemStack(256 + 95, 1, 2)); // cactus green dye
    addSmelting(Block::LOG,         ItemStack(256 + 7, 1, 1));  // charcoal
}

void FurnaceRecipes::addSmelting(i32 inputId, ItemStack output) {
    smeltingList_[inputId] = output;
}

std::optional<ItemStack> FurnaceRecipes::getSmeltingResult(i32 itemId) const {
    auto it = smeltingList_.find(itemId);
    if (it == smeltingList_.end()) return std::nullopt;
    return it->second;
}

} // namespace b166
