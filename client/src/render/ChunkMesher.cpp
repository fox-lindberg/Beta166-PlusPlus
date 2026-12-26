// File: ChunkMesher.cpp
// Role: Exact Beta 1.6.6 terrain.png UV atlas mesher with cross-chunk culling,
//       grass biome tint, and directional face shading.
#include "b166/client/render/ChunkMesher.hpp"
#include "b166/block/Block.hpp"

namespace b166::client {

namespace {
struct RGB { float r, g, b; };

// Exact Beta 1.6.6 terrain.png tile index (0..255) per block ID and face side.
// side: 0=-Y (bottom), 1=+Y (top), 2=-Z, 3=+Z, 4=-X, 5=+X
i32 tileIndexForFace(u8 id, i32 side) noexcept {
    switch (id) {
        case Block::GRASS:       return side == 1 ? 0 : (side == 0 ? 2 : 3);
        case Block::DIRT:        return 2;
        case Block::STONE:       return 1;
        case Block::COBBLESTONE: return 16;
        case Block::PLANKS:      return 4;
        case Block::BEDROCK:     return 17;
        case Block::SAND:        return 18;
        case Block::GRAVEL:      return 19;
        case Block::ORE_GOLD:    return 32;
        case Block::ORE_IRON:    return 33;
        case Block::ORE_COAL:    return 34;
        case Block::ORE_LAPIS:   return 160;
        case Block::ORE_DIAMOND: return 50;
        case Block::ORE_REDSTONE:return 51;
        case Block::LOG:         return (side == 0 || side == 1) ? 21 : 20;
        case Block::LEAVES:      return 52;
        case Block::GLASS:       return 49;
        case Block::BRICK:       return 7;
        case Block::SANDSTONE:   return side == 1 ? 176 : (side == 0 ? 208 : 192);
        case Block::WATER_STILL:
        case Block::WATER_MOVING:return 205;
        case Block::LAVA_STILL:
        case Block::LAVA_MOVING: return 237;
        case Block::ICE:         return 67;
        case Block::SNOW:
        case Block::BLOCK_SNOW:  return 66;
        case Block::BLOCK_CLAY:  return 72;
        case Block::GLOWSTONE:   return 105;
        case Block::NETHERRACK:  return 103;
        case Block::SOUL_SAND:   return 104;
        case Block::OBSIDIAN:    return 37;
        default: {
            const Block* b = Block::get(id);
            return b ? b->blockIndexInTexture : 1;
        }
    }
}

RGB faceTint(u8 id, i32 side) noexcept {
    // Classic Beta 1.6.6 plains/forest grass green tint on top face only (leaves tinted too).
    if (id == Block::GRASS && side == 1) return {0.58f, 0.84f, 0.36f};
    if (id == Block::LEAVES) return {0.42f, 0.72f, 0.28f};
    return {1.0f, 1.0f, 1.0f};
}

bool shouldDrawFace(u8 selfId, i32 neighborId) noexcept {
    if (neighborId == Block::AIR) return true;
    if (selfId == Block::WATER_STILL || selfId == Block::WATER_MOVING) {
        return neighborId != Block::WATER_STILL && neighborId != Block::WATER_MOVING &&
               !Block::opaqueCubeLookup[static_cast<u8>(neighborId)];
    }
    if (selfId == Block::ICE && neighborId == Block::ICE) return false;
    if (selfId == Block::GLASS && neighborId == Block::GLASS) return false;
    return !Block::opaqueCubeLookup[static_cast<u8>(neighborId)];
}

void emitQuad(std::vector<MeshVertex>& out,
              float x0, float y0, float z0, float u0, float v0,
              float x1, float y1, float z1, float u1, float v1,
              float x2, float y2, float z2, float u2, float v2,
              float x3, float y3, float z3, float u3, float v3,
              RGB tint, float shade) {
    float r = tint.r * shade;
    float g = tint.g * shade;
    float b = tint.b * shade;
    out.push_back({x0, y0, z0, u0, v0, r, g, b});
    out.push_back({x1, y1, z1, u1, v1, r, g, b});
    out.push_back({x2, y2, z2, u2, v2, r, g, b});
    out.push_back({x0, y0, z0, u0, v0, r, g, b});
    out.push_back({x2, y2, z2, u2, v2, r, g, b});
    out.push_back({x3, y3, z3, u3, v3, r, g, b});
}
} // namespace

std::vector<MeshVertex> ChunkMesher::buildMesh(const Chunk& chunk, const WorldBlockLookup& getBlock) {
    std::vector<MeshVertex> verts;
    verts.reserve(16384);

    constexpr float kTile = 1.0f / 16.0f;
    constexpr float kInset = 0.0005f; // Avoid neighbor tile bleeding under GL_NEAREST
    const i32 baseX = chunk.xPosition * 16;
    const i32 baseZ = chunk.zPosition * 16;

    for (i32 x = 0; x < 16; ++x) {
        for (i32 z = 0; z < 16; ++z) {
            for (i32 y = 0; y < 128; ++y) {
                u8 id = static_cast<u8>(chunk.getBlockID(x, y, z));
                if (id == Block::AIR) continue;

                i32 wx = baseX + x;
                i32 wz = baseZ + z;
                float x0 = static_cast<float>(wx);
                float y0 = static_cast<float>(y);
                float z0 = static_cast<float>(wz);
                float x1 = x0 + 1.0f, y1 = y0 + 1.0f, z1 = z0 + 1.0f;

                auto uvRect = [&](i32 side, float& u0, float& v0, float& u1, float& v1) {
                    i32 tile = tileIndexForFace(id, side);
                    i32 tx = tile & 15;
                    i32 ty = tile >> 4;
                    u0 = static_cast<float>(tx) * kTile + kInset;
                    v0 = static_cast<float>(ty) * kTile + kInset;
                    u1 = static_cast<float>(tx + 1) * kTile - kInset;
                    v1 = static_cast<float>(ty + 1) * kTile - kInset;
                };

                float u0, v0, u1, v1;
                if (shouldDrawFace(id, getBlock(wx, y + 1, wz))) {
                    uvRect(1, u0, v0, u1, v1);
                    emitQuad(verts, x0, y1, z1, u0, v1, x1, y1, z1, u1, v1, x1, y1, z0, u1, v0, x0, y1, z0, u0, v0, faceTint(id, 1), 1.00f);
                }
                if (shouldDrawFace(id, getBlock(wx, y - 1, wz))) {
                    uvRect(0, u0, v0, u1, v1);
                    emitQuad(verts, x0, y0, z0, u0, v0, x1, y0, z0, u1, v0, x1, y0, z1, u1, v1, x0, y0, z1, u0, v1, faceTint(id, 0), 0.50f);
                }
                if (shouldDrawFace(id, getBlock(wx, y, wz + 1))) {
                    uvRect(3, u0, v0, u1, v1);
                    emitQuad(verts, x0, y0, z1, u0, v1, x1, y0, z1, u1, v1, x1, y1, z1, u1, v0, x0, y1, z1, u0, v0, faceTint(id, 3), 0.80f);
                }
                if (shouldDrawFace(id, getBlock(wx, y, wz - 1))) {
                    uvRect(2, u0, v0, u1, v1);
                    emitQuad(verts, x1, y0, z0, u0, v1, x0, y0, z0, u1, v1, x0, y1, z0, u1, v0, x1, y1, z0, u0, v0, faceTint(id, 2), 0.80f);
                }
                if (shouldDrawFace(id, getBlock(wx + 1, y, wz))) {
                    uvRect(5, u0, v0, u1, v1);
                    emitQuad(verts, x1, y0, z1, u0, v1, x1, y0, z0, u1, v1, x1, y1, z0, u1, v0, x1, y1, z1, u0, v0, faceTint(id, 5), 0.60f);
                }
                if (shouldDrawFace(id, getBlock(wx - 1, y, wz))) {
                    uvRect(4, u0, v0, u1, v1);
                    emitQuad(verts, x0, y0, z0, u0, v1, x0, y0, z1, u1, v1, x0, y1, z1, u1, v0, x0, y1, z0, u0, v0, faceTint(id, 4), 0.60f);
                }
            }
        }
    }
    return verts;
}

std::vector<MeshVertex> ChunkMesher::buildMesh(const Chunk& chunk) {
    return buildMesh(chunk, [&](i32 wx, i32 wy, i32 wz) -> i32 {
        if (wy < 0 || wy >= 128) return Block::AIR;
        i32 lx = wx - chunk.xPosition * 16;
        i32 lz = wz - chunk.zPosition * 16;
        if (lx < 0 || lx >= 16 || lz < 0 || lz >= 16) return Block::AIR;
        return chunk.getBlockID(lx, wy, lz);
    });
}

} // namespace b166::client
