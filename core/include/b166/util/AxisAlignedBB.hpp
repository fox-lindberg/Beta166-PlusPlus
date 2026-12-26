// File: AxisAlignedBB.hpp
// Role: Value-type port of Beta 1.6.6 AxisAlignedBB collision and ray-intercept math.
#pragma once

#include "b166/util/Types.hpp"
#include "b166/util/Vec3D.hpp"

#include <optional>

namespace b166 {

struct RayHit {
    i32 sideHit = -1; // 0=-Y, 1=+Y, 2=-Z, 3=+Z, 4=-X, 5=+X
    Vec3D hitVec;
};

struct AxisAlignedBB {
    double minX = 0.0;
    double minY = 0.0;
    double minZ = 0.0;
    double maxX = 0.0;
    double maxY = 0.0;
    double maxZ = 0.0;

    AxisAlignedBB() = default;
    AxisAlignedBB(double x0, double y0, double z0, double x1, double y1, double z1) noexcept;

    AxisAlignedBB& setBounds(double x0, double y0, double z0, double x1, double y1, double z1) noexcept;
    AxisAlignedBB addCoord(double x, double y, double z) const noexcept;
    AxisAlignedBB expand(double x, double y, double z) const noexcept;
    AxisAlignedBB contract(double x, double y, double z) const noexcept;
    AxisAlignedBB getOffsetBoundingBox(double x, double y, double z) const noexcept;
    AxisAlignedBB& offset(double x, double y, double z) noexcept;

    double calculateXOffset(const AxisAlignedBB& other, double dx) const noexcept;
    double calculateYOffset(const AxisAlignedBB& other, double dy) const noexcept;
    double calculateZOffset(const AxisAlignedBB& other, double dz) const noexcept;

    bool intersectsWith(const AxisAlignedBB& other) const noexcept;
    bool isVecInside(const Vec3D& v) const noexcept;
    double getAverageEdgeLength() const noexcept;

    std::optional<RayHit> calculateIntercept(const Vec3D& start, const Vec3D& end) const noexcept;

private:
    bool isVecInYZ(const Vec3D& v) const noexcept;
    bool isVecInXZ(const Vec3D& v) const noexcept;
    bool isVecInXY(const Vec3D& v) const noexcept;
};

} // namespace b166
