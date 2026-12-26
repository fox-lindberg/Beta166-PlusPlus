// File: InventoryPlayer.cpp
// Role: Implementation of Beta 1.6.6 player inventory stacking and NBT I/O.
#include "b166/inventory/InventoryPlayer.hpp"

namespace b166 {

void InventoryPlayer::clear() {
    mainInventory.fill(ItemStack{});
    armorInventory.fill(ItemStack{});
}

i32 InventoryPlayer::getFirstEmptyStack() const noexcept {
    for (std::size_t i = 0; i < kMainSlots; ++i) {
        if (mainInventory[i].isEmpty()) return static_cast<i32>(i);
    }
    return -1;
}

i32 InventoryPlayer::storeItemStack(const ItemStack& stack) const noexcept {
    for (std::size_t i = 0; i < kMainSlots; ++i) {
        const auto& slot = mainInventory[i];
        if (!slot.isEmpty() &&
            slot.itemID == stack.itemID &&
            slot.itemDamage == stack.itemDamage &&
            slot.stackSize < slot.getMaxStackSize()) {
            return static_cast<i32>(i);
        }
    }
    return -1;
}

bool InventoryPlayer::addItemStackToInventory(ItemStack& stack) {
    if (stack.isEmpty()) return false;

    while (stack.stackSize > 0) {
        i32 slotIdx = storeItemStack(stack);
        if (slotIdx < 0) slotIdx = getFirstEmptyStack();
        if (slotIdx < 0) return false;

        auto& dst = mainInventory[static_cast<std::size_t>(slotIdx)];
        if (dst.isEmpty()) {
            dst = ItemStack(stack.itemID, 0, stack.itemDamage);
        }
        i32 space = dst.getMaxStackSize() - dst.stackSize;
        i32 toMove = stack.stackSize < space ? stack.stackSize : space;
        if (toMove <= 0) return false;
        dst.stackSize += toMove;
        stack.stackSize -= toMove;
    }
    return true;
}

nbt::NBTTagList InventoryPlayer::writeToNBT() const {
    nbt::NBTTagList list;
    for (std::size_t i = 0; i < kMainSlots; ++i) {
        if (!mainInventory[i].isEmpty()) {
            auto tag = mainInventory[i].writeToNBT();
            tag.setByte("Slot", static_cast<i8>(i));
            list.setTag(std::make_unique<nbt::NBTTagCompound>(tag));
        }
    }
    for (std::size_t i = 0; i < kArmorSlots; ++i) {
        if (!armorInventory[i].isEmpty()) {
            auto tag = armorInventory[i].writeToNBT();
            tag.setByte("Slot", static_cast<i8>(100 + i));
            list.setTag(std::make_unique<nbt::NBTTagCompound>(tag));
        }
    }
    return list;
}

void InventoryPlayer::readFromNBT(const nbt::NBTTagList& list) {
    clear();
    for (std::size_t i = 0; i < list.tagCount(); ++i) {
        const auto* tag = dynamic_cast<const nbt::NBTTagCompound*>(list.tagAt(i));
        if (!tag) continue;
        i32 slot = static_cast<u8>(tag->getByte("Slot"));
        ItemStack stack = ItemStack::readFromNBT(*tag);
        if (stack.isEmpty()) continue;
        if (slot >= 0 && slot < static_cast<i32>(kMainSlots)) {
            mainInventory[static_cast<std::size_t>(slot)] = stack;
        } else if (slot >= 100 && slot < static_cast<i32>(100 + kArmorSlots)) {
            armorInventory[static_cast<std::size_t>(slot - 100)] = stack;
        }
    }
}

} // namespace b166
