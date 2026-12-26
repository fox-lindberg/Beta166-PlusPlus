// File: NibbleArray.hpp
// Role: Exact port of Beta 1.6.6 NibbleArray (X-Z-Y 4-bit packed chunk light/metadata).
#pragma once

#include "b166/util/Types.hpp"

#include <vector>

namespace b166 {

class NibbleArray {
public:
    explicit NibbleArray(std::size_t elementCount) : data(elementCount >> 1, 0) {}
    explicit NibbleArray(std::vector<u8> raw) : data(std::move(raw)) {}

    i32 getNibble(i32 x, i32 y, i32 z) const noexcept {
        i32 index = (x << 11) | (z << 7) | y;
        i32 byteIdx = index >> 1;
        return (index & 1) == 0
            ? (data[static_cast<std::size_t>(byteIdx)] & 0x0F)
            : ((data[static_cast<std::size_t>(byteIdx)] >> 4) & 0x0F);
    }

    void setNibble(i32 x, i32 y, i32 z, i32 value) noexcept {
        i32 index = (x << 11) | (z << 7) | y;
        i32 byteIdx = index >> 1;
        u8& slot = data[static_cast<std::size_t>(byteIdx)];
        if ((index & 1) == 0) {
            slot = static_cast<u8>((slot & 0xF0) | (value & 0x0F));
        } else {
            slot = static_cast<u8>((slot & 0x0F) | ((value & 0x0F) << 4));
        }
    }

    std::vector<u8> data;
};

} // namespace b166
