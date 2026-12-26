// File: DataWatcher.hpp
// Role: Exact port of Beta 1.6.6 DataWatcher (entity metadata wire types 0..6).
#pragma once

#include "b166/item/Item.hpp"
#include "b166/util/DataStream.hpp"
#include "b166/util/Types.hpp"

#include <map>
#include <string>
#include <variant>

namespace b166 {

struct ChunkCoordinates {
    i32 x = 0;
    i32 y = 0;
    i32 z = 0;
};

using WatchableValue = std::variant<i8, i16, i32, float, std::string, ItemStack, ChunkCoordinates>;

class DataWatcher {
public:
    void addObject(i32 id, WatchableValue value);
    void updateObject(i32 id, WatchableValue value);

    i8 getWatchableObjectByte(i32 id) const;
    i16 getWatchableObjectShort(i32 id) const;
    i32 getWatchableObjectInt(i32 id) const;
    std::string getWatchableObjectString(i32 id) const;

    bool hasObjectChanged() const noexcept { return objectChanged_; }
    void clearDirty() noexcept { objectChanged_ = false; }

    // Exact Beta 1.6.6 DataWatcher wire encoding (terminated by 0x7F).
    void writeObjects(DataOutput& out) const;
    void readObjects(DataInput& in);

private:
    static i32 valueTypeId(const WatchableValue& v) noexcept;

    struct Entry {
        i32 dataValueId = 0;
        WatchableValue value;
        bool isWatching = false;
    };

    std::map<i32, Entry> watchedObjects_;
    bool objectChanged_ = false;
};

} // namespace b166
