// File: test_entities_inventory.cpp
// Role: Unit tests for Phase 4 DataWatcher, Entity NBT/EntityList, and TileEntities.
#include "b166/entity/DataWatcher.hpp"
#include "b166/entity/Entity.hpp"
#include "b166/inventory/InventoryPlayer.hpp"
#include "b166/item/Item.hpp"
#include "b166/tileentity/TileEntity.hpp"

#include <gtest/gtest.h>

using namespace b166;

TEST(DataWatcherTest, WireRoundTripAllTypes) {
    DataWatcher dw;
    dw.addObject(0, i8(1));
    dw.addObject(1, i16(300));
    dw.addObject(2, i32(42));
    dw.addObject(3, 1.5f);
    dw.addObject(4, std::string("Wolf"));
    dw.addObject(5, ItemStack(256 + 9, 3, 0));
    dw.addObject(6, ChunkCoordinates{1, 64, -2});

    DataOutput out;
    dw.writeObjects(out);

    DataInput in(out.buffer());
    DataWatcher decoded;
    decoded.readObjects(in);

    EXPECT_EQ(decoded.getWatchableObjectByte(0), 1);
    EXPECT_EQ(decoded.getWatchableObjectShort(1), 300);
    EXPECT_EQ(decoded.getWatchableObjectInt(2), 42);
    EXPECT_EQ(decoded.getWatchableObjectString(4), "Wolf");
    EXPECT_EQ(in.remaining(), 0U);
}

TEST(EntityTest, EntityListAndNBTRoundTrip) {
    EXPECT_EQ(Entity::getEntityIDByName("Creeper"), 50);
    EXPECT_EQ(Entity::getEntityIDByName("Wolf"), 95);
    EXPECT_EQ(Entity::getEntityIDByName("Giant"), 53);
    EXPECT_STREQ(Entity::getEntityNameByID(40), "Minecart");

    Entity e;
    e.setPosition(10.5, 64.0, -20.25);
    e.setRotation(90.0f, -15.0f);
    e.onGround = true;
    e.air = 280;

    auto tag = e.writeToNBT();
    Entity restored;
    restored.readFromNBT(tag);

    EXPECT_DOUBLE_EQ(restored.posX, 10.5);
    EXPECT_DOUBLE_EQ(restored.posY, 64.0);
    EXPECT_DOUBLE_EQ(restored.posZ, -20.25);
    EXPECT_FLOAT_EQ(restored.rotationYaw, 90.0f);
    EXPECT_FLOAT_EQ(restored.rotationPitch, -15.0f);
    EXPECT_TRUE(restored.onGround);
    EXPECT_EQ(restored.air, 280);
}

TEST(TileEntityTest, SignAndSpawnerRoundTrip) {
    TileEntitySign sign;
    sign.xCoord = 1; sign.yCoord = 65; sign.zCoord = 2;
    sign.signText = {"Rise and shine", "Mr. Freeman", "Beta 1.6.6", "C++20"};
    auto tag = sign.writeToNBT();

    TileEntitySign restored;
    restored.readFromNBT(tag);
    EXPECT_EQ(restored.xCoord, 1);
    EXPECT_EQ(restored.signText[0], "Rise and shine");
    EXPECT_EQ(restored.signText[3], "C++20");

    TileEntityMobSpawner spawner;
    spawner.mobID = "Skeleton";
    spawner.delay = 120;
    auto st = spawner.writeToNBT();
    TileEntityMobSpawner sr;
    sr.readFromNBT(st);
    EXPECT_EQ(sr.mobID, "Skeleton");
    EXPECT_EQ(sr.delay, 120);
}

TEST(InventoryPlayerTest, StackingAndArmorSlotNBTRoundTrip) {
    Item::init();
    InventoryPlayer inv;
    ItemStack iron(256 + 9, 40, 0);
    EXPECT_TRUE(inv.addItemStackToInventory(iron));
    EXPECT_EQ(iron.stackSize, 0);
    EXPECT_EQ(inv.mainInventory[0].stackSize, 40);

    ItemStack moreIron(256 + 9, 30, 0);
    EXPECT_TRUE(inv.addItemStackToInventory(moreIron));
    EXPECT_EQ(inv.mainInventory[0].stackSize, 64);
    EXPECT_EQ(inv.mainInventory[1].stackSize, 6);

    inv.armorInventory[3] = ItemStack(256 + 50, 1, 0); // helmet in slot 103
    auto nbtList = inv.writeToNBT();

    InventoryPlayer restored;
    restored.readFromNBT(nbtList);
    EXPECT_EQ(restored.mainInventory[0].stackSize, 64);
    EXPECT_EQ(restored.mainInventory[1].stackSize, 6);
    EXPECT_EQ(restored.armorInventory[3].itemID, 256 + 50);
}
