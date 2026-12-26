// File: main.cpp
// Role: Interactive Beta 1.6.6 C++20 client loading real terrain.png from
//       client-b1.6.6.jar with cross-chunk culled meshing, 20 TPS player physics,
//       voxel raycast, left-click break, right-click place, crosshair & outline.
#define GL_GLEXT_PROTOTYPES
#include "b166/block/Block.hpp"
#include "b166/client/assets/JarReader.hpp"
#include "b166/client/gfx/ShaderProgram.hpp"
#include "b166/client/gfx/TextureLoader.hpp"
#include "b166/client/render/ChunkMesher.hpp"
#include "b166/util/MathHelper.hpp"
#include "b166/util/Types.hpp"
#include "b166/world/biome/WorldChunkManager.hpp"
#include "b166/world/gen/ChunkProviderGenerate.hpp"

#include <GL/gl.h>
#include <GL/glext.h>
#include <SDL2/SDL.h>

#include <array>
#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <map>
#include <string_view>
#include <vector>

namespace {
using Mat4 = std::array<float, 16>;

Mat4 mulMat4(const Mat4& a, const Mat4& b) noexcept {
    Mat4 r{};
    for (int col = 0; col < 4; ++col) {
        for (int row = 0; row < 4; ++row) {
            float s = 0.0f;
            for (int k = 0; k < 4; ++k) s += a[k * 4 + row] * b[col * 4 + k];
            r[col * 4 + row] = s;
        }
    }
    return r;
}

Mat4 perspective(float fovRad, float aspect, float nearZ, float farZ) noexcept {
    float f = 1.0f / std::tan(fovRad * 0.5f);
    Mat4 m{};
    m[0] = f / aspect;
    m[5] = f;
    m[10] = (farZ + nearZ) / (nearZ - farZ);
    m[11] = -1.0f;
    m[14] = (2.0f * farZ * nearZ) / (nearZ - farZ);
    return m;
}

Mat4 lookDir(float ex, float ey, float ez, float fx, float fy, float fz) noexcept {
    float rx = -fz, rz = fx;
    float rlen = std::sqrt(rx * rx + rz * rz);
    if (rlen > 1e-5f) { rx /= rlen; rz /= rlen; }
    float ux = -rz * fy;
    float uy = rz * fx - rx * fz;
    float uz = rx * fy;
    Mat4 m{};
    m[0] = rx;  m[4] = 0.0f; m[8]  = rz;  m[12] = -(rx * ex + rz * ez);
    m[1] = ux;  m[5] = uy;   m[9]  = uz;  m[13] = -(ux * ex + uy * ey + uz * ez);
    m[2] = -fx; m[6] = -fy;  m[10] = -fz; m[14] = (fx * ex + fy * ey + fz * ez);
    m[15] = 1.0f;
    return m;
}

const char* kWorldVert = R"GLSL(
#version 330 core
layout(location = 0) in vec3 aPos;
layout(location = 1) in vec2 aTex;
layout(location = 2) in vec3 aColor;
uniform mat4 uMVP;
out vec2 vTex;
out vec3 vColor;
out float vFogDist;
void main() {
    vec4 clip = uMVP * vec4(aPos, 1.0);
    gl_Position = clip;
    vTex = aTex;
    vColor = aColor;
    vFogDist = length(clip.xyz);
}
)GLSL";

const char* kWorldFrag = R"GLSL(
#version 330 core
in vec2 vTex;
in vec3 vColor;
in float vFogDist;
uniform sampler2D uTexture;
uniform vec3 uFogColor;
out vec4 FragColor;
void main() {
    vec4 tex = texture(uTexture, vTex);
    if (tex.a < 0.1) discard;
    float fog = clamp((104.0 - vFogDist) / 56.0, 0.0, 1.0);
    FragColor = vec4(mix(uFogColor, tex.rgb * vColor, fog), 1.0);
}
)GLSL";

const char* kFlatVert = R"GLSL(
#version 330 core
layout(location = 0) in vec3 aPos;
uniform mat4 uMVP;
void main() { gl_Position = uMVP * vec4(aPos, 1.0); }
)GLSL";

const char* kFlatFrag = R"GLSL(
#version 330 core
uniform vec4 uColor;
out vec4 FragColor;
void main() { FragColor = uColor; }
)GLSL";

struct HitBlock {
    bool valid = false;
    b166::i32 bx = 0, by = 0, bz = 0;
    b166::i32 px = 0, py = 0, pz = 0; // Adjacent placement position
};

struct ChunkKey {
    b166::i32 x, z;
    bool operator<(const ChunkKey& o) const noexcept { return x != o.x ? x < o.x : z < o.z; }
};

struct ChunkGPU {
    b166::Chunk chunk;
    GLuint vao = 0, vbo = 0;
    GLsizei vertCount = 0;
    bool dirty = true;
    explicit ChunkGPU(b166::Chunk c) : chunk(std::move(c)) {}
};
} // namespace

int main(int argc, char** argv) {
    bool headlessCheck = false;
    b166::i64 seed = 404LL;
    std::filesystem::path jarPath = "original_jar/client-b1.6.6.jar";

    for (int i = 1; i < argc; ++i) {
        std::string_view arg(argv[i]);
        if (arg == "--check") headlessCheck = true;
        else if (arg == "--seed" && i + 1 < argc) seed = std::atoll(argv[++i]);
        else if (arg == "--jar" && i + 1 < argc) jarPath = argv[++i];
    }

    std::cout << "Minecraft Beta 1.6.6 C++ Client (Protocol v" << b166::kProtocolVersion << ")\n";
    if (headlessCheck) return 0;

    // Auto-locate client-b1.6.6.jar if run from cpp/ or cpp/build/.
    if (!std::filesystem::exists(jarPath)) {
        for (const char* candidate : {"../original_jar/client-b1.6.6.jar", "../../original_jar/client-b1.6.6.jar"}) {
            if (std::filesystem::exists(candidate)) { jarPath = candidate; break; }
        }
    }

    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO) != 0) {
        std::cerr << "SDL_Init failed: " << SDL_GetError() << "\n";
        return 1;
    }

    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);

    int width = 854, height = 480;
    SDL_Window* window = SDL_CreateWindow(
        "Minecraft Beta 1.6.6",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
        width, height,
        SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE
    );
    if (!window) { SDL_Quit(); return 1; }
    SDL_GLContext glCtx = SDL_GL_CreateContext(window);
    if (!glCtx) { SDL_DestroyWindow(window); SDL_Quit(); return 1; }
    SDL_GL_SetSwapInterval(1);
    SDL_SetRelativeMouseMode(SDL_TRUE);

    b166::client::JarReader jar(jarPath);
    if (!jar.isOpen()) {
        std::cerr << "Warning: could not open " << jarPath << " — pass --jar <path>\n";
    }
    GLuint terrainTex = jar.isOpen() ? b166::client::loadTextureFromJar(jar, "terrain.png") : 0;

    b166::client::ShaderProgram worldShader, flatShader;
    std::string err;
    if (!worldShader.compile(kWorldVert, kWorldFrag, err) ||
        !flatShader.compile(kFlatVert, kFlatFrag, err)) {
        std::cerr << "Shader error: " << err << "\n";
        return 1;
    }

    b166::Block::init();
    b166::WorldChunkManager wcm(seed);
    b166::ChunkProviderGenerate gen(seed, wcm);

    // Generate 7x7 chunk grid around (0, 0).
    std::map<ChunkKey, ChunkGPU> chunks;
    constexpr b166::i32 kRadius = 3;
    for (b166::i32 cx = -kRadius; cx <= kRadius; ++cx) {
        for (b166::i32 cz = -kRadius; cz <= kRadius; ++cz) {
            chunks.emplace(ChunkKey{cx, cz}, ChunkGPU(gen.provideChunk(cx, cz)));
        }
    }

    auto getBlock = [&](b166::i32 wx, b166::i32 wy, b166::i32 wz) -> b166::i32 {
        if (wy < 0 || wy >= 128) return b166::Block::AIR;
        b166::i32 cx = wx >> 4;
        b166::i32 cz = wz >> 4;
        auto it = chunks.find({cx, cz});
        if (it == chunks.end()) return b166::Block::AIR;
        return it->second.chunk.getBlockID(wx & 15, wy, wz & 15);
    };

    auto setBlock = [&](b166::i32 wx, b166::i32 wy, b166::i32 wz, b166::i32 id) {
        if (wy < 0 || wy >= 128) return;
        b166::i32 cx = wx >> 4;
        b166::i32 cz = wz >> 4;
        auto it = chunks.find({cx, cz});
        if (it == chunks.end()) return;
        it->second.chunk.setBlockID(wx & 15, wy, wz & 15, id);
        it->second.dirty = true;
        if ((wx & 15) == 0 && chunks.count({cx - 1, cz})) chunks.at({cx - 1, cz}).dirty = true;
        if ((wx & 15) == 15 && chunks.count({cx + 1, cz})) chunks.at({cx + 1, cz}).dirty = true;
        if ((wz & 15) == 0 && chunks.count({cx, cz - 1})) chunks.at({cx, cz - 1}).dirty = true;
        if ((wz & 15) == 15 && chunks.count({cx, cz + 1})) chunks.at({cx, cz + 1}).dirty = true;
    };

    auto isSolid = [&](b166::i32 wx, b166::i32 wy, b166::i32 wz) -> bool {
        b166::i32 id = getBlock(wx, wy, wz);
        if (id == b166::Block::AIR || id == b166::Block::WATER_STILL || id == b166::Block::WATER_MOVING) return false;
        return true;
    };

    auto uploadChunk = [&](ChunkGPU& cg) {
        auto verts = b166::client::ChunkMesher::buildMesh(cg.chunk, getBlock);
        if (!cg.vao) {
            glGenVertexArrays(1, &cg.vao);
            glGenBuffers(1, &cg.vbo);
        }
        glBindVertexArray(cg.vao);
        glBindBuffer(GL_ARRAY_BUFFER, cg.vbo);
        glBufferData(GL_ARRAY_BUFFER,
                     static_cast<GLsizeiptr>(verts.size() * sizeof(b166::client::MeshVertex)),
                     verts.data(), GL_STATIC_DRAW);
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(b166::client::MeshVertex), reinterpret_cast<void*>(0));
        glEnableVertexAttribArray(1);
        glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, sizeof(b166::client::MeshVertex), reinterpret_cast<void*>(12));
        glEnableVertexAttribArray(2);
        glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, sizeof(b166::client::MeshVertex), reinterpret_cast<void*>(20));
        glBindVertexArray(0);
        cg.vertCount = static_cast<GLsizei>(verts.size());
        cg.dirty = false;
    };

    // Wireframe buffer for selected block outline & crosshair.
    GLuint lineVao = 0, lineVbo = 0;
    glGenVertexArrays(1, &lineVao);
    glGenBuffers(1, &lineVbo);

    // Spawn player on solid surface near (8, *, 8).
    double px = 8.5, pz = 8.5;
    double py = 80.0;
    for (b166::i32 y = 126; y >= 1; --y) {
        if (isSolid(8, y, 8)) { py = static_cast<double>(y + 1); break; }
    }
    double vx = 0.0, vy = 0.0, vz = 0.0;
    bool onGround = false;
    bool flyMode = false;
    float yaw = 0.0f, pitch = -0.25f;

    constexpr std::array<b166::i32, 9> kHotbar = {
        b166::Block::COBBLESTONE, b166::Block::PLANKS, b166::Block::DIRT,
        b166::Block::STONE, b166::Block::SAND, b166::Block::LOG,
        b166::Block::GLASS, b166::Block::BRICK, b166::Block::GLOWSTONE
    };
    int selectedSlot = 0;

    auto collides = [&](double x, double y, double z) -> bool {
        constexpr double hw = 0.3;
        constexpr double h = 1.8;
        b166::i32 x0 = b166::MathHelper::floor_double(x - hw);
        b166::i32 x1 = b166::MathHelper::floor_double(x + hw);
        b166::i32 y0 = b166::MathHelper::floor_double(y);
        b166::i32 y1 = b166::MathHelper::floor_double(y + h - 0.01);
        b166::i32 z0 = b166::MathHelper::floor_double(z - hw);
        b166::i32 z1 = b166::MathHelper::floor_double(z + hw);
        for (b166::i32 bx = x0; bx <= x1; ++bx)
            for (b166::i32 by = y0; by <= y1; ++by)
                for (b166::i32 bz = z0; bz <= z1; ++bz)
                    if (isSolid(bx, by, bz)) return true;
        return false;
    };

    auto raycast = [&](double ox, double oy, double oz, double dx, double dy, double dz) -> HitBlock {
        HitBlock hit;
        b166::i32 lx = b166::MathHelper::floor_double(ox);
        b166::i32 ly = b166::MathHelper::floor_double(oy);
        b166::i32 lz = b166::MathHelper::floor_double(oz);
        for (double t = 0.0; t <= 5.0; t += 0.04) {
            b166::i32 bx = b166::MathHelper::floor_double(ox + dx * t);
            b166::i32 by = b166::MathHelper::floor_double(oy + dy * t);
            b166::i32 bz = b166::MathHelper::floor_double(oz + dz * t);
            b166::i32 id = getBlock(bx, by, bz);
            if (id != b166::Block::AIR && id != b166::Block::WATER_STILL && id != b166::Block::WATER_MOVING) {
                hit.valid = true;
                hit.bx = bx; hit.by = by; hit.bz = bz;
                hit.px = lx; hit.py = ly; hit.pz = lz;
                return hit;
            }
            lx = bx; ly = by; lz = bz;
        }
        return hit;
    };

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_CULL_FACE);

    const GLint uWorldMVP = worldShader.uniformLocation("uMVP");
    const GLint uWorldTex = worldShader.uniformLocation("uTexture");
    const GLint uWorldFog = worldShader.uniformLocation("uFogColor");
    const GLint uFlatMVP  = flatShader.uniformLocation("uMVP");
    const GLint uFlatCol  = flatShader.uniformLocation("uColor");

    Uint64 lastMs = SDL_GetTicks64();
    double tickAccum = 0.0;
    bool running = true;

    while (running) {
        Uint64 now = SDL_GetTicks64();
        double dt = static_cast<double>(now - lastMs) * 0.001;
        lastMs = now;
        if (dt > 0.1) dt = 0.1;

        float fx = std::cos(pitch) * std::sin(yaw);
        float fy = std::sin(pitch);
        float fz = -std::cos(pitch) * std::cos(yaw);
        HitBlock hit = raycast(px, py + 1.62, pz, fx, fy, fz);

        SDL_Event ev;
        while (SDL_PollEvent(&ev)) {
            if (ev.type == SDL_QUIT) running = false;
            else if (ev.type == SDL_KEYDOWN) {
                auto sym = ev.key.keysym.sym;
                if (sym == SDLK_ESCAPE) running = false;
                else if (sym == SDLK_f) flyMode = !flyMode;
                else if (sym >= SDLK_1 && sym <= SDLK_9) selectedSlot = sym - SDLK_1;
            } else if (ev.type == SDL_MOUSEMOTION) {
                yaw += static_cast<float>(ev.motion.xrel) * 0.0025f;
                pitch -= static_cast<float>(ev.motion.yrel) * 0.0025f;
                if (pitch > 1.55f) pitch = 1.55f;
                if (pitch < -1.55f) pitch = -1.55f;
            } else if (ev.type == SDL_MOUSEBUTTONDOWN && hit.valid) {
                if (ev.button.button == SDL_BUTTON_LEFT) {
                    setBlock(hit.bx, hit.by, hit.bz, b166::Block::AIR);
                } else if (ev.button.button == SDL_BUTTON_RIGHT) {
                    b166::i32 old = getBlock(hit.px, hit.py, hit.pz);
                    setBlock(hit.px, hit.py, hit.pz, kHotbar[static_cast<std::size_t>(selectedSlot)]);
                    if (collides(px, py, pz)) setBlock(hit.px, hit.py, hit.pz, old);
                }
            }
        }

        // Fixed 20 TPS Beta 1.6.6 player physics loop.
        tickAccum += dt;
        const Uint8* keys = SDL_GetKeyboardState(nullptr);
        while (tickAccum >= 0.05) {
            tickAccum -= 0.05;
            double fwd = (keys[SDL_SCANCODE_W] ? 1.0 : 0.0) - (keys[SDL_SCANCODE_S] ? 1.0 : 0.0);
            double strafe = (keys[SDL_SCANCODE_D] ? 1.0 : 0.0) - (keys[SDL_SCANCODE_A] ? 1.0 : 0.0);
            double sy = std::sin(yaw), cy = std::cos(yaw);
            double moveX = sy * fwd + cy * strafe;
            double moveZ = -cy * fwd + sy * strafe;
            double mlen = std::sqrt(moveX * moveX + moveZ * moveZ);
            if (mlen > 1.0) { moveX /= mlen; moveZ /= mlen; }

            if (flyMode) {
                px += moveX * 0.45;
                pz += moveZ * 0.45;
                if (keys[SDL_SCANCODE_SPACE]) py += 0.45;
                if (keys[SDL_SCANCODE_LSHIFT]) py -= 0.45;
                vy = 0.0;
            } else {
                double speed = onGround ? 0.215 : 0.05;
                vx = vx * (onGround ? 0.546 : 0.91) + moveX * speed * (onGround ? 0.45 : 0.4);
                vz = vz * (onGround ? 0.546 : 0.91) + moveZ * speed * (onGround ? 0.45 : 0.4);
                if (onGround && keys[SDL_SCANCODE_SPACE]) {
                    vy = 0.42;
                    onGround = false;
                }
                vy = (vy - 0.08) * 0.98;

                if (!collides(px + vx, py, pz)) px += vx; else vx = 0.0;
                if (!collides(px, py, pz + vz)) pz += vz; else vz = 0.0;
                if (!collides(px, py + vy, pz)) { py += vy; onGround = false; }
                else {
                    if (vy < 0.0) onGround = true;
                    vy = 0.0;
                }
            }
        }

        // Rebuild any dirty chunks.
        for (auto& [_, cg] : chunks) {
            if (cg.dirty) uploadChunk(cg);
        }

        SDL_GetWindowSize(window, &width, &height);
        glViewport(0, 0, width, height);
        glClearColor(0.52f, 0.72f, 0.99f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        float aspect = height > 0 ? static_cast<float>(width) / static_cast<float>(height) : 1.0f;
        Mat4 mvp = mulMat4(perspective(1.2217f, aspect, 0.05f, 256.0f),
                           lookDir(static_cast<float>(px), static_cast<float>(py + 1.62), static_cast<float>(pz), fx, fy, fz));

        worldShader.use();
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, terrainTex);
        glUniform1i(uWorldTex, 0);
        glUniformMatrix4fv(uWorldMVP, 1, GL_FALSE, mvp.data());
        glUniform3f(uWorldFog, 0.52f, 0.72f, 0.99f);

        for (const auto& [_, cg] : chunks) {
            if (cg.vertCount > 0) {
                glBindVertexArray(cg.vao);
                glDrawArrays(GL_TRIANGLES, 0, cg.vertCount);
            }
        }

        // Block selection outline.
        flatShader.use();
        if (hit.valid) {
            float x0 = static_cast<float>(hit.bx) - 0.002f, y0 = static_cast<float>(hit.by) - 0.002f, z0 = static_cast<float>(hit.bz) - 0.002f;
            float x1 = x0 + 1.004f, y1 = y0 + 1.004f, z1 = z0 + 1.004f;
            float lines[] = {
                x0,y0,z0, x1,y0,z0,  x1,y0,z0, x1,y0,z1,  x1,y0,z1, x0,y0,z1,  x0,y0,z1, x0,y0,z0,
                x0,y1,z0, x1,y1,z0,  x1,y1,z0, x1,y1,z1,  x1,y1,z1, x0,y1,z1,  x0,y1,z1, x0,y1,z0,
                x0,y0,z0, x0,y1,z0,  x1,y0,z0, x1,y1,z0,  x1,y0,z1, x1,y1,z1,  x0,y0,z1, x0,y1,z1
            };
            glUniformMatrix4fv(uFlatMVP, 1, GL_FALSE, mvp.data());
            glUniform4f(uFlatCol, 0.0f, 0.0f, 0.0f, 0.65f);
            glBindVertexArray(lineVao);
            glBindBuffer(GL_ARRAY_BUFFER, lineVbo);
            glBufferData(GL_ARRAY_BUFFER, sizeof(lines), lines, GL_STREAM_DRAW);
            glEnableVertexAttribArray(0);
            glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 12, nullptr);
            glDrawArrays(GL_LINES, 0, 24);
        }

        // Simple center crosshair in NDC space.
        Mat4 ident{}; ident[0] = ident[5] = ident[10] = ident[15] = 1.0f;
        float ch = 0.025f;
        float cross[] = { -ch / aspect, 0, 0,  ch / aspect, 0, 0,  0, -ch, 0,  0, ch, 0 };
        glDisable(GL_DEPTH_TEST);
        glUniformMatrix4fv(uFlatMVP, 1, GL_FALSE, ident.data());
        glUniform4f(uFlatCol, 1.0f, 1.0f, 1.0f, 0.85f);
        glBindVertexArray(lineVao);
        glBindBuffer(GL_ARRAY_BUFFER, lineVbo);
        glBufferData(GL_ARRAY_BUFFER, sizeof(cross), cross, GL_STREAM_DRAW);
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 12, nullptr);
        glDrawArrays(GL_LINES, 0, 4);
        glEnable(GL_DEPTH_TEST);

        SDL_GL_SwapWindow(window);
    }

    for (auto& [_, cg] : chunks) {
        if (cg.vbo) glDeleteBuffers(1, &cg.vbo);
        if (cg.vao) glDeleteVertexArrays(1, &cg.vao);
    }
    glDeleteBuffers(1, &lineVbo);
    glDeleteVertexArrays(1, &lineVao);
    if (terrainTex) glDeleteTextures(1, &terrainTex);
    SDL_GL_DeleteContext(glCtx);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}
