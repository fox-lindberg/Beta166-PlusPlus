// File: MathHelper.hpp
// Role: Exact port of Beta 1.6.6 MathHelper lookup trig, floor, and bucket helpers.
#pragma once

#include "b166/util/Types.hpp"

#include <string_view>

namespace b166 {

namespace MathHelper {

float sin(float angle) noexcept;
float cos(float angle) noexcept;
float sqrt_float(float value) noexcept;
float sqrt_double(double value) noexcept;
i32 floor_float(float value) noexcept;
i32 floor_double(double value) noexcept;
float abs(float value) noexcept;
double abs_max(double a, double b) noexcept;
i32 bucketInt(i32 value, i32 bucketSize) noexcept;
bool stringNullOrLengthZero(std::string_view s) noexcept;

// Exposes the exact 65536-entry SIN_TABLE for differential parity testing.
const float* sinTable() noexcept;

} // namespace MathHelper

} // namespace b166
