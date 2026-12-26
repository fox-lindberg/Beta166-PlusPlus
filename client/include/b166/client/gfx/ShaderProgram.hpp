// File: ShaderProgram.hpp
// Role: OpenGL 3.3 Core GLSL shader compiler/linker wrapper for Beta 1.6.6 rendering.
#pragma once

#include "b166/util/Types.hpp"

#include <string>

namespace b166::client {

class ShaderProgram {
public:
    ShaderProgram() noexcept = default;
    ~ShaderProgram();

    ShaderProgram(const ShaderProgram&) = delete;
    ShaderProgram& operator=(const ShaderProgram&) = delete;

    bool compile(const std::string& vertexSrc, const std::string& fragmentSrc, std::string& outError);
    void use() const noexcept;
    void destroy() noexcept;

    u32 programId() const noexcept { return programId_; }
    i32 uniformLocation(const char* name) const noexcept;

    // Built-in Beta 1.6.6 terrain shader source (alpha discard, vertex color, linear fog).
    static const char* defaultVertexShader() noexcept;
    static const char* defaultFragmentShader() noexcept;

private:
    u32 programId_ = 0;
};

} // namespace b166::client
