// File: ShaderProgram.cpp
// Role: OpenGL 3.3 Core shader compilation and Beta 1.6.6 GLSL 330 shaders.
#define GL_GLEXT_PROTOTYPES
#include "b166/client/gfx/ShaderProgram.hpp"

#include <GL/gl.h>
#include <GL/glext.h>

#include <vector>

namespace b166::client {

namespace {
GLuint compileStage(GLenum type, const std::string& src, std::string& outError) {
    GLuint shader = glCreateShader(type);
    const char* cstr = src.c_str();
    glShaderSource(shader, 1, &cstr, nullptr);
    glCompileShader(shader);

    GLint ok = 0;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        GLint logLen = 0;
        glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &logLen);
        std::vector<char> log(static_cast<std::size_t>(logLen > 1 ? logLen : 1));
        glGetShaderInfoLog(shader, logLen, nullptr, log.data());
        outError.assign(log.data());
        glDeleteShader(shader);
        return 0;
    }
    return shader;
}
} // namespace

ShaderProgram::~ShaderProgram() {
    destroy();
}

void ShaderProgram::destroy() noexcept {
    if (programId_ != 0) {
        glDeleteProgram(programId_);
        programId_ = 0;
    }
}

bool ShaderProgram::compile(const std::string& vertexSrc, const std::string& fragmentSrc, std::string& outError) {
    destroy();
    GLuint vs = compileStage(GL_VERTEX_SHADER, vertexSrc, outError);
    if (!vs) return false;
    GLuint fs = compileStage(GL_FRAGMENT_SHADER, fragmentSrc, outError);
    if (!fs) {
        glDeleteShader(vs);
        return false;
    }

    GLuint prog = glCreateProgram();
    glAttachShader(prog, vs);
    glAttachShader(prog, fs);
    glLinkProgram(prog);
    glDeleteShader(vs);
    glDeleteShader(fs);

    GLint ok = 0;
    glGetProgramiv(prog, GL_LINK_STATUS, &ok);
    if (!ok) {
        GLint logLen = 0;
        glGetProgramiv(prog, GL_INFO_LOG_LENGTH, &logLen);
        std::vector<char> log(static_cast<std::size_t>(logLen > 1 ? logLen : 1));
        glGetProgramInfoLog(prog, logLen, nullptr, log.data());
        outError.assign(log.data());
        glDeleteProgram(prog);
        return false;
    }

    programId_ = prog;
    return true;
}

void ShaderProgram::use() const noexcept {
    glUseProgram(programId_);
}

i32 ShaderProgram::uniformLocation(const char* name) const noexcept {
    return static_cast<i32>(glGetUniformLocation(programId_, name));
}

const char* ShaderProgram::defaultVertexShader() noexcept {
    return R"GLSL(
#version 330 core
layout(location = 0) in vec3 aPos;
layout(location = 1) in vec2 aTex;
layout(location = 2) in vec4 aColor;

uniform mat4 uMVP;

out vec2 vTex;
out vec4 vColor;
out float vFogDist;

void main() {
    vec4 clip = uMVP * vec4(aPos, 1.0);
    gl_Position = clip;
    vTex = aTex;
    vColor = aColor;
    vFogDist = length(clip.xyz);
}
)GLSL";
}

const char* ShaderProgram::defaultFragmentShader() noexcept {
    return R"GLSL(
#version 330 core
in vec2 vTex;
in vec4 vColor;
in float vFogDist;

uniform sampler2D uTexture;
uniform vec4 uFogColor;
uniform float uFogStart;
uniform float uFogEnd;
uniform float uAlphaCutoff;

out vec4 FragColor;

void main() {
    vec4 tex = texture(uTexture, vTex);
    vec4 col = tex * vColor;
    if (col.a < uAlphaCutoff) discard;
    float fogFactor = clamp((uFogEnd - vFogDist) / max(uFogEnd - uFogStart, 0.0001), 0.0, 1.0);
    FragColor = vec4(mix(uFogColor.rgb, col.rgb, fogFactor), col.a);
}
)GLSL";
}

} // namespace b166::client
