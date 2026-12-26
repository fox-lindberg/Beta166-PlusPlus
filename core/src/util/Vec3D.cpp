// File: Vec3D.cpp
// Role: Implementation of Beta 1.6.6 Vec3D math and ray interpolation helpers.
#include "b166/util/Vec3D.hpp"
#include "b166/util/MathHelper.hpp"

namespace b166 {

namespace {
constexpr double kIntermediateEps = static_cast<double>(1.0e-7f);
} // namespace

Vec3D::Vec3D(double x, double y, double z) noexcept
    : xCoord(x == -0.0 ? 0.0 : x)
    , yCoord(y == -0.0 ? 0.0 : y)
    , zCoord(z == -0.0 ? 0.0 : z) {}

Vec3D Vec3D::subtract(const Vec3D& other) const noexcept {
    return Vec3D(other.xCoord - xCoord, other.yCoord - yCoord, other.zCoord - zCoord);
}

Vec3D Vec3D::normalize() const noexcept {
    double len = static_cast<double>(MathHelper::sqrt_double(xCoord * xCoord + yCoord * yCoord + zCoord * zCoord));
    return len < 1.0e-4 ? Vec3D(0.0, 0.0, 0.0) : Vec3D(xCoord / len, yCoord / len, zCoord / len);
}

Vec3D Vec3D::crossProduct(const Vec3D& other) const noexcept {
    return Vec3D(
        yCoord * other.zCoord - zCoord * other.yCoord,
        zCoord * other.xCoord - xCoord * other.zCoord,
        xCoord * other.yCoord - yCoord * other.xCoord
    );
}

Vec3D Vec3D::addVector(double dx, double dy, double dz) const noexcept {
    return Vec3D(xCoord + dx, yCoord + dy, zCoord + dz);
}

double Vec3D::distanceTo(const Vec3D& other) const noexcept {
    double dx = other.xCoord - xCoord;
    double dy = other.yCoord - yCoord;
    double dz = other.zCoord - zCoord;
    return static_cast<double>(MathHelper::sqrt_double(dx * dx + dy * dy + dz * dz));
}

double Vec3D::squareDistanceTo(const Vec3D& other) const noexcept {
    double dx = other.xCoord - xCoord;
    double dy = other.yCoord - yCoord;
    double dz = other.zCoord - zCoord;
    return dx * dx + dy * dy + dz * dz;
}

double Vec3D::squareDistanceTo(double x, double y, double z) const noexcept {
    double dx = x - xCoord;
    double dy = y - yCoord;
    double dz = z - zCoord;
    return dx * dx + dy * dy + dz * dz;
}

double Vec3D::lengthVector() const noexcept {
    return static_cast<double>(MathHelper::sqrt_double(xCoord * xCoord + yCoord * yCoord + zCoord * zCoord));
}

std::optional<Vec3D> Vec3D::getIntermediateWithXValue(const Vec3D& other, double x) const noexcept {
    double dx = other.xCoord - xCoord;
    double dy = other.yCoord - yCoord;
    double dz = other.zCoord - zCoord;
    if (dx * dx < kIntermediateEps) return std::nullopt;
    double t = (x - xCoord) / dx;
    if (t >= 0.0 && t <= 1.0) {
        return Vec3D(xCoord + dx * t, yCoord + dy * t, zCoord + dz * t);
    }
    return std::nullopt;
}

std::optional<Vec3D> Vec3D::getIntermediateWithYValue(const Vec3D& other, double y) const noexcept {
    double dx = other.xCoord - xCoord;
    double dy = other.yCoord - yCoord;
    double dz = other.zCoord - zCoord;
    if (dy * dy < kIntermediateEps) return std::nullopt;
    double t = (y - yCoord) / dy;
    if (t >= 0.0 && t <= 1.0) {
        return Vec3D(xCoord + dx * t, yCoord + dy * t, zCoord + dz * t);
    }
    return std::nullopt;
}

std::optional<Vec3D> Vec3D::getIntermediateWithZValue(const Vec3D& other, double z) const noexcept {
    double dx = other.xCoord - xCoord;
    double dy = other.yCoord - yCoord;
    double dz = other.zCoord - zCoord;
    if (dz * dz < kIntermediateEps) return std::nullopt;
    double t = (z - zCoord) / dz;
    if (t >= 0.0 && t <= 1.0) {
        return Vec3D(xCoord + dx * t, yCoord + dy * t, zCoord + dz * t);
    }
    return std::nullopt;
}

void Vec3D::rotateAroundX(float angle) noexcept {
    float c = MathHelper::cos(angle);
    float s = MathHelper::sin(angle);
    double nx = xCoord;
    double ny = yCoord * static_cast<double>(c) + zCoord * static_cast<double>(s);
    double nz = zCoord * static_cast<double>(c) - yCoord * static_cast<double>(s);
    xCoord = nx;
    yCoord = ny;
    zCoord = nz;
}

void Vec3D::rotateAroundY(float angle) noexcept {
    float c = MathHelper::cos(angle);
    float s = MathHelper::sin(angle);
    double nx = xCoord * static_cast<double>(c) + zCoord * static_cast<double>(s);
    double ny = yCoord;
    double nz = zCoord * static_cast<double>(c) - xCoord * static_cast<double>(s);
    xCoord = nx;
    yCoord = ny;
    zCoord = nz;
}

} // namespace b166
