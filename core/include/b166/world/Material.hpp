// File: Material.hpp
// Role: Exact port of Beta 1.6.6 Material and MapColor definitions.
#pragma once

#include "b166/util/Types.hpp"

namespace b166 {

struct MapColor {
    i32 colorIndex = 0;
    i32 colorValue = 0;

    static const MapColor air;
    static const MapColor grass;
    static const MapColor sand;
    static const MapColor cloth;
    static const MapColor tnt;
    static const MapColor ice;
    static const MapColor iron;
    static const MapColor foliage;
    static const MapColor snow;
    static const MapColor clay;
    static const MapColor dirt;
    static const MapColor stone;
    static const MapColor water;
    static const MapColor wood;
};

class Material {
public:
    enum class Kind { Normal, Transparent, Liquid, Logic, Portal };

    Material(const MapColor& mapColor, Kind kind = Kind::Normal) noexcept
        : materialMapColor(mapColor), kind_(kind) {}

    bool getIsLiquid() const noexcept { return kind_ == Kind::Liquid; }
    bool isSolid() const noexcept {
        return kind_ == Kind::Normal;
    }
    bool getCanBlockGrass() const noexcept {
        return kind_ == Kind::Normal;
    }
    bool getIsSolid() const noexcept {
        return kind_ == Kind::Normal || kind_ == Kind::Liquid;
    }

    Material& setBurning() noexcept { canBurn_ = true; return *this; }
    bool getBurning() const noexcept { return canBurn_; }

    Material& setReplaceable() noexcept { isReplaceable_ = true; return *this; }
    bool isReplaceable() const noexcept { return isReplaceable_; }

    Material& setTranslucent() noexcept { isTranslucent_ = true; return *this; }
    bool isOpaque() const noexcept { return isTranslucent_ ? false : getIsSolid(); }

    const MapColor& materialMapColor;

    // Static Beta 1.6.6 Material instances (matching Material.java order).
    static const Material air;
    static const Material grassMaterial;
    static const Material ground;
    static const Material wood;
    static const Material rock;
    static const Material iron;
    static const Material water;
    static const Material lava;
    static const Material leaves;
    static const Material plants;
    static const Material sponge;
    static const Material cloth;
    static const Material fire;
    static const Material sand;
    static const Material circuits;
    static const Material glass;
    static const Material tnt;
    static const Material field_4262_q;
    static const Material ice;
    static const Material snow;
    static const Material builtSnow;
    static const Material cactus;
    static const Material clay;
    static const Material pumpkin;
    static const Material portal;
    static const Material cakeMaterial;

private:
    Kind kind_ = Kind::Normal;
    bool canBurn_ = false;
    bool isReplaceable_ = false;
    bool isTranslucent_ = false;
};

} // namespace b166
