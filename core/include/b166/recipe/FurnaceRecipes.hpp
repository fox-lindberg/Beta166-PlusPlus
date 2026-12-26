// File: FurnaceRecipes.hpp
// Role: Exact port of Beta 1.6.6 FurnaceRecipes (10 smelting recipes).
#pragma once

#include "b166/item/Item.hpp"
#include "b166/util/Types.hpp"

#include <optional>
#include <unordered_map>

namespace b166 {

class FurnaceRecipes {
public:
    static const FurnaceRecipes& smelting();

    std::optional<ItemStack> getSmeltingResult(i32 itemId) const;
    const std::unordered_map<i32, ItemStack>& list() const noexcept { return smeltingList_; }

private:
    FurnaceRecipes();
    void addSmelting(i32 inputId, ItemStack output);

    std::unordered_map<i32, ItemStack> smeltingList_;
};

} // namespace b166
