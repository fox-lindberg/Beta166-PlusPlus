// File: AxisAlignedBB.cpp
// Role: Implementation of Beta 1.6.6 AABB collision offsets and ray-box intersection.
#include "b166/util/AxisAlignedBB.hpp"

namespace b166 {

AxisAlignedBB::AxisAlignedBB(double x0, double y0, double z0, double x1, double y1, double z1) noexcept
    : minX(x0), minY(y0), minZ(z0), maxX(x1), maxY(y1), maxZ(z1) {}

AxisAlignedBB& AxisAlignedBB::setBounds(double x0, double y0, double z0, double x1, double y1, double z1) noexcept {
    minX = x0; minY = y0; minZ = z0;
    maxX = x1; maxY = y1; maxZ = z1;
    return *this;
}

AxisAlignedBB AxisAlignedBB::addCoord(double x, double y, double z) const noexcept {
    AxisAlignedBB r = *this;
    if (x < 0.0) r.minX += x;
    if (x > 0.0) r.maxX += x;
    if (y < 0.0) r.minY += y;
    if (y > 0.0) r.maxY += y;
    if (z < 0.0) r.minZ += z;
    if (z > 0.0) r.maxZ += z;
    return r;
}

AxisAlignedBB AxisAlignedBB::expand(double x, double y, double z) const noexcept {
    return AxisAlignedBB(minX - x, minY - y, minZ - z, maxX + x, maxY + y, maxZ + z);
}

AxisAlignedBB AxisAlignedBB::contract(double x, double y, double z) const noexcept {
    return AxisAlignedBB(minX + x, minY + y, minZ + z, maxX - x, maxY - y, maxZ - z);
}

AxisAlignedBB AxisAlignedBB::getOffsetBoundingBox(double x, double y, double z) const noexcept {
    return AxisAlignedBB(minX + x, minY + y, minZ + z, maxX + x, maxY + y, maxZ + z);
}

AxisAlignedBB& AxisAlignedBB::offset(double x, double y, double z) noexcept {
    minX += x; minY += y; minZ += z;
    maxX += x; maxY += y; maxZ += z;
    return *this;
}

double AxisAlignedBB::calculateXOffset(const AxisAlignedBB& other, double dx) const noexcept {
    if (other.maxY > minY && other.minY < maxY && other.maxZ > minZ && other.minZ < maxZ) {
        if (dx > 0.0 && other.maxX <= minX) {
            double d = minX - other.maxX;
            if (d < dx) dx = d;
        }
        if (dx < 0.0 && other.minX >= maxX) {
            double d = maxX - other.minX;
            if (d > dx) dx = d;
        }
    }
    return dx;
}

double AxisAlignedBB::calculateYOffset(const AxisAlignedBB& other, double dy) const noexcept {
    if (other.maxX > minX && other.minX < maxX && other.maxZ > minZ && other.minZ < maxZ) {
        if (dy > 0.0 && other.maxY <= minY) {
            double d = minY - other.maxY;
            if (d < dy) dy = d;
        }
        if (dy < 0.0 && other.minY >= maxY) {
            double d = maxY - other.minY;
            if (d > dy) dy = d;
        }
    }
    return dy;
}

double AxisAlignedBB::calculateZOffset(const AxisAlignedBB& other, double dz) const noexcept {
    if (other.maxX > minX && other.minX < maxX && other.maxY > minY && other.minY < maxY) {
        if (dz > 0.0 && other.maxZ <= minZ) {
            double d = minZ - other.maxZ;
            if (d < dz) dz = d;
        }
        if (dz < 0.0 && other.minZ >= maxZ) {
            double d = maxZ - other.minZ;
            if (d > dz) dz = d;
        }
    }
    return dz;
}

bool AxisAlignedBB::intersectsWith(const AxisAlignedBB& other) const noexcept {
    return other.maxX > minX && other.minX < maxX &&
           other.maxY > minY && other.minY < maxY &&
           other.maxZ > minZ && other.minZ < maxZ;
}

bool AxisAlignedBB::isVecInside(const Vec3D& v) const noexcept {
    return v.xCoord > minX && v.xCoord < maxX &&
           v.yCoord > minY && v.yCoord < maxY &&
           v.zCoord > minZ && v.zCoord < maxZ;
}

double AxisAlignedBB::getAverageEdgeLength() const noexcept {
    return ((maxX - minX) + (maxY - minY) + (maxZ - minZ)) / 3.0;
}

bool AxisAlignedBB::isVecInYZ(const Vec3D& v) const noexcept {
    return v.yCoord >= minY && v.yCoord <= maxY && v.zCoord >= minZ && v.zCoord <= maxZ;
}

bool AxisAlignedBB::isVecInXZ(const Vec3D& v) const noexcept {
    return v.xCoord >= minX && v.xCoord <= maxX && v.zCoord >= minZ && v.zCoord <= maxZ;
}

bool AxisAlignedBB::isVecInXY(const Vec3D& v) const noexcept {
    return v.xCoord >= minX && v.xCoord <= maxX && v.yCoord >= minY && v.yCoord <= maxY;
}

std::optional<RayHit> AxisAlignedBB::calculateIntercept(const Vec3D& start, const Vec3D& end) const noexcept {
    auto vMinX = start.getIntermediateWithXValue(end, minX);
    auto vMaxX = start.getIntermediateWithXValue(end, maxX);
    auto vMinY = start.getIntermediateWithYValue(end, minY);
    auto vMaxY = start.getIntermediateWithYValue(end, maxY);
    auto vMinZ = start.getIntermediateWithZValue(end, minZ);
    auto vMaxZ = start.getIntermediateWithZValue(end, maxZ);

    if (vMinX && !isVecInYZ(*vMinX)) vMinX.reset();
    if (vMaxX && !isVecInYZ(*vMaxX)) vMaxX.reset();
    if (vMinY && !isVecInXZ(*vMinY)) vMinY.reset();
    if (vMaxY && !isVecInXZ(*vMaxY)) vMaxY.reset();
    if (vMinZ && !isVecInXY(*vMinZ)) vMinZ.reset();
    if (vMaxZ && !isVecInXY(*vMaxZ)) vMaxZ.reset();

    const Vec3D* best = nullptr;
    i32 side = -1;
    auto consider = [&](const std::optional<Vec3D>& candidate, i32 candidateSide) {
        if (!candidate) return;
        if (!best || start.squareDistanceTo(*candidate) < start.squareDistanceTo(*best)) {
            best = &(*candidate);
            side = candidateSide;
        }
    };

    consider(vMinX, 4);
    consider(vMaxX, 5);
    consider(vMinY, 0);
    consider(vMaxY, 1);
    consider(vMinZ, 2);
    consider(vMaxZ, 3);

    if (!best) return std::nullopt;
    return RayHit{side, *best};
}

} // namespace b166
