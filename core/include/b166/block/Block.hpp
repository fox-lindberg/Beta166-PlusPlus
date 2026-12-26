// File: Block.hpp
// Role: Beta 1.6.6 Block registry (IDs 0..96, array size 256) with exact hardness,
//       resistance, light opacity, light value, bounds, and StepSound metadata.
#pragma once

#include "b166/util/Types.hpp"
#include "b166/world/Material.hpp"

#include <array>
#include <string>

namespace b166 {

struct StepSound {
    const char* name = "stone";
    float volume = 1.0f;
    float pitch = 1.0f;

    static const StepSound soundPowderFootstep;
    static const StepSound soundWoodFootstep;
    static const StepSound soundGravelFootstep;
    static const StepSound soundGrassFootstep;
    static const StepSound soundStoneFootstep;
    static const StepSound soundMetalFootstep;
    static const StepSound soundGlassFootstep;
    static const StepSound soundClothFootstep;
    static const StepSound soundSandFootstep;
};

class Block {
public:
    static constexpr i32 kMaxBlocks = 256;

    // Global Beta 1.6.6 lookup tables (initialized by Block::init()).
    static std::array<const Block*, kMaxBlocks> blocksList;
    static std::array<bool, kMaxBlocks> tickOnLoad;
    static std::array<bool, kMaxBlocks> opaqueCubeLookup;
    static std::array<bool, kMaxBlocks> isBlockContainer;
    static std::array<i32, kMaxBlocks> lightOpacity;
    static std::array<bool, kMaxBlocks> canBlockGrass;
    static std::array<i32, kMaxBlocks> lightValue;
    static std::array<bool, kMaxBlocks> disableNeighborNotify;

    static void init();
    static bool isInitialized() noexcept;
    static const Block* get(i32 id) noexcept {
        return (id >= 0 && id < kMaxBlocks) ? blocksList[static_cast<std::size_t>(id)] : nullptr;
    }

    i32 blockID = 0;
    i32 blockIndexInTexture = 0;
    float blockHardness = 0.0f;
    float blockResistance = 0.0f;
    bool enableStats = true;
    bool isOpaque = true;
    bool renderNormal = true;
    i32 renderType = 0;
    double minX = 0.0, minY = 0.0, minZ = 0.0;
    double maxX = 1.0, maxY = 1.0, maxZ = 1.0;
    const StepSound* stepSound = &StepSound::soundPowderFootstep;
    float slipperiness = 0.6f;
    const Material* blockMaterial = &Material::rock;
    std::string blockName;

    // Common named Beta 1.6.6 block IDs (exact match to Block.java).
    enum ID : i32 {
        AIR = 0, STONE = 1, GRASS = 2, DIRT = 3, COBBLESTONE = 4, PLANKS = 5, SAPLING = 6,
        BEDROCK = 7, WATER_MOVING = 8, WATER_STILL = 9, LAVA_MOVING = 10, LAVA_STILL = 11,
        SAND = 12, GRAVEL = 13, ORE_GOLD = 14, ORE_IRON = 15, ORE_COAL = 16, LOG = 17,
        LEAVES = 18, SPONGE = 19, GLASS = 20, ORE_LAPIS = 21, BLOCK_LAPIS = 22,
        DISPENSER = 23, SANDSTONE = 24, NOTE_BLOCK = 25, BED = 26, RAIL_POWERED = 27,
        RAIL_DETECTOR = 28, WEB = 30, TALL_GRASS = 31, DEAD_BUSH = 32, CLOTH = 35,
        PLANT_YELLOW = 37, PLANT_RED = 38, MUSHROOM_BROWN = 39, MUSHROOM_RED = 40,
        BLOCK_GOLD = 41, BLOCK_STEEL = 42, STAIR_DOUBLE = 43, STAIR_SINGLE = 44, BRICK = 45,
        TNT = 46, BOOKSHELF = 47, COBBLESTONE_MOSSY = 48, OBSIDIAN = 49, TORCH = 50,
        FIRE = 51, MOB_SPAWNER = 52, STAIRS_WOOD = 53, CHEST = 54, REDSTONE_WIRE = 55,
        ORE_DIAMOND = 56, BLOCK_DIAMOND = 57, WORKBENCH = 58, CROPS = 59, FARMLAND = 60,
        FURNACE_IDLE = 61, FURNACE_ACTIVE = 62, SIGN_POST = 63, DOOR_WOOD = 64, LADDER = 65,
        RAIL = 66, STAIRS_COBBLE = 67, SIGN_WALL = 68, LEVER = 69, PRESSURE_PLATE_STONE = 70,
        DOOR_STEEL = 71, PRESSURE_PLATE_PLANKS = 72, ORE_REDSTONE = 73,
        ORE_REDSTONE_GLOWING = 74, TORCH_REDSTONE_IDLE = 75, TORCH_REDSTONE_ACTIVE = 76,
        BUTTON = 77, SNOW = 78, ICE = 79, BLOCK_SNOW = 80, CACTUS = 81, BLOCK_CLAY = 82,
        REED = 83, JUKEBOX = 84, FENCE = 85, PUMPKIN = 86, NETHERRACK = 87, SOUL_SAND = 88,
        GLOWSTONE = 89, PORTAL = 90, PUMPKIN_LANTERN = 91, CAKE = 92,
        REDSTONE_REPEATER_IDLE = 93, REDSTONE_REPEATER_ACTIVE = 94, LOCKED_CHEST = 95,
        TRAPDOOR = 96
    };
};

} // namespace b166
