// File: MathHelper.cpp
// Role: Implementation of Beta 1.6.6 MathHelper with exact 65536-entry SIN_TABLE.
#include "b166/util/MathHelper.hpp"

#include <array>
#include <cmath>

namespace b166 {

namespace {
constexpr double kPi = 3.14159265358979323846;

std::array<float, 65536> buildSinTable() noexcept {
    std::array<float, 65536> table{};
    for (int i = 0; i < 65536; ++i) {
        table[i] = static_cast<float>(std::sin(static_cast<double>(i) * kPi * 2.0 / 65536.0));
    }
    return table;
}

const std::array<float, 65536> kSinTable = buildSinTable();
} // namespace

namespace MathHelper {

float sin(float angle) noexcept {
    // Matches Java: SIN_TABLE[(int)(var0 * 10430.378F) & 0xFFFF]
    i32 idx = static_cast<i32>(angle * 10430.378f) & 0xFFFF;
    return kSinTable[static_cast<std::size_t>(idx)];
}

float cos(float angle) noexcept {
    // Matches Java: SIN_TABLE[(int)(var0 * 10430.378F + 16384.0F) & 0xFFFF]
    i32 idx = static_cast<i32>(angle * 10430.378f + 16384.0f) & 0xFFFF;
    return kSinTable[static_cast<std::size_t>(idx)];
}

float sqrt_float(float value) noexcept {
    return static_cast<float>(std::sqrt(static_cast<double>(value)));
}

float sqrt_double(double value) noexcept {
    return static_cast<float>(std::sqrt(value));
}

i32 floor_float(float value) noexcept {
    i32 i = static_cast<i32>(value);
    return value < static_cast<float>(i) ? i - 1 : i;
}

i32 floor_double(double value) noexcept {
    i32 i = static_cast<i32>(value);
    return value < static_cast<double>(i) ? i - 1 : i;
}

float abs(float value) noexcept {
    return value >= 0.0f ? value : -value;
}

double abs_max(double a, double b) noexcept {
    if (a < 0.0) a = -a;
    if (b < 0.0) b = -b;
    return a > b ? a : b;
}

i32 bucketInt(i32 value, i32 bucketSize) noexcept {
    return value < 0 ? -((-value - 1) / bucketSize) - 1 : value / bucketSize;
}

bool stringNullOrLengthZero(std::string_view s) noexcept {
    return s.empty();
}

const float* sinTable() noexcept {
    return kSinTable.data();
}

} // namespace MathHelper

} // namespace b166
