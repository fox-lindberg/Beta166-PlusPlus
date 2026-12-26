// File: Block.cpp
// Role: Exact Beta 1.6.6 Block static registry (IDs 1..96, excluding piston slots 29/33/34/36).
#include "b166/block/Block.hpp"

#include <vector>

namespace b166 {

const StepSound StepSound::soundPowderFootstep{"stone", 1.0f, 1.0f};
const StepSound StepSound::soundWoodFootstep{"wood", 1.0f, 1.0f};
const StepSound StepSound::soundGravelFootstep{"gravel", 1.0f, 1.0f};
const StepSound StepSound::soundGrassFootstep{"grass", 1.0f, 1.0f};
const StepSound StepSound::soundStoneFootstep{"stone", 1.0f, 1.0f};
const StepSound StepSound::soundMetalFootstep{"stone", 1.0f, 1.5f};
const StepSound StepSound::soundGlassFootstep{"stone", 1.0f, 1.0f};
const StepSound StepSound::soundClothFootstep{"cloth", 1.0f, 1.0f};
const StepSound StepSound::soundSandFootstep{"sand", 1.0f, 1.0f};

std::array<const Block*, Block::kMaxBlocks> Block::blocksList{};
std::array<bool, Block::kMaxBlocks> Block::tickOnLoad{};
std::array<bool, Block::kMaxBlocks> Block::opaqueCubeLookup{};
std::array<bool, Block::kMaxBlocks> Block::isBlockContainer{};
std::array<i32, Block::kMaxBlocks> Block::lightOpacity{};
std::array<bool, Block::kMaxBlocks> Block::canBlockGrass{};
std::array<i32, Block::kMaxBlocks> Block::lightValue{};
std::array<bool, Block::kMaxBlocks> Block::disableNeighborNotify{};

namespace {
bool gInitialized = false;
std::vector<Block> gStorage;

struct BlockBuilder {
    Block& b;
    BlockBuilder& hard(float h) {
        b.blockHardness = h;
        if (b.blockResistance < h * 5.0f) b.blockResistance = h * 5.0f;
        return *this;
    }
    BlockBuilder& res(float r) { b.blockResistance = r * 3.0f; return *this; }
    BlockBuilder& sound(const StepSound& s) { b.stepSound = &s; return *this; }
    BlockBuilder& opacity(i32 o) { Block::lightOpacity[b.blockID] = o; return *this; }
    BlockBuilder& light(float l) { Block::lightValue[b.blockID] = static_cast<i32>(15.0f * l); return *this; }
    BlockBuilder& name(const char* n) { b.blockName = std::string("tile.") + n; return *this; }
    BlockBuilder& noStats() { b.enableStats = false; return *this; }
    BlockBuilder& noNotify() { Block::disableNeighborNotify[b.blockID] = true; return *this; }
    BlockBuilder& tick() { Block::tickOnLoad[b.blockID] = true; return *this; }
    BlockBuilder& container() { Block::isBlockContainer[b.blockID] = true; return *this; }
    BlockBuilder& nonOpaque() {
        b.isOpaque = false;
        b.renderNormal = false;
        Block::opaqueCubeLookup[b.blockID] = false;
        Block::lightOpacity[b.blockID] = 0;
        return *this;
    }
    BlockBuilder& rtype(i32 t) { b.renderType = t; return *this; }
    BlockBuilder& slip(float s) { b.slipperiness = s; return *this; }
    BlockBuilder& bounds(double x0, double y0, double z0, double x1, double y1, double z1) {
        b.minX = x0; b.minY = y0; b.minZ = z0;
        b.maxX = x1; b.maxY = y1; b.maxZ = z1;
        return *this;
    }
};

BlockBuilder add(i32 id, i32 tex, const Material& mat) {
    Block b;
    b.blockID = id;
    b.blockIndexInTexture = tex;
    b.blockMaterial = &mat;
    b.isOpaque = true;
    b.renderNormal = true;
    gStorage.push_back(std::move(b));
    Block& ref = gStorage.back();
    Block::blocksList[id] = &ref;
    Block::opaqueCubeLookup[id] = true;
    Block::lightOpacity[id] = 255;
    Block::canBlockGrass[id] = !mat.getCanBlockGrass();
    return BlockBuilder{ref};
}
} // namespace

bool Block::isInitialized() noexcept {
    return gInitialized;
}

void Block::init() {
    if (gInitialized) return;
    gStorage.reserve(100);

    const auto& stoneS  = StepSound::soundStoneFootstep;
    const auto& woodS   = StepSound::soundWoodFootstep;
    const auto& gravelS = StepSound::soundGravelFootstep;
    const auto& grassS  = StepSound::soundGrassFootstep;
    const auto& metalS  = StepSound::soundMetalFootstep;
    const auto& glassS  = StepSound::soundGlassFootstep;
    const auto& clothS  = StepSound::soundClothFootstep;
    const auto& sandS   = StepSound::soundSandFootstep;
    const auto& powderS = StepSound::soundPowderFootstep;

    add(STONE, 1, Material::rock).hard(1.5f).res(10.0f).sound(stoneS).name("stone");
    add(GRASS, 3, Material::grassMaterial).hard(0.6f).sound(grassS).tick().name("grass");
    add(DIRT, 2, Material::ground).hard(0.5f).sound(gravelS).name("dirt");
    add(COBBLESTONE, 16, Material::rock).hard(2.0f).res(10.0f).sound(stoneS).name("stonebrick");
    add(PLANKS, 4, Material::wood).hard(2.0f).res(5.0f).sound(woodS).name("wood").noNotify();
    add(SAPLING, 15, Material::plants).hard(0.0f).sound(grassS).nonOpaque().rtype(1).tick().name("sapling").noNotify();
    add(BEDROCK, 17, Material::rock).hard(-1.0f).res(6000000.0f).sound(stoneS).name("bedrock").noStats();
    add(WATER_MOVING, 205, Material::water).hard(100.0f).nonOpaque().rtype(4).opacity(3).tick().name("water").noStats().noNotify();
    add(WATER_STILL, 205, Material::water).hard(100.0f).nonOpaque().rtype(4).opacity(3).tick().name("water").noStats().noNotify();
    // Beta 1.6.6 quirk: lavaMoving has hardness 0.0F while lavaStill has 100.0F.
    add(LAVA_MOVING, 237, Material::lava).hard(0.0f).nonOpaque().rtype(4).light(1.0f).opacity(255).tick().name("lava").noStats().noNotify();
    add(LAVA_STILL, 237, Material::lava).hard(100.0f).nonOpaque().rtype(4).light(1.0f).opacity(255).tick().name("lava").noStats().noNotify();
    add(SAND, 18, Material::sand).hard(0.5f).sound(sandS).name("sand");
    add(GRAVEL, 19, Material::sand).hard(0.6f).sound(gravelS).name("gravel");
    add(ORE_GOLD, 32, Material::rock).hard(3.0f).res(5.0f).sound(stoneS).name("oreGold");
    add(ORE_IRON, 33, Material::rock).hard(3.0f).res(5.0f).sound(stoneS).name("oreIron");
    add(ORE_COAL, 34, Material::rock).hard(3.0f).res(5.0f).sound(stoneS).name("oreCoal");
    add(LOG, 20, Material::wood).hard(2.0f).sound(woodS).name("log").noNotify();
    add(LEAVES, 52, Material::leaves).hard(0.2f).nonOpaque().opacity(1).sound(grassS).tick().name("leaves").noStats().noNotify();
    add(SPONGE, 48, Material::sponge).hard(0.6f).sound(grassS).name("sponge");
    add(GLASS, 49, Material::glass).hard(0.3f).nonOpaque().sound(glassS).name("glass");
    add(ORE_LAPIS, 160, Material::rock).hard(3.0f).res(5.0f).sound(stoneS).name("oreLapis");
    add(BLOCK_LAPIS, 144, Material::rock).hard(3.0f).res(5.0f).sound(stoneS).name("blockLapis");
    add(DISPENSER, 45, Material::rock).hard(3.5f).sound(stoneS).container().name("dispenser").noNotify();
    add(SANDSTONE, 192, Material::rock).hard(0.8f).sound(stoneS).name("sandStone");
    add(NOTE_BLOCK, 74, Material::wood).hard(0.8f).container().name("musicBlock").noNotify();
    add(BED, 134, Material::cloth).hard(0.2f).nonOpaque().rtype(14).bounds(0, 0, 0, 1, 0.5625, 1).name("bed").noStats().noNotify();
    add(RAIL_POWERED, 179, Material::circuits).hard(0.7f).nonOpaque().rtype(9).sound(metalS).name("goldenRail").noNotify();
    add(RAIL_DETECTOR, 195, Material::circuits).hard(0.7f).nonOpaque().rtype(9).sound(metalS).tick().name("detectorRail").noNotify();
    add(WEB, 11, Material::cloth).hard(4.0f).nonOpaque().rtype(1).name("web");
    add(TALL_GRASS, 39, Material::plants).hard(0.0f).nonOpaque().rtype(1).sound(grassS).name("tallgrass");
    add(DEAD_BUSH, 55, Material::plants).hard(0.0f).nonOpaque().rtype(1).sound(grassS).name("deadbush");
    add(CLOTH, 64, Material::cloth).hard(0.8f).sound(clothS).name("cloth").noNotify();
    add(PLANT_YELLOW, 13, Material::plants).hard(0.0f).nonOpaque().rtype(1).sound(grassS).tick().name("flower");
    add(PLANT_RED, 12, Material::plants).hard(0.0f).nonOpaque().rtype(1).sound(grassS).tick().name("rose");
    add(MUSHROOM_BROWN, 29, Material::plants).hard(0.0f).nonOpaque().rtype(1).sound(grassS).light(2.0f / 16.0f).tick().name("mushroom");
    add(MUSHROOM_RED, 28, Material::plants).hard(0.0f).nonOpaque().rtype(1).sound(grassS).tick().name("mushroom");
    add(BLOCK_GOLD, 23, Material::iron).hard(3.0f).res(10.0f).sound(metalS).name("blockGold");
    add(BLOCK_STEEL, 22, Material::iron).hard(5.0f).res(10.0f).sound(metalS).name("blockIron");
    add(STAIR_DOUBLE, 6, Material::rock).hard(2.0f).res(10.0f).sound(stoneS).name("stoneSlab");
    add(STAIR_SINGLE, 6, Material::rock).hard(2.0f).res(10.0f).sound(stoneS).nonOpaque().bounds(0, 0, 0, 1, 0.5, 1).name("stoneSlab");
    add(BRICK, 7, Material::rock).hard(2.0f).res(10.0f).sound(stoneS).name("brick");
    add(TNT, 8, Material::tnt).hard(0.0f).sound(grassS).name("tnt");
    add(BOOKSHELF, 35, Material::wood).hard(1.5f).sound(woodS).name("bookshelf");
    add(COBBLESTONE_MOSSY, 36, Material::rock).hard(2.0f).res(10.0f).sound(stoneS).name("stoneMoss");
    add(OBSIDIAN, 37, Material::rock).hard(10.0f).res(2000.0f).sound(stoneS).name("obsidian");
    add(TORCH, 80, Material::circuits).hard(0.0f).nonOpaque().rtype(2).light(15.0f / 16.0f).sound(woodS).tick().name("torch").noNotify();
    add(FIRE, 31, Material::fire).hard(0.0f).nonOpaque().rtype(3).light(1.0f).sound(woodS).tick().name("fire").noStats().noNotify();
    add(MOB_SPAWNER, 65, Material::rock).hard(5.0f).nonOpaque().sound(metalS).container().name("mobSpawner").noStats();
    add(STAIRS_WOOD, 4, Material::wood).hard(2.0f).res(5.0f).nonOpaque().rtype(10).sound(woodS).name("stairsWood").noNotify();
    add(CHEST, 26, Material::wood).hard(2.5f).sound(woodS).container().name("chest").noNotify();
    add(REDSTONE_WIRE, 164, Material::circuits).hard(0.0f).nonOpaque().rtype(5).sound(powderS).name("redstoneDust").noStats().noNotify();
    add(ORE_DIAMOND, 50, Material::rock).hard(3.0f).res(5.0f).sound(stoneS).name("oreDiamond");
    add(BLOCK_DIAMOND, 24, Material::iron).hard(5.0f).res(10.0f).sound(metalS).name("blockDiamond");
    add(WORKBENCH, 59, Material::wood).hard(2.5f).sound(woodS).name("workbench");
    add(CROPS, 88, Material::plants).hard(0.0f).nonOpaque().rtype(6).sound(grassS).tick().name("crops").noStats().noNotify();
    add(FARMLAND, 87, Material::ground).hard(0.6f).nonOpaque().bounds(0, 0, 0, 1, 0.9375, 1).sound(gravelS).tick().name("farmland");
    add(FURNACE_IDLE, 45, Material::rock).hard(3.5f).sound(stoneS).container().name("furnace").noNotify();
    add(FURNACE_ACTIVE, 45, Material::rock).hard(3.5f).sound(stoneS).light(14.0f / 16.0f).container().name("furnace").noNotify();
    add(SIGN_POST, 4, Material::wood).hard(1.0f).nonOpaque().sound(woodS).container().name("sign").noStats().noNotify();
    add(DOOR_WOOD, 97, Material::wood).hard(3.0f).nonOpaque().rtype(7).sound(woodS).name("doorWood").noStats().noNotify();
    add(LADDER, 83, Material::circuits).hard(0.4f).nonOpaque().rtype(8).sound(woodS).name("ladder").noNotify();
    add(RAIL, 128, Material::circuits).hard(0.7f).nonOpaque().rtype(9).sound(metalS).name("rail").noNotify();
    add(STAIRS_COBBLE, 16, Material::rock).hard(2.0f).res(10.0f).nonOpaque().rtype(10).sound(stoneS).name("stairsStone").noNotify();
    add(SIGN_WALL, 4, Material::wood).hard(1.0f).nonOpaque().sound(woodS).container().name("sign").noStats().noNotify();
    add(LEVER, 96, Material::circuits).hard(0.5f).nonOpaque().rtype(12).sound(woodS).name("lever").noNotify();
    add(PRESSURE_PLATE_STONE, 1, Material::rock).hard(0.5f).nonOpaque().sound(stoneS).tick().name("pressurePlate").noNotify();
    add(DOOR_STEEL, 98, Material::iron).hard(5.0f).nonOpaque().rtype(7).sound(metalS).name("doorIron").noStats().noNotify();
    add(PRESSURE_PLATE_PLANKS, 4, Material::wood).hard(0.5f).nonOpaque().sound(woodS).tick().name("pressurePlate").noNotify();
    add(ORE_REDSTONE, 51, Material::rock).hard(3.0f).res(5.0f).sound(stoneS).name("oreRedstone").noNotify();
    add(ORE_REDSTONE_GLOWING, 51, Material::rock).hard(3.0f).res(5.0f).light(10.0f / 16.0f).sound(stoneS).tick().name("oreRedstone").noNotify();
    add(TORCH_REDSTONE_IDLE, 115, Material::circuits).hard(0.0f).nonOpaque().rtype(2).sound(woodS).tick().name("notGate").noNotify();
    add(TORCH_REDSTONE_ACTIVE, 99, Material::circuits).hard(0.0f).nonOpaque().rtype(2).light(0.5f).sound(woodS).tick().name("notGate").noNotify();
    add(BUTTON, 1, Material::circuits).hard(0.5f).nonOpaque().sound(stoneS).tick().name("button").noNotify();
    add(SNOW, 66, Material::snow).hard(0.1f).nonOpaque().bounds(0, 0, 0, 1, 0.125, 1).sound(clothS).tick().name("snow");
    add(ICE, 67, Material::ice).hard(0.5f).nonOpaque().opacity(3).slip(0.98f).sound(glassS).tick().name("ice");
    add(BLOCK_SNOW, 66, Material::builtSnow).hard(0.2f).sound(clothS).tick().name("snow");
    add(CACTUS, 70, Material::cactus).hard(0.4f).nonOpaque().rtype(13).sound(clothS).tick().name("cactus");
    add(BLOCK_CLAY, 72, Material::clay).hard(0.6f).sound(gravelS).name("clay");
    add(REED, 73, Material::plants).hard(0.0f).nonOpaque().rtype(1).sound(grassS).tick().name("reeds").noStats();
    add(JUKEBOX, 74, Material::wood).hard(2.0f).res(10.0f).sound(stoneS).container().name("jukebox").noNotify();
    add(FENCE, 4, Material::wood).hard(2.0f).res(5.0f).nonOpaque().rtype(11).sound(woodS).name("fence").noNotify();
    add(PUMPKIN, 102, Material::pumpkin).hard(1.0f).sound(woodS).name("pumpkin").noNotify();
    add(NETHERRACK, 103, Material::rock).hard(0.4f).sound(stoneS).name("hellrock");
    add(SOUL_SAND, 104, Material::sand).hard(0.5f).sound(sandS).name("hellsand");
    add(GLOWSTONE, 105, Material::rock).hard(0.3f).light(1.0f).sound(glassS).name("lightgem");
    add(PORTAL, 14, Material::portal).hard(-1.0f).nonOpaque().light(12.0f / 16.0f).sound(glassS).name("portal");
    add(PUMPKIN_LANTERN, 102, Material::pumpkin).hard(1.0f).light(1.0f).sound(woodS).name("litpumpkin").noNotify();
    add(CAKE, 121, Material::cakeMaterial).hard(0.5f).nonOpaque().sound(clothS).name("cake").noStats().noNotify();
    add(REDSTONE_REPEATER_IDLE, 131, Material::circuits).hard(0.0f).nonOpaque().rtype(15).sound(woodS).name("diode").noStats().noNotify();
    add(REDSTONE_REPEATER_ACTIVE, 147, Material::circuits).hard(0.0f).nonOpaque().rtype(15).light(10.0f / 16.0f).sound(woodS).name("diode").noStats().noNotify();
    add(LOCKED_CHEST, 26, Material::wood).hard(0.0f).light(1.0f).sound(woodS).tick().name("lockedchest").noNotify();
    add(TRAPDOOR, 84, Material::wood).hard(3.0f).nonOpaque().sound(woodS).name("trapdoor").noStats().noNotify();

    gInitialized = true;
}

} // namespace b166
