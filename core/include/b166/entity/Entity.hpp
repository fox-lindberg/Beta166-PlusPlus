// File: Entity.hpp
// Role: Beta 1.6.6 Entity base state, EntityList ID registry, and NBT serialization.
#pragma once

#include "b166/entity/DataWatcher.hpp"
#include "b166/nbt/NBT.hpp"
#include "b166/util/AxisAlignedBB.hpp"
#include "b166/util/Types.hpp"

#include <string>

namespace b166 {

class Entity {
public:
    virtual ~Entity() = default;

    void setPosition(double x, double y, double z) noexcept;
    void setRotation(float yaw, float pitch) noexcept;
    void setSize(float w, float h) noexcept;

    virtual std::string getEntityString() const { return ""; }
    virtual void writeEntityToNBT(nbt::NBTTagCompound&) const {}
    virtual void readEntityFromNBT(const nbt::NBTTagCompound&) {}

    nbt::NBTTagCompound writeToNBT() const;
    void readFromNBT(const nbt::NBTTagCompound& tag);

    i32 entityId = 0;
    double posX = 0.0, posY = 0.0, posZ = 0.0;
    double motionX = 0.0, motionY = 0.0, motionZ = 0.0;
    float rotationYaw = 0.0f, rotationPitch = 0.0f;
    float width = 0.6f, height = 1.8f;
    float yOffset = 0.0f;
    float fallDistance = 0.0f;
    i32 fire = 0;
    i32 air = 300;
    bool onGround = false;
    bool isDead = false;
    AxisAlignedBB boundingBox;
    DataWatcher dataWatcher;

    // Exact Beta 1.6.6 EntityList ID mappings.
    static i32 getEntityIDByName(const std::string& name) noexcept;
    static const char* getEntityNameByID(i32 id) noexcept;
};

} // namespace b166
