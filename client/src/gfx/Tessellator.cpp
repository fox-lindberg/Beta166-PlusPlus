// File: Tessellator.cpp
// Role: Indexed quad-to-triangle OpenGL 3.3 Core vertex batcher matching Beta 1.6.6 API.
#define GL_GLEXT_PROTOTYPES
#include "b166/client/gfx/Tessellator.hpp"

#include <GL/gl.h>
#include <GL/glext.h>

#include <algorithm>
#include <cstddef>

namespace b166::client {

Tessellator::~Tessellator() {
    if (ebo_) glDeleteBuffers(1, &ebo_);
    if (vbo_) glDeleteBuffers(1, &vbo_);
    if (vao_) glDeleteVertexArrays(1, &vao_);
}

void Tessellator::ensureGLBuffers() {
    if (vao_ != 0) return;
    glGenVertexArrays(1, &vao_);
    glGenBuffers(1, &vbo_);
    glGenBuffers(1, &ebo_);

    glBindVertexArray(vao_);
    glBindBuffer(GL_ARRAY_BUFFER, vbo_);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo_);

    // Position (vec3)
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), reinterpret_cast<void*>(offsetof(Vertex, x)));
    // UV (vec2)
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), reinterpret_cast<void*>(offsetof(Vertex, u)));
    // Color (normalized u8 vec4)
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 4, GL_UNSIGNED_BYTE, GL_TRUE, sizeof(Vertex), reinterpret_cast<void*>(offsetof(Vertex, r)));
    glBindVertexArray(0);
}

void Tessellator::startDrawingQuads() {
    reset();
    isDrawing_ = true;
}

void Tessellator::setColorRGBA_F(float r, float g, float b, float a) noexcept {
    auto clampByte = [](float v) -> u8 {
        float c = std::clamp(v, 0.0f, 1.0f);
        return static_cast<u8>(c * 255.0f);
    };
    colorR_ = clampByte(r);
    colorG_ = clampByte(g);
    colorB_ = clampByte(b);
    colorA_ = clampByte(a);
    hasColor_ = true;
}

void Tessellator::setColorOpaque_I(i32 rgb) noexcept {
    colorR_ = static_cast<u8>((rgb >> 16) & 0xFF);
    colorG_ = static_cast<u8>((rgb >> 8) & 0xFF);
    colorB_ = static_cast<u8>(rgb & 0xFF);
    colorA_ = 255;
    hasColor_ = true;
}

void Tessellator::setTranslation(double x, double y, double z) noexcept {
    xOffset_ = x;
    yOffset_ = y;
    zOffset_ = z;
}

void Tessellator::addVertexWithUV(double x, double y, double z, double u, double v) {
    curU_ = u;
    curV_ = v;
    addVertex(x, y, z);
}

void Tessellator::addVertex(double x, double y, double z) {
    Vertex vtx;
    vtx.x = static_cast<float>(x + xOffset_);
    vtx.y = static_cast<float>(y + yOffset_);
    vtx.z = static_cast<float>(z + zOffset_);
    vtx.u = static_cast<float>(curU_);
    vtx.v = static_cast<float>(curV_);
    vtx.r = hasColor_ ? colorR_ : 255;
    vtx.g = hasColor_ ? colorG_ : 255;
    vtx.b = hasColor_ ? colorB_ : 255;
    vtx.a = hasColor_ ? colorA_ : 255;
    vertices_.push_back(vtx);

    // Every 4 vertices emit 2 triangles: (0,1,2) and (0,2,3).
    if ((vertices_.size() % 4) == 0) {
        u32 base = static_cast<u32>(vertices_.size() - 4);
        indices_.push_back(base + 0);
        indices_.push_back(base + 1);
        indices_.push_back(base + 2);
        indices_.push_back(base + 0);
        indices_.push_back(base + 2);
        indices_.push_back(base + 3);
    }
}

void Tessellator::draw() {
    if (!isDrawing_ || indices_.empty()) {
        reset();
        return;
    }

    ensureGLBuffers();
    glBindVertexArray(vao_);
    glBindBuffer(GL_ARRAY_BUFFER, vbo_);
    glBufferData(GL_ARRAY_BUFFER,
                 static_cast<GLsizeiptr>(vertices_.size() * sizeof(Vertex)),
                 vertices_.data(),
                 GL_STREAM_DRAW);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo_);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER,
                 static_cast<GLsizeiptr>(indices_.size() * sizeof(u32)),
                 indices_.data(),
                 GL_STREAM_DRAW);
    glDrawElements(GL_TRIANGLES, static_cast<GLsizei>(indices_.size()), GL_UNSIGNED_INT, nullptr);
    glBindVertexArray(0);
    reset();
}

void Tessellator::reset() noexcept {
    vertices_.clear();
    indices_.clear();
    colorR_ = colorG_ = colorB_ = colorA_ = 255;
    isDrawing_ = false;
    hasColor_ = true;
}

} // namespace b166::client
