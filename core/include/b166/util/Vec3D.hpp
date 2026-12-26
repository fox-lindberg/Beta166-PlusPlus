// File: Vec3D.hpp
// Role: Value-type port of Beta 1.6.6 Vec3D, including exact subtract order (other - this).
#pragma once

#include "b166/util/Types.hpp"

#include <optional>

namespace b166 {

struct Vec3D {
    double xCoord = 0.0;
    double yCoord = 0.0;
    double zCoord = 0.0;

    Vec3D() = default;
    Vec3D(double x, double y, double z) noexcept;

    // Note: matches Beta 1.6.6 Vec3D.subtract(other) which returns (other - this).
    Vec3D subtract(const Vec3D& other) const noexcept;
    Vec3D normalize() const noexcept;
    Vec3D crossProduct(const Vec3D& other) const noexcept;
    Vec3D addVector(double dx, double dy, double dz) const noexcept;

    double distanceTo(const Vec3D& other) const noexcept;
    double squareDistanceTo(const Vec3D& other) const noexcept;
    double squareDistanceTo(double x, double y, double z) const noexcept;
    double lengthVector() const noexcept;

    std::optional<Vec3D> getIntermediateWithXValue(const Vec3D& other, double x) const noexcept;
    std::optional<Vec3D> getIntermediateWithYValue(const Vec3D& other, double y) const noexcept;
    std::optional<Vec3D> getIntermediateWithZValue(const Vec3D& other, double z) const noexcept;

    void rotateAroundX(float angle) noexcept;
    void rotateAroundY(float angle) noexcept;
};

} // namespace b166
