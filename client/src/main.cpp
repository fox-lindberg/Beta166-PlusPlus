// File: main.cpp
// Role: Interactive SDL2 + OpenGL 3.3 Core Beta 1.6.6 client rendering real generated
//       Overworld chunks with WASD/mouse-look camera and Beta sky/fog colors.
#define GL_GLEXT_PROTOTYPES
#include "b166/block/Block.hpp"
#include "b166/client/gfx/ShaderProgram.hpp"
#include "b166/client/render/ChunkMesher.hpp"
#include "b166/util/Types.hpp"
#include "b166/world/biome/WorldChunkManager.hpp"
#include "b166/world/gen/ChunkProviderGenerate.hpp"

#include <GL/gl.h>
#include <GL/glext.h>
#include <SDL2/SDL.h>

#include <array>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <string_view>
#include <vector>

namespace {
using Mat4 = std::array<float, 16>;

Mat4 mulMat4(const Mat4& a, const Mat4& b) noexcept {
    Mat4 r{};
    for (int col = 0; col < 4; ++col) {
        for (int row = 0; row < 4; ++row) {
            float sum = 0.0f;
            for (int k = 0; k < 4; ++k) sum += a[k * 4 + row] * b[col * 4 + k];
            r[col * 4 + row] = sum;
        }
    }
    return r;
}

Mat4 perspective(float fovRad, float aspect, float nearZ, float farZ) noexcept {
    float f = 1.0f / std::tan(fovRad * 0.5f);
    Mat4 m{};
    m[0]  = f / aspect;
    m[5]  = f;
    m[10] = (farZ + nearZ) / (nearZ - farZ);
    m[11] = -1.0f;
    m[14] = (2.0f * farZ * nearZ) / (nearZ - farZ);
    return m;
}

Mat4 lookDir(float ex, float ey, float ez, float fx, float fy, float fz) noexcept {
    // Up = (0, 1, 0)
    float rx = -fz, ry = 0.0f, rz = fx;
    float rlen = std::sqrt(rx * rx + rz * rz);
    if (rlen > 1e-5f) { rx /= rlen; rz /= rlen; }
    float ux = ry * fz - rz * fy;
    float uy = rz * fx - rx * fz;
    float uz = rx * fy - ry * fx;

    Mat4 m{};
    m[0] = rx;  m[4] = ry;  m[8]  = rz;  m[12] = -(rx * ex + ry * ey + rz * ez);
    m[1] = ux;  m[5] = uy;  m[9]  = uz;  m[13] = -(ux * ex + uy * ey + uz * ez);
    m[2] = -fx; m[6] = -fy; m[10] = -fz; m[14] = (fx * ex + fy * ey + fz * ez);
    m[15] = 1.0f;
    return m;
}

const char* kColorVertShader = R"GLSL(
#version 330 core
layout(location = 0) in vec3 aPos;
layout(location = 1) in vec3 aColor;
uniform mat4 uMVP;
out vec3 vColor;
out float vFogDist;
void main() {
    vec4 clip = uMVP * vec4(aPos, 1.0);
    gl_Position = clip;
    vColor = aColor;
    vFogDist = length(clip.xyz);
}
)GLSL";

const char* kColorFragShader = R"GLSL(
#version 330 core
in vec3 vColor;
in float vFogDist;
uniform vec3 uFogColor;
out vec4 FragColor;
void main() {
    float fog = clamp((96.0 - vFogDist) / 64.0, 0.0, 1.0);
    FragColor = vec4(mix(uFogColor, vColor, fog), 1.0);
}
)GLSL";
} // namespace

int main(int argc, char** argv) {
    bool headlessCheck = false;
    b166::i64 seed = 404LL;
    for (int i = 1; i < argc; ++i) {
        std::string_view arg(argv[i]);
        if (arg == "--check") headlessCheck = true;
        else if (arg == "--seed" && i + 1 < argc) seed = std::atoll(argv[++i]);
    }

    std::cout << "Minecraft Beta 1.6.6 C++ Client (Protocol v" << b166::kProtocolVersion << ")\n";
    if (headlessCheck) return 0;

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
    if (!window) {
        std::cerr << "SDL_CreateWindow failed: " << SDL_GetError() << "\n";
        SDL_Quit();
        return 1;
    }

    SDL_GLContext glCtx = SDL_GL_CreateContext(window);
    if (!glCtx) {
        std::cerr << "SDL_GL_CreateContext failed: " << SDL_GetError() << "\n";
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }
    SDL_GL_SetSwapInterval(1);
    SDL_SetRelativeMouseMode(SDL_TRUE);

    b166::client::ShaderProgram shader;
    std::string err;
    if (!shader.compile(kColorVertShader, kColorFragShader, err)) {
        std::cerr << "Shader compile failed: " << err << "\n";
        SDL_GL_DeleteContext(glCtx);
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }

    // Generate a 5x5 grid of real Beta 1.6.6 Overworld chunks around (0, 0).
    b166::Block::init();
    b166::WorldChunkManager wcm(seed);
    b166::ChunkProviderGenerate gen(seed, wcm);
    std::vector<b166::client::MeshVertex> worldVerts;
    for (b166::i32 cx = -2; cx <= 2; ++cx) {
        for (b166::i32 cz = -2; cz <= 2; ++cz) {
            b166::Chunk c = gen.provideChunk(cx, cz);
            auto m = b166::client::ChunkMesher::buildMesh(c);
            worldVerts.insert(worldVerts.end(), m.begin(), m.end());
        }
    }

    GLuint vao = 0, vbo = 0;
    glGenVertexArrays(1, &vao);
    glGenBuffers(1, &vbo);
    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER,
                 static_cast<GLsizeiptr>(worldVerts.size() * sizeof(b166::client::MeshVertex)),
                 worldVerts.data(), GL_STATIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(b166::client::MeshVertex), reinterpret_cast<void*>(0));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(b166::client::MeshVertex), reinterpret_cast<void*>(12));
    glBindVertexArray(0);

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_CULL_FACE);

    // Classic Beta 1.6.6 camera starting above spawn chunk (0, 0).
    float camX = 8.0f, camY = 92.0f, camZ = 8.0f;
    float yaw = 0.0f, pitch = -0.35f;
    Uint64 lastTicks = SDL_GetTicks64();
    const GLint uMVP = shader.uniformLocation("uMVP");
    const GLint uFog = shader.uniformLocation("uFogColor");

    bool running = true;
    while (running) {
        Uint64 now = SDL_GetTicks64();
        float dt = static_cast<float>(now - lastTicks) * 0.001f;
        lastTicks = now;

        SDL_Event ev;
        while (SDL_PollEvent(&ev)) {
            if (ev.type == SDL_QUIT) running = false;
            else if (ev.type == SDL_KEYDOWN && ev.key.keysym.sym == SDLK_ESCAPE) running = false;
            else if (ev.type == SDL_MOUSEMOTION) {
                yaw += static_cast<float>(ev.motion.xrel) * 0.0025f;
                pitch -= static_cast<float>(ev.motion.yrel) * 0.0025f;
                if (pitch > 1.55f) pitch = 1.55f;
                if (pitch < -1.55f) pitch = -1.55f;
            }
        }

        const Uint8* keys = SDL_GetKeyboardState(nullptr);
        float fx = std::cos(pitch) * std::sin(yaw);
        float fy = std::sin(pitch);
        float fz = -std::cos(pitch) * std::cos(yaw);
        float rx = -fz, rz = fx;
        float speed = 22.0f * dt;
        if (keys[SDL_SCANCODE_W]) { camX += fx * speed; camY += fy * speed; camZ += fz * speed; }
        if (keys[SDL_SCANCODE_S]) { camX -= fx * speed; camY -= fy * speed; camZ -= fz * speed; }
        if (keys[SDL_SCANCODE_D]) { camX += rx * speed; camZ += rz * speed; }
        if (keys[SDL_SCANCODE_A]) { camX -= rx * speed; camZ -= rz * speed; }
        if (keys[SDL_SCANCODE_SPACE]) camY += speed;
        if (keys[SDL_SCANCODE_LSHIFT]) camY -= speed;

        SDL_GetWindowSize(window, &width, &height);
        glViewport(0, 0, width, height);
        glClearColor(0.52f, 0.72f, 0.99f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        float aspect = height > 0 ? static_cast<float>(width) / static_cast<float>(height) : 1.0f;
        Mat4 mvp = mulMat4(perspective(1.2217f, aspect, 0.1f, 256.0f), lookDir(camX, camY, camZ, fx, fy, fz));

        shader.use();
        glUniformMatrix4fv(uMVP, 1, GL_FALSE, mvp.data());
        glUniform3f(uFog, 0.52f, 0.72f, 0.99f);
        glBindVertexArray(vao);
        glDrawArrays(GL_TRIANGLES, 0, static_cast<GLsizei>(worldVerts.size()));
        glBindVertexArray(0);

        SDL_GL_SwapWindow(window);
    }

    glDeleteBuffers(1, &vbo);
    glDeleteVertexArrays(1, &vao);
    SDL_GL_DeleteContext(glCtx);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}
