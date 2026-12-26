// File: TextureLoader.hpp
// Role: Loads PNG textures from client-b1.6.6.jar into OpenGL 3.3 Core textures
//       with GL_NEAREST crisp pixel filtering matching Minecraft Beta 1.6.6.
#pragma once

#include "b166/client/assets/JarReader.hpp"
#include "b166/util/Types.hpp"

#include <string>

namespace b166::client {

u32 loadTextureFromJar(const JarReader& jar, const std::string& entryPath);

} // namespace b166::client
