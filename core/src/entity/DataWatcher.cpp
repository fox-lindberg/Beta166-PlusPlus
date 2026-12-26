// File: DataWatcher.cpp
// Role: Exact Beta 1.6.6 DataWatcher serialization matching DataWatcher.java.
#include "b166/entity/DataWatcher.hpp"

#include <stdexcept>

namespace b166 {

i32 DataWatcher::valueTypeId(const WatchableValue& v) noexcept {
    return static_cast<i32>(v.index());
}

void DataWatcher::addObject(i32 id, WatchableValue value) {
    if (id < 0 || id > 31) {
        throw std::invalid_argument("DataWatcher id must be in [0, 31]");
    }
    watchedObjects_[id] = Entry{id, std::move(value), false};
}

void DataWatcher::updateObject(i32 id, WatchableValue value) {
    auto it = watchedObjects_.find(id);
    if (it == watchedObjects_.end()) {
        addObject(id, std::move(value));
        objectChanged_ = true;
        return;
    }
    it->second.value = std::move(value);
    it->second.isWatching = true;
    objectChanged_ = true;
}

i8 DataWatcher::getWatchableObjectByte(i32 id) const {
    return std::get<i8>(watchedObjects_.at(id).value);
}

i16 DataWatcher::getWatchableObjectShort(i32 id) const {
    return std::get<i16>(watchedObjects_.at(id).value);
}

i32 DataWatcher::getWatchableObjectInt(i32 id) const {
    return std::get<i32>(watchedObjects_.at(id).value);
}

std::string DataWatcher::getWatchableObjectString(i32 id) const {
    return std::get<std::string>(watchedObjects_.at(id).value);
}

void DataWatcher::writeObjects(DataOutput& out) const {
    for (const auto& [id, entry] : watchedObjects_) {
        i32 type = valueTypeId(entry.value);
        i32 header = ((type << 5) | (id & 0x1F)) & 0xFF;
        out.writeByte(static_cast<i8>(header));
        switch (type) {
            case 0: out.writeByte(std::get<i8>(entry.value)); break;
            case 1: out.writeShort(std::get<i16>(entry.value)); break;
            case 2: out.writeInt(std::get<i32>(entry.value)); break;
            case 3: out.writeFloat(std::get<float>(entry.value)); break;
            case 4: out.writePacketString(std::get<std::string>(entry.value)); break;
            case 5: {
                const auto& st = std::get<ItemStack>(entry.value);
                out.writeShort(static_cast<i16>(st.itemID));
                out.writeByte(static_cast<i8>(st.stackSize));
                out.writeShort(static_cast<i16>(st.itemDamage));
                break;
            }
            case 6: {
                const auto& c = std::get<ChunkCoordinates>(entry.value);
                out.writeInt(c.x);
                out.writeInt(c.y);
                out.writeInt(c.z);
                break;
            }
        }
    }
    out.writeByte(127); // 0x7F terminator
}

void DataWatcher::readObjects(DataInput& in) {
    while (true) {
        i8 header = in.readByte();
        if (header == 127) {
            return;
        }
        i32 type = (static_cast<u8>(header) & 0xE0) >> 5;
        i32 id = header & 0x1F;
        switch (type) {
            case 0: addObject(id, in.readByte()); break;
            case 1: addObject(id, in.readShort()); break;
            case 2: addObject(id, in.readInt()); break;
            case 3: addObject(id, in.readFloat()); break;
            case 4: addObject(id, in.readPacketString(64)); break;
            case 5: {
                i16 itemId = in.readShort();
                i8 count = in.readByte();
                i16 dmg = in.readShort();
                addObject(id, ItemStack(itemId, count, dmg));
                break;
            }
            case 6: {
                i32 x = in.readInt();
                i32 y = in.readInt();
                i32 z = in.readInt();
                addObject(id, ChunkCoordinates{x, y, z});
                break;
            }
            default:
                throw std::runtime_error("Unknown DataWatcher type");
        }
    }
}

} // namespace b166
