// File: Entity.cpp
// Role: Entity base NBT I/O and exact Beta 1.6.6 EntityList string<->ID table.
#include "b166/entity/Entity.hpp"

#include <array>

namespace b166 {

namespace {
struct EntityEntry {
    const char* name;
    i32 id;
};

// Exact Beta 1.6.6 EntityList.java mappings (24 registered types).
constexpr std::array<EntityEntry, 24> kEntityTable = {{
    {"Arrow", 10}, {"Snowball", 11}, {"Item", 1}, {"Painting", 9},
    {"Mob", 48}, {"Monster", 49}, {"Creeper", 50}, {"Skeleton", 51},
    {"Spider", 52}, {"Giant", 53}, {"Zombie", 54}, {"Slime", 55},
    {"Ghast", 56}, {"PigZombie", 57}, {"Pig", 90}, {"Sheep", 91},
    {"Cow", 92}, {"Chicken", 93}, {"Squid", 94}, {"Wolf", 95},
    {"PrimedTnt", 20}, {"FallingSand", 21}, {"Minecart", 40}, {"Boat", 41},
}};

nbt::NBTTagList makeDoubleList(double a, double b, double c) {
    nbt::NBTTagList list;
    list.setTag(std::make_unique<nbt::NBTTagDouble>(a));
    list.setTag(std::make_unique<nbt::NBTTagDouble>(b));
    list.setTag(std::make_unique<nbt::NBTTagDouble>(c));
    return list;
}

nbt::NBTTagList makeFloatList(float a, float b) {
    nbt::NBTTagList list;
    list.setTag(std::make_unique<nbt::NBTTagFloat>(a));
    list.setTag(std::make_unique<nbt::NBTTagFloat>(b));
    return list;
}
} // namespace

void Entity::setSize(float w, float h) noexcept {
    width = w;
    height = h;
    setPosition(posX, posY, posZ);
}

void Entity::setPosition(double x, double y, double z) noexcept {
    posX = x;
    posY = y;
    posZ = z;
    double halfW = static_cast<double>(width) / 2.0;
    boundingBox.setBounds(x - halfW, y - yOffset, z - halfW,
                          x + halfW, y - yOffset + static_cast<double>(height), z + halfW);
}

void Entity::setRotation(float yaw, float pitch) noexcept {
    rotationYaw = yaw;
    rotationPitch = pitch;
}

nbt::NBTTagCompound Entity::writeToNBT() const {
    nbt::NBTTagCompound tag;
    std::string id = getEntityString();
    if (!id.empty()) {
        tag.setString("id", id);
    }
    tag.setTagList("Pos", makeDoubleList(posX, posY, posZ));
    tag.setTagList("Motion", makeDoubleList(motionX, motionY, motionZ));
    tag.setTagList("Rotation", makeFloatList(rotationYaw, rotationPitch));
    tag.setFloat("FallDistance", fallDistance);
    tag.setShort("Fire", static_cast<i16>(fire));
    tag.setShort("Air", static_cast<i16>(air));
    tag.setBoolean("OnGround", onGround);
    writeEntityToNBT(tag);
    return tag;
}

void Entity::readFromNBT(const nbt::NBTTagCompound& tag) {
    auto pos = tag.getTagList("Pos");
    auto mot = tag.getTagList("Motion");
    auto rot = tag.getTagList("Rotation");

    if (pos.tagCount() >= 3) {
        posX = dynamic_cast<const nbt::NBTTagDouble*>(pos.tagAt(0))->doubleValue;
        posY = dynamic_cast<const nbt::NBTTagDouble*>(pos.tagAt(1))->doubleValue;
        posZ = dynamic_cast<const nbt::NBTTagDouble*>(pos.tagAt(2))->doubleValue;
    }
    if (mot.tagCount() >= 3) {
        motionX = dynamic_cast<const nbt::NBTTagDouble*>(mot.tagAt(0))->doubleValue;
        motionY = dynamic_cast<const nbt::NBTTagDouble*>(mot.tagAt(1))->doubleValue;
        motionZ = dynamic_cast<const nbt::NBTTagDouble*>(mot.tagAt(2))->doubleValue;
    }
    if (rot.tagCount() >= 2) {
        rotationYaw = dynamic_cast<const nbt::NBTTagFloat*>(rot.tagAt(0))->floatValue;
        rotationPitch = dynamic_cast<const nbt::NBTTagFloat*>(rot.tagAt(1))->floatValue;
    }
    fallDistance = tag.getFloat("FallDistance");
    fire = tag.getShort("Fire");
    air = tag.getShort("Air");
    onGround = tag.getBoolean("OnGround");
    setPosition(posX, posY, posZ);
    readEntityFromNBT(tag);
}

i32 Entity::getEntityIDByName(const std::string& name) noexcept {
    for (const auto& e : kEntityTable) {
        if (name == e.name) return e.id;
    }
    return 0;
}

const char* Entity::getEntityNameByID(i32 id) noexcept {
    for (const auto& e : kEntityTable) {
        if (e.id == id) return e.name;
    }
    return nullptr;
}

} // namespace b166
