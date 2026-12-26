// File: ChunkMesher.hpp
// Role: Beta 1.6.6 UV-mapped exposed-face chunk mesher reading exact terrain.png
//       atlas tile indices per face, with cross-chunk neighbor culling and shading.
#pragma once

#include "b166/util/Types.hpp"
#include "b166/world/chunk/Chunk.hpp"

#include <functional>
#include <vector>

namespace b166::client {

struct MeshVertex {
    float x = 0.0f, y = 0.0f, z = 0.0f;
    float u = 0.0f, v = 0.0f;
    float r = 1.0f, g = 1.0f, b = 1.0f;
};

using WorldBlockLookup = std::function<i32(i32 wx, i32 wy, i32 wz)>;

class ChunkMesher {
public:
    static std::vector<MeshVertex> buildMesh(const Chunk& chunk, const WorldBlockLookup& getBlock);
    static std::vector<MeshVertex> buildMesh(const Chunk& chunk);
};

} // namespace b166::client
