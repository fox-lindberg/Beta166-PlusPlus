// File: TextureLoader.cpp
// Role: In-memory PNG decoding via SDL2_image and GL_NEAREST texture upload.
#define GL_GLEXT_PROTOTYPES
#include "b166/client/gfx/TextureLoader.hpp"

#include <GL/gl.h>
#include <GL/glext.h>
#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>

#include <iostream>

namespace b166::client {

u32 loadTextureFromJar(const JarReader& jar, const std::string& entryPath) {
    auto bytes = jar.readEntry(entryPath);
    if (!bytes || bytes->empty()) {
        std::cerr << "TextureLoader: missing JAR entry '" << entryPath << "'\n";
        return 0;
    }

    SDL_RWops* rw = SDL_RWFromConstMem(bytes->data(), static_cast<int>(bytes->size()));
    if (!rw) return 0;

    SDL_Surface* raw = IMG_Load_RW(rw, 1);
    if (!raw) {
        std::cerr << "TextureLoader: IMG_Load_RW failed for '" << entryPath << "': " << IMG_GetError() << "\n";
        return 0;
    }

    SDL_Surface* rgba = SDL_ConvertSurfaceFormat(raw, SDL_PIXELFORMAT_ABGR8888, 0);
    SDL_FreeSurface(raw);
    if (!rgba) return 0;

    GLuint texId = 0;
    glGenTextures(1, &texId);
    glBindTexture(GL_TEXTURE_2D, texId);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, rgba->w, rgba->h, 0,
                 GL_RGBA, GL_UNSIGNED_BYTE, rgba->pixels);
    glBindTexture(GL_TEXTURE_2D, 0);
    SDL_FreeSurface(rgba);
    return texId;
}

} // namespace b166::client
