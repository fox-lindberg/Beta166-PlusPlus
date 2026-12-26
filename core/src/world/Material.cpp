// File: Material.cpp
// Role: Static definitions for Beta 1.6.6 MapColor and Material singletons.
#include "b166/world/Material.hpp"

namespace b166 {

const MapColor MapColor::air{0, 0};
const MapColor MapColor::grass{1, 8368696};
const MapColor MapColor::sand{2, 16247203};
const MapColor MapColor::cloth{3, 10987431};
const MapColor MapColor::tnt{4, 16711680};
const MapColor MapColor::ice{5, 10526975};
const MapColor MapColor::iron{6, 10987431};
const MapColor MapColor::foliage{7, 31744};
const MapColor MapColor::snow{8, 16777215};
const MapColor MapColor::clay{9, 10791096};
const MapColor MapColor::dirt{10, 12020271};
const MapColor MapColor::stone{11, 7368816};
const MapColor MapColor::water{12, 4210943};
const MapColor MapColor::wood{13, 6837042};

namespace {
Material makeBurn(const MapColor& c, Material::Kind k = Material::Kind::Normal) {
    Material m(c, k);
    m.setBurning();
    return m;
}
Material makeTrans(const MapColor& c, Material::Kind k = Material::Kind::Normal) {
    Material m(c, k);
    m.setTranslucent();
    return m;
}
Material makeBurnTrans(const MapColor& c, Material::Kind k = Material::Kind::Normal) {
    Material m(c, k);
    m.setBurning().setTranslucent();
    return m;
}
Material makeSnow() {
    Material m(MapColor::snow, Material::Kind::Logic);
    m.setReplaceable().setTranslucent();
    return m;
}
} // namespace

const Material Material::air(MapColor::air, Kind::Transparent);
const Material Material::grassMaterial(MapColor::grass);
const Material Material::ground(MapColor::dirt);
const Material Material::wood = makeBurn(MapColor::wood);
const Material Material::rock(MapColor::stone);
const Material Material::iron(MapColor::iron);
const Material Material::water(MapColor::water, Kind::Liquid);
const Material Material::lava(MapColor::tnt, Kind::Liquid);
const Material Material::leaves = makeBurnTrans(MapColor::foliage);
const Material Material::plants(MapColor::foliage, Kind::Logic);
const Material Material::sponge(MapColor::cloth);
const Material Material::cloth = makeBurn(MapColor::cloth);
const Material Material::fire(MapColor::air, Kind::Transparent);
const Material Material::sand(MapColor::sand);
const Material Material::circuits(MapColor::air, Kind::Logic);
const Material Material::glass = makeTrans(MapColor::air);
const Material Material::tnt = makeBurnTrans(MapColor::tnt);
const Material Material::field_4262_q(MapColor::foliage);
const Material Material::ice = makeTrans(MapColor::ice);
const Material Material::snow = makeSnow();
const Material Material::builtSnow(MapColor::snow);
const Material Material::cactus = makeTrans(MapColor::foliage);
const Material Material::clay(MapColor::clay);
const Material Material::pumpkin(MapColor::foliage);
const Material Material::portal(MapColor::air, Kind::Portal);
const Material Material::cakeMaterial(MapColor::air);

} // namespace b166
