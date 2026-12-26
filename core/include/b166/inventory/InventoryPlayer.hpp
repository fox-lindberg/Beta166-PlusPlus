// File: InventoryPlayer.hpp
// Role: Beta 1.6.6 player inventory (36 main slots + 4 armor slots, NBT round-trip,
//       exact Beta slot numbering: 0..35 main, 100..103 armor).
#pragma once

#include "b166/item/Item.hpp"
#include "b166/nbt/NBT.hpp"
#include "b166/util/Types.hpp"

#include <array>

namespace b166 {

class InventoryPlayer {
public:
    static constexpr std::size_t kMainSlots  = 36;
    static constexpr std::size_t kArmorSlots = 4;

    std::array<ItemStack, kMainSlots> mainInventory{};
    std::array<ItemStack, kArmorSlots> armorInventory{};
    i32 currentItem = 0; // Active hotbar slot [0..8]

    ItemStack getCurrentItem() const noexcept {
        return (currentItem >= 0 && currentItem < 9) ? mainInventory[static_cast<std::size_t>(currentItem)] : ItemStack{};
    }

    bool addItemStackToInventory(ItemStack& stack);
    void clear();

    // Beta 1.6.6 player Inventory NBTTagList serialization.
    nbt::NBTTagList writeToNBT() const;
    void readFromNBT(const nbt::NBTTagList& list);

private:
    i32 getFirstEmptyStack() const noexcept;
    i32 storeItemStack(const ItemStack& stack) const noexcept;
};

} // namespace b166
