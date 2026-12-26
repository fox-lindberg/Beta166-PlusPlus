// File: Item.hpp
// Role: Beta 1.6.6 Item registry (itemsList[32000], shiftedIndex = 256 + id),
//       EnumToolMaterial, and ItemStack value type with NBT round-trip.
#pragma once

#include "b166/nbt/NBT.hpp"
#include "b166/util/Types.hpp"

#include <array>
#include <string>

namespace b166 {

struct ToolMaterial {
    i32 harvestLevel = 0;
    i32 maxUses = 0;
    float efficiencyOnProperMaterial = 1.0f;
    i32 damageVsEntity = 0;

    static const ToolMaterial WOOD;
    static const ToolMaterial STONE;
    static const ToolMaterial IRON;
    static const ToolMaterial EMERALD; // Diamond in Beta 1.6.6
    static const ToolMaterial GOLD;
};

class Item {
public:
    static constexpr i32 kMaxItems = 32000;
    static std::array<const Item*, kMaxItems> itemsList;

    static void init();
    static bool isInitialized() noexcept;
    static const Item* get(i32 shiftedId) noexcept {
        return (shiftedId >= 0 && shiftedId < kMaxItems)
            ? itemsList[static_cast<std::size_t>(shiftedId)]
            : nullptr;
    }

    i32 shiftedIndex = 0;
    i32 maxStackSize = 64;
    i32 maxDamage = 0;
    i32 iconIndex = 0;
    bool bFull3D = false;
    bool hasSubtypes = false;
    i32 containerItemId = -1;
    std::string itemName;
};

struct ItemStack {
    i32 itemID = 0;
    i32 stackSize = 0;
    i32 itemDamage = 0;

    ItemStack() = default;
    ItemStack(i32 id, i32 count = 1, i32 damage = 0) noexcept
        : itemID(id), stackSize(count), itemDamage(damage) {}

    bool isEmpty() const noexcept { return itemID <= 0 || stackSize <= 0; }
    const Item* getItem() const noexcept { return Item::get(itemID); }
    i32 getMaxStackSize() const noexcept {
        const Item* it = getItem();
        return it ? it->maxStackSize : 64;
    }

    nbt::NBTTagCompound writeToNBT() const;
    static ItemStack readFromNBT(const nbt::NBTTagCompound& tag);
};

} // namespace b166
