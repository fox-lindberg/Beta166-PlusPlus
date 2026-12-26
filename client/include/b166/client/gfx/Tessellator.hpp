// File: Tessellator.hpp
// Role: Beta 1.6.6-compatible quad-to-triangle vertex batcher for OpenGL 3.3 Core.
#pragma once

#include "b166/util/Types.hpp"

#include <vector>

namespace b166::client {

struct Vertex {
    float x = 0.0f, y = 0.0f, z = 0.0f;
    float u = 0.0f, v = 0.0f;
    u8 r = 255, g = 255, b = 255, a = 255;
};

class Tessellator {
public:
    Tessellator() = default;
    ~Tessellator();

    Tessellator(const Tessellator&) = delete;
    Tessellator& operator=(const Tessellator&) = delete;

    void startDrawingQuads();
    void setColorRGBA_F(float r, float g, float b, float a = 1.0f) noexcept;
    void setColorOpaque_I(i32 rgb) noexcept;
    void setTranslation(double x, double y, double z) noexcept;
    void addVertexWithUV(double x, double y, double z, double u, double v);
    void addVertex(double x, double y, double z);

    // Uploads buffered vertices/indices to VAO/VBO/EBO and draws them with GL_TRIANGLES.
    void draw();
    void reset() noexcept;

    std::size_t vertexCount() const noexcept { return vertices_.size(); }
    std::size_t indexCount() const noexcept { return indices_.size(); }

private:
    void ensureGLBuffers();

    std::vector<Vertex> vertices_;
    std::vector<u32> indices_;
    double xOffset_ = 0.0, yOffset_ = 0.0, zOffset_ = 0.0;
    u8 colorR_ = 255, colorG_ = 255, colorB_ = 255, colorA_ = 255;
    double curU_ = 0.0, curV_ = 0.0;
    bool isDrawing_ = false;
    bool hasColor_ = true;

    u32 vao_ = 0;
    u32 vbo_ = 0;
    u32 ebo_ = 0;
};

} // namespace b166::client
