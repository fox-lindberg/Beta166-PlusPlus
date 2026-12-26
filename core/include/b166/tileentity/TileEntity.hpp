// File: TileEntity.hpp
// Role: Beta 1.6.6 TileEntity base and all 7 registered types (Furnace, Chest,
//       RecordPlayer, Trap/Dispenser, Sign, MobSpawner, Music/Note).
#pragma once

#include "b166/nbt/NBT.hpp"
#include "b166/util/Types.hpp"

#include <array>
#include <string>

namespace b166 {

struct TileEntity {
    virtual ~TileEntity() = default;
    virtual const char* id() const noexcept = 0;

    i32 xCoord = 0;
    i32 yCoord = 0;
    i32 zCoord = 0;

    virtual nbt::NBTTagCompound writeToNBT() const;
    virtual void readFromNBT(const nbt::NBTTagCompound& tag);
};

struct TileEntitySign final : TileEntity {
    const char* id() const noexcept override { return "Sign"; }
    std::array<std::string, 4> signText{};
    nbt::NBTTagCompound writeToNBT() const override;
    void readFromNBT(const nbt::NBTTagCompound& tag) override;
};

struct TileEntityMobSpawner final : TileEntity {
    const char* id() const noexcept override { return "MobSpawner"; }
    std::string mobID = "Pig";
    i16 delay = 20;
    nbt::NBTTagCompound writeToNBT() const override;
    void readFromNBT(const nbt::NBTTagCompound& tag) override;
};

struct TileEntityNote final : TileEntity {
    const char* id() const noexcept override { return "Music"; }
    i8 note = 0;
    nbt::NBTTagCompound writeToNBT() const override;
    void readFromNBT(const nbt::NBTTagCompound& tag) override;
};

struct TileEntityRecordPlayer final : TileEntity {
    const char* id() const noexcept override { return "RecordPlayer"; }
    i32 record = 0;
    nbt::NBTTagCompound writeToNBT() const override;
    void readFromNBT(const nbt::NBTTagCompound& tag) override;
};

} // namespace b166
