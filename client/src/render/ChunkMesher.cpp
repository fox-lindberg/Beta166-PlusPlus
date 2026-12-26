// File: ChunkMesher.cpp
// Role: Exposed-face culling and classic Beta 1.6.6 block color/lighting mesher.
#include "b166/client/render/ChunkMesher.hpp"
#include "b166/block/Block.hpp"

namespace b166::client {

namespace {
struct RGB { float r, g, b; };

RGB blockColor(u8 id) noexcept {
    switch (id) {
        case Block::GRASS:       return {0.42f, 0.68f, 0.28f};
        case Block::DIRT:        return {0.53f, 0.37f, 0.24f};
        case Block::STONE:       return {0.50f, 0.50f, 0.50f};
        case Block::SAND:        return {0.86f, 0.82f, 0.60f};
        case Block::SANDSTONE:   return {0.82f, 0.78f, 0.56f};
        case Block::GRAVEL:      return {0.54f, 0.52f, 0.52f};
        case Block::BEDROCK:     return {0.22f, 0.22f, 0.22f};
        case Block::WATER_STILL:
        case Block::WATER_MOVING:return {0.20f, 0.42f, 0.85f};
        case Block::ICE:         return {0.58f, 0.78f, 0.96f};
        case Block::LAVA_STILL:
        case Block::LAVA_MOVING: return {0.96f, 0.38f, 0.08f};
        case Block::LOG:         return {0.40f, 0.28f, 0.16f};
        case Block::LEAVES:      return {0.24f, 0.52f, 0.18f};
        default:                 return {0.65f, 0.65f, 0.65f};
    }
}

bool isOpaque(const Chunk& c, i32 x, i32 y, i32 z) noexcept {
    if (y < 0 || y >= 128) return false;
    if (x < 0 || x >= 16 || z < 0 || z >= 16) return false;
    u8 id = static_cast<u8>(c.getBlockID(x, y, z));
    return id != Block::AIR && Block::opaqueCubeLookup[id];
}

void emitQuad(std::vector<MeshVertex>& out,
              float x0, float y0, float z0,
              float x1, float y1, float z1,
              float x2, float y2, float z2,
              float x3, float y3, float z3,
              RGB col, float shade) {
    float r = col.r * shade;
    float g = col.g * shade;
    float b = col.b * shade;
    out.push_back({x0, y0, z0, r, g, b});
    out.push_back({x1, y1, z1, r, g, b});
    out.push_back({x2, y2, z2, r, g, b});
    out.push_back({x0, y0, z0, r, g, b});
    out.push_back({x2, y2, z2, r, g, b});
    out.push_back({x3, y3, z3, r, g, b});
}
} // namespace

std::vector<MeshVertex> ChunkMesher::buildMesh(const Chunk& chunk) {
    std::vector<MeshVertex> verts;
    verts.reserve(16384);

    const float baseX = static_cast<float>(chunk.xPosition * 16);
    const float baseZ = static_cast<float>(chunk.zPosition * 16);

    for (i32 x = 0; x < 16; ++x) {
        for (i32 z = 0; z < 16; ++z) {
            for (i32 y = 0; y < 128; ++y) {
                u8 id = static_cast<u8>(chunk.getBlockID(x, y, z));
                if (id == Block::AIR) continue;

                float x0 = baseX + static_cast<float>(x);
                float y0 = static_cast<float>(y);
                float z0 = baseZ + static_cast<float>(z);
                float x1 = x0 + 1.0f, y1 = y0 + 1.0f, z1 = z0 + 1.0f;
                RGB col = blockColor(id);

                // Classic Beta 1.6.6 face lighting multipliers.
                if (!isOpaque(chunk, x, y + 1, z)) emitQuad(verts, x0, y1, z1, x1, y1, z1, x1, y1, z0, x0, y1, z0, col, 1.00f);
                if (!isOpaque(chunk, x, y - 1, z)) emitQuad(verts, x0, y0, z0, x1, y0, z0, x1, y0, z1, x0, y0, z1, col, 0.50f);
                if (!isOpaque(chunk, x, y, z + 1)) emitQuad(verts, x0, y0, z1, x1, y0, z1, x1, y1, z1, x0, y1, z1, col, 0.80f);
                if (!isOpaque(chunk, x, y, z - 1)) emitQuad(verts, x1, y0, z0, x0, y0, z0, x0, y1, z0, x1, y1, z0, col, 0.80f);
                if (!isOpaque(chunk, x + 1, y, z)) emitQuad(verts, x1, y0, z1, x1, y0, z0, x1, y1, z0, x1, y1, z1, col, 0.60f);
                if (!isOpaque(chunk, x - 1, y, z)) emitQuad(verts, x0, y0, z0, x0, y0, z1, x0, y1, z1, x0, y1, z0, col, 0.60f);
            }
        }
    }
    return verts;
}

} // namespace b166::client
