// File: ChunkMesher.hpp
// Role: Beta 1.6.6 exposed-face chunk mesher producing colored vertices with
//       authentic directional face shading (+Y=1.0, -Y=0.5, ±X=0.6, ±Z=0.8).
#pragma once

#include "b166/util/Types.hpp"
#include "b166/world/chunk/Chunk.hpp"

#include <vector>

namespace b166::client {

struct MeshVertex {
    float x = 0.0f, y = 0.0f, z = 0.0f;
    float r = 1.0f, g = 1.0f, b = 1.0f;
};

class ChunkMesher {
public:
    static std::vector<MeshVertex> buildMesh(const Chunk& chunk);
};

} // namespace b166::client
