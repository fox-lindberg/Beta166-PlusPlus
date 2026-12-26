// File: Types.hpp
// Role: Shared fixed-width types, Java-compatible constants, and wrapping math helpers.
#pragma once

#include <cstdint>
#include <string>

namespace b166 {

using i8  = std::int8_t;
using i16 = std::int16_t;
using i32 = std::int32_t;
using i64 = std::int64_t;
using u8  = std::uint8_t;
using u16 = std::uint16_t;
using u32 = std::uint32_t;
using u64 = std::uint64_t;

// Beta 1.6.6 protocol and world constants.
inline constexpr i32 kProtocolVersion = 13;
inline constexpr i32 kChunkWidth      = 16;
inline constexpr i32 kChunkHeight     = 128;
inline constexpr i32 kChunkDepth      = 16;
inline constexpr i32 kTicksPerSecond  = 20;

// Wrapping 32-bit and 64-bit arithmetic helpers (avoids C++ signed overflow UB).
constexpr i32 wrapAdd32(i32 a, i32 b) noexcept {
    return static_cast<i32>(static_cast<u32>(a) + static_cast<u32>(b));
}

constexpr i32 wrapSub32(i32 a, i32 b) noexcept {
    return static_cast<i32>(static_cast<u32>(a) - static_cast<u32>(b));
}

constexpr i32 wrapMul32(i32 a, i32 b) noexcept {
    return static_cast<i32>(static_cast<u32>(a) * static_cast<u32>(b));
}

constexpr i64 wrapAdd64(i64 a, i64 b) noexcept {
    return static_cast<i64>(static_cast<u64>(a) + static_cast<u64>(b));
}

constexpr i64 wrapMul64(i64 a, i64 b) noexcept {
    return static_cast<i64>(static_cast<u64>(a) * static_cast<u64>(b));
}

// Java-style logical right shift.
constexpr i32 logicalShiftRight32(i32 v, int n) noexcept {
    return static_cast<i32>(static_cast<u32>(v) >> n);
}

constexpr i64 logicalShiftRight64(i64 v, int n) noexcept {
    return static_cast<i64>(static_cast<u64>(v) >> n);
}

} // namespace b166
