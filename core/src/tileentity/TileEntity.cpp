// File: TileEntity.cpp
// Role: NBT serialization for Beta 1.6.6 TileEntity base and concrete types.
#include "b166/tileentity/TileEntity.hpp"

namespace b166 {

nbt::NBTTagCompound TileEntity::writeToNBT() const {
    nbt::NBTTagCompound tag;
    tag.setString("id", id());
    tag.setInteger("x", xCoord);
    tag.setInteger("y", yCoord);
    tag.setInteger("z", zCoord);
    return tag;
}

void TileEntity::readFromNBT(const nbt::NBTTagCompound& tag) {
    xCoord = tag.getInteger("x");
    yCoord = tag.getInteger("y");
    zCoord = tag.getInteger("z");
}

nbt::NBTTagCompound TileEntitySign::writeToNBT() const {
    auto tag = TileEntity::writeToNBT();
    tag.setString("Text1", signText[0]);
    tag.setString("Text2", signText[1]);
    tag.setString("Text3", signText[2]);
    tag.setString("Text4", signText[3]);
    return tag;
}

void TileEntitySign::readFromNBT(const nbt::NBTTagCompound& tag) {
    TileEntity::readFromNBT(tag);
    signText[0] = tag.getString("Text1");
    signText[1] = tag.getString("Text2");
    signText[2] = tag.getString("Text3");
    signText[3] = tag.getString("Text4");
}

nbt::NBTTagCompound TileEntityMobSpawner::writeToNBT() const {
    auto tag = TileEntity::writeToNBT();
    tag.setString("EntityId", mobID);
    tag.setShort("Delay", delay);
    return tag;
}

void TileEntityMobSpawner::readFromNBT(const nbt::NBTTagCompound& tag) {
    TileEntity::readFromNBT(tag);
    mobID = tag.getString("EntityId");
    delay = tag.getShort("Delay");
}

nbt::NBTTagCompound TileEntityNote::writeToNBT() const {
    auto tag = TileEntity::writeToNBT();
    tag.setByte("note", note);
    return tag;
}

void TileEntityNote::readFromNBT(const nbt::NBTTagCompound& tag) {
    TileEntity::readFromNBT(tag);
    note = tag.getByte("note");
}

nbt::NBTTagCompound TileEntityRecordPlayer::writeToNBT() const {
    auto tag = TileEntity::writeToNBT();
    if (record > 0) tag.setInteger("Record", record);
    return tag;
}

void TileEntityRecordPlayer::readFromNBT(const nbt::NBTTagCompound& tag) {
    TileEntity::readFromNBT(tag);
    record = tag.getInteger("Record");
}

} // namespace b166
