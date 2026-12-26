// File: Item.cpp
// Role: Beta 1.6.6 Item static registry (IDs 0..102, records 2000..2001) and ItemStack NBT.
#include "b166/item/Item.hpp"

#include <vector>

namespace b166 {

const ToolMaterial ToolMaterial::WOOD{0, 59, 2.0f, 0};
const ToolMaterial ToolMaterial::STONE{1, 131, 4.0f, 1};
const ToolMaterial ToolMaterial::IRON{2, 250, 6.0f, 2};
const ToolMaterial ToolMaterial::EMERALD{3, 1561, 8.0f, 3};
const ToolMaterial ToolMaterial::GOLD{0, 32, 12.0f, 0};

std::array<const Item*, Item::kMaxItems> Item::itemsList{};

namespace {
bool gInitialized = false;
std::vector<Item> gStorage;

struct ItemBuilder {
    Item& it;
    ItemBuilder& icon(i32 x, i32 y) { it.iconIndex = x + y * 16; return *this; }
    ItemBuilder& name(const char* n) { it.itemName = std::string("item.") + n; return *this; }
    ItemBuilder& stack(i32 s) { it.maxStackSize = s; return *this; }
    ItemBuilder& dmg(i32 d) { it.maxDamage = d; return *this; }
    ItemBuilder& full3d() { it.bFull3D = true; return *this; }
    ItemBuilder& subtypes() { it.hasSubtypes = true; return *this; }
    ItemBuilder& container(i32 shiftedId) { it.containerItemId = shiftedId; return *this; }
};

ItemBuilder addItem(i32 rawId) {
    Item it;
    it.shiftedIndex = 256 + rawId;
    gStorage.push_back(std::move(it));
    Item& ref = gStorage.back();
    Item::itemsList[static_cast<std::size_t>(ref.shiftedIndex)] = &ref;
    return ItemBuilder{ref};
}
} // namespace

bool Item::isInitialized() noexcept {
    return gInitialized;
}

void Item::init() {
    if (gInitialized) return;
    gStorage.reserve(128);

    // Exact Beta 1.6.6 item table (raw IDs; shiftedIndex = 256 + rawId).
    addItem(0).icon(2, 5).name("shovelIron").stack(1).dmg(ToolMaterial::IRON.maxUses).full3d();
    addItem(1).icon(2, 6).name("pickaxeIron").stack(1).dmg(ToolMaterial::IRON.maxUses).full3d();
    addItem(2).icon(2, 7).name("hatchetIron").stack(1).dmg(ToolMaterial::IRON.maxUses).full3d();
    addItem(3).icon(5, 0).name("flintAndSteel").stack(1).dmg(64);
    addItem(4).icon(10, 0).name("apple").stack(1);
    addItem(5).icon(5, 1).name("bow").stack(1);
    addItem(6).icon(5, 2).name("arrow");
    addItem(7).icon(7, 0).name("coal").subtypes();
    addItem(8).icon(7, 3).name("emerald"); // Diamond internal name in Beta 1.6.6
    addItem(9).icon(7, 1).name("ingotIron");
    addItem(10).icon(7, 2).name("ingotGold");
    addItem(11).icon(2, 4).name("swordIron").stack(1).dmg(ToolMaterial::IRON.maxUses).full3d();
    addItem(12).icon(0, 4).name("swordWood").stack(1).dmg(ToolMaterial::WOOD.maxUses).full3d();
    addItem(13).icon(0, 5).name("shovelWood").stack(1).dmg(ToolMaterial::WOOD.maxUses).full3d();
    addItem(14).icon(0, 6).name("pickaxeWood").stack(1).dmg(ToolMaterial::WOOD.maxUses).full3d();
    addItem(15).icon(0, 7).name("hatchetWood").stack(1).dmg(ToolMaterial::WOOD.maxUses).full3d();
    addItem(16).icon(1, 4).name("swordStone").stack(1).dmg(ToolMaterial::STONE.maxUses).full3d();
    addItem(17).icon(1, 5).name("shovelStone").stack(1).dmg(ToolMaterial::STONE.maxUses).full3d();
    addItem(18).icon(1, 6).name("pickaxeStone").stack(1).dmg(ToolMaterial::STONE.maxUses).full3d();
    addItem(19).icon(1, 7).name("hatchetStone").stack(1).dmg(ToolMaterial::STONE.maxUses).full3d();
    addItem(20).icon(3, 4).name("swordDiamond").stack(1).dmg(ToolMaterial::EMERALD.maxUses).full3d();
    addItem(21).icon(3, 5).name("shovelDiamond").stack(1).dmg(ToolMaterial::EMERALD.maxUses).full3d();
    addItem(22).icon(3, 6).name("pickaxeDiamond").stack(1).dmg(ToolMaterial::EMERALD.maxUses).full3d();
    addItem(23).icon(3, 7).name("hatchetDiamond").stack(1).dmg(ToolMaterial::EMERALD.maxUses).full3d();
    addItem(24).icon(5, 3).name("stick").full3d();
    addItem(25).icon(7, 4).name("bowl");
    addItem(26).icon(8, 4).name("mushroomStew").stack(1);
    addItem(27).icon(4, 4).name("swordGold").stack(1).dmg(ToolMaterial::GOLD.maxUses).full3d();
    addItem(28).icon(4, 5).name("shovelGold").stack(1).dmg(ToolMaterial::GOLD.maxUses).full3d();
    addItem(29).icon(4, 6).name("pickaxeGold").stack(1).dmg(ToolMaterial::GOLD.maxUses).full3d();
    addItem(30).icon(4, 7).name("hatchetGold").stack(1).dmg(ToolMaterial::GOLD.maxUses).full3d();
    addItem(31).icon(8, 0).name("string");
    addItem(32).icon(8, 1).name("feather");
    addItem(33).icon(8, 2).name("sulphur");
    addItem(34).icon(0, 8).name("hoeWood").stack(1).dmg(ToolMaterial::WOOD.maxUses).full3d();
    addItem(35).icon(1, 8).name("hoeStone").stack(1).dmg(ToolMaterial::STONE.maxUses).full3d();
    addItem(36).icon(2, 8).name("hoeIron").stack(1).dmg(ToolMaterial::IRON.maxUses).full3d();
    addItem(37).icon(3, 8).name("hoeDiamond").stack(1).dmg(ToolMaterial::EMERALD.maxUses).full3d();
    addItem(38).icon(4, 8).name("hoeGold").stack(1).dmg(ToolMaterial::GOLD.maxUses).full3d();
    addItem(39).icon(9, 0).name("seeds");
    addItem(40).icon(9, 1).name("wheat");
    addItem(41).icon(9, 2).name("bread").stack(1);
    addItem(42).icon(0, 0).name("helmetCloth").stack(1).dmg(11 * 3);
    addItem(43).icon(0, 1).name("chestplateCloth").stack(1).dmg(16 * 3);
    addItem(44).icon(0, 2).name("leggingsCloth").stack(1).dmg(15 * 3);
    addItem(45).icon(0, 3).name("bootsCloth").stack(1).dmg(13 * 3);
    addItem(46).icon(1, 0).name("helmetChain").stack(1).dmg(11 * 6);
    addItem(47).icon(1, 1).name("chestplateChain").stack(1).dmg(16 * 6);
    addItem(48).icon(1, 2).name("leggingsChain").stack(1).dmg(15 * 6);
    addItem(49).icon(1, 3).name("bootsChain").stack(1).dmg(13 * 6);
    addItem(50).icon(2, 0).name("helmetIron").stack(1).dmg(11 * 12);
    addItem(51).icon(2, 1).name("chestplateIron").stack(1).dmg(16 * 12);
    addItem(52).icon(2, 2).name("leggingsIron").stack(1).dmg(15 * 12);
    addItem(53).icon(2, 3).name("bootsIron").stack(1).dmg(13 * 12);
    addItem(54).icon(3, 0).name("helmetDiamond").stack(1).dmg(11 * 24);
    addItem(55).icon(3, 1).name("chestplateDiamond").stack(1).dmg(16 * 24);
    addItem(56).icon(3, 2).name("leggingsDiamond").stack(1).dmg(15 * 24);
    addItem(57).icon(3, 3).name("bootsDiamond").stack(1).dmg(13 * 24);
    addItem(58).icon(4, 0).name("helmetGold").stack(1).dmg(11 * 6);
    addItem(59).icon(4, 1).name("chestplateGold").stack(1).dmg(16 * 6);
    addItem(60).icon(4, 2).name("leggingsGold").stack(1).dmg(15 * 6);
    addItem(61).icon(4, 3).name("bootsGold").stack(1).dmg(13 * 6);
    addItem(62).icon(6, 0).name("flint");
    addItem(63).icon(7, 5).name("porkchopRaw").stack(1);
    addItem(64).icon(8, 5).name("porkchopCooked").stack(1);
    addItem(65).icon(10, 1).name("painting");
    addItem(66).icon(11, 0).name("appleGold").stack(1);
    addItem(67).icon(10, 2).name("sign").stack(1);
    addItem(68).icon(11, 2).name("doorWood").stack(1);
    addItem(69).icon(10, 4).name("bucket").stack(1);
    addItem(70).icon(11, 4).name("bucketWater").stack(1).container(256 + 69);
    addItem(71).icon(12, 4).name("bucketLava").stack(1).container(256 + 69);
    addItem(72).icon(7, 8).name("minecart").stack(1);
    addItem(73).icon(8, 6).name("saddle").stack(1);
    addItem(74).icon(12, 2).name("doorIron").stack(1);
    addItem(75).icon(8, 3).name("redstone");
    addItem(76).icon(14, 0).name("snowball").stack(16);
    addItem(77).icon(8, 8).name("boat").stack(1);
    addItem(78).icon(7, 6).name("leather");
    addItem(79).icon(13, 4).name("milk").stack(1).container(256 + 69);
    addItem(80).icon(6, 1).name("brick");
    addItem(81).icon(9, 3).name("clay");
    addItem(82).icon(11, 1).name("reeds");
    addItem(83).icon(10, 3).name("paper");
    addItem(84).icon(11, 3).name("book");
    addItem(85).icon(14, 1).name("slimeball");
    addItem(86).icon(7, 9).name("minecartChest").stack(1);
    addItem(87).icon(7, 10).name("minecartFurnace").stack(1);
    addItem(88).icon(12, 0).name("egg").stack(16);
    addItem(89).icon(6, 3).name("compass");
    addItem(90).icon(5, 4).name("fishingRod").stack(1).dmg(64);
    addItem(91).icon(6, 4).name("clock");
    addItem(92).icon(9, 4).name("yellowDust");
    addItem(93).icon(9, 5).name("fishRaw").stack(1);
    addItem(94).icon(10, 5).name("fishCooked").stack(1);
    addItem(95).icon(14, 4).name("dyePowder").subtypes();
    addItem(96).icon(12, 1).name("bone").full3d();
    addItem(97).icon(13, 0).name("sugar").full3d();
    addItem(98).icon(13, 1).name("cake").stack(1);
    addItem(99).icon(13, 2).name("bed").stack(1);
    addItem(100).icon(6, 5).name("diode");
    addItem(101).icon(12, 5).name("cookie").stack(8);
    addItem(102).icon(12, 3).name("map").stack(1).subtypes();
    addItem(2000).icon(0, 15).name("record").stack(1);
    addItem(2001).icon(1, 15).name("record").stack(1);

    gInitialized = true;
}

nbt::NBTTagCompound ItemStack::writeToNBT() const {
    nbt::NBTTagCompound tag;
    tag.setShort("id", static_cast<i16>(itemID));
    tag.setByte("Count", static_cast<i8>(stackSize));
    tag.setShort("Damage", static_cast<i16>(itemDamage));
    return tag;
}

ItemStack ItemStack::readFromNBT(const nbt::NBTTagCompound& tag) {
    ItemStack s;
    s.itemID = tag.getShort("id");
    s.stackSize = tag.getByte("Count");
    s.itemDamage = tag.getShort("Damage");
    return s;
}

} // namespace b166
