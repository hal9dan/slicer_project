/************************************************************
 * Author: Chenxi Lyu (ID 55464473)
 * File: PointCloudRenderer.cpp - OpenGL based point cloud rendering
 * Compilation: CMake, C++20
 * Dependencies: GLEW, GLM
 ************************************************************/
// Includes 
#include "PointCloudRenderer.h"

#include <cmath>
#include <algorithm>
#include "ErrorHandling.h"   

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

// For renderer on GPU, using float (32-bit) to save memory
namespace voxprint::view
{

constexpr float Pi = 3.14159265358979323846f;

PointCloudRenderer::PointCloudRenderer(const std::string& shaderPath)
{
    // Create Shader 
    m_shader = std::make_unique<Shader>(shaderPath);

    // Create VAO + VBO
    glGenVertexArrays(1, &m_vao);
    glGenBuffers(1, &m_vbo);
}

PointCloudRenderer::~PointCloudRenderer()
{
    if (m_vbo) glDeleteBuffers(1, &m_vbo);
    if (m_vao) glDeleteVertexArrays(1, &m_vao);
}

void PointCloudRenderer::updateFromGrid(const voxel::VoxelGrid3D& grid, int slice_k)
{
    // No valid grid
    if (grid.nx <= 0 || grid.ny <= 0 || grid.nz <= 0) {
        m_count = 0;
        return;
    }

    // Clamp slice index
    if (slice_k >= grid.nz) slice_k = grid.nz - 1;
    if (slice_k < -1)       slice_k = -1;

    std::vector<float> positions;
    buildVoxelPoints(grid, slice_k, positions);
    normalizePositions(positions);
    upload(positions);
}

void PointCloudRenderer::setAngles(float angleX_deg, float angleY_deg)
{
    m_angleX = angleX_deg;
    m_angleY = angleY_deg;
}

void PointCloudRenderer::setColor(float r, float g, float b, float a)
{
    m_color[0] = r; m_color[1] = g; m_color[2] = b; m_color[3] = a;
}

void PointCloudRenderer::updateFromPoints(const std::vector<voxprint::Vec3>& points)
{
    std::vector<float> positions;
    positions.reserve(points.size() * 3);
    for (const auto& p : points) {
        positions.push_back(static_cast<float>(p.x));
        positions.push_back(static_cast<float>(p.y));
        positions.push_back(static_cast<float>(p.z));
    }
    normalizePositions(positions);
    upload(positions);
}

void PointCloudRenderer::draw() const
{
    if (m_count <= 0 || !m_shader)
        return;

    glm::mat4 I(1.0f);
    glm::mat4 Rx = glm::rotate(I, glm::radians(m_angleX), glm::vec3(1.f, 0.f, 0.f));
    glm::mat4 Ry = glm::rotate(I, glm::radians(m_angleY), glm::vec3(0.f, 1.f, 0.f));

    glm::mat4 mvp = Ry * Rx;   // create model-view-projection(rotation) matrix   

    m_shader->Bind();
    m_shader->SetUniformMat4f("uMVP", mvp); 
    m_shader->SetUniform14f("uColor", m_color[0], m_color[1], m_color[2], m_color[3]);

    GLCall(glBindVertexArray(m_vao)); // bind VAO
    GLCall(glDrawArrays(GL_POINTS, 0, m_count)); // draw points
    GLCall(glBindVertexArray(0)); // unbind VAO

    m_shader->Unbind();
}

// private helpers

void PointCloudRenderer::buildVoxelPoints(const voxel::VoxelGrid3D& grid,
                                          int slice_k,
                                          std::vector<float>& out_positions)
{
    out_positions.clear();

    if (grid.nx <= 0 || grid.ny <= 0 || grid.nz <= 0) return;

    // clamp slice_k: -1 = all slices, 0..nz-1 = single slice
    if (slice_k < -1) slice_k = -1;
    if (slice_k >= grid.nz) slice_k = grid.nz - 1;

    for (long long k = 0; k < grid.nz; ++k) {
        if (slice_k >= 0 && k != slice_k) continue;
        for (long long j = 0; j < grid.ny; ++j) {
            for (long long i = 0; i < grid.nx; ++i) {
                if (!grid.occ[grid.idx(i, j, k)]) continue;
                float x = static_cast<float>(grid.iToX(i));
                float y = static_cast<float>(grid.jToY(j));
                float z = static_cast<float>(grid.kToZ(k));     // grid.kToz() using double internally
                out_positions.push_back(x);
                out_positions.push_back(y);
                out_positions.push_back(z);
            }
        }
    }
}

PointCloudRenderer::Bounds
PointCloudRenderer::computeBounds(const std::vector<float>& pos)
{
    Bounds b;
    b.minx = b.miny = b.minz =  1e30;
    b.maxx = b.maxy = b.maxz = -1e30;

    for (size_t i = 0; i + 2 < pos.size(); i += 3) {
        float x = pos[i];
        float y = pos[i + 1];
        float z = pos[i + 2];

        b.minx = std::min(b.minx, x);
        b.miny = std::min(b.miny, y);
        b.minz = std::min(b.minz, z);

        b.maxx = std::max(b.maxx, x);
        b.maxy = std::max(b.maxy, y);
        b.maxz = std::max(b.maxz, z);
    }
    return b;
}

void PointCloudRenderer::normalizePositions(std::vector<float>& pos)
{
    if (pos.empty()) return;

    Bounds b;
    if (m_useCustomBounds) {
        b = m_customBounds;
    } else {
        b = computeBounds(pos);
    }

    float cx = 0.5f * (b.minx + b.maxx);
    float cy = 0.5f * (b.miny + b.maxy);
    float cz = 0.5f * (b.minz + b.maxz);

    float sx = b.maxx - b.minx;
    float sy = b.maxy - b.miny;
    float sz = b.maxz - b.minz;

    float scale = std::max({ sx, sy, sz });
    if (scale < 1e-9f) scale = 1.0f;

    for (size_t i = 0; i + 2 < pos.size(); i += 3) {
        pos[i    ] = (pos[i    ] - cx) / scale * 2.0f;
        pos[i + 1] = (pos[i + 1] - cy) / scale * 2.0f;
        pos[i + 2] = (pos[i + 2] - cz) / scale * 2.0f;
    }
}

void PointCloudRenderer::upload(const std::vector<float>& positions)
{
    m_count = static_cast<GLsizei>(positions.size() / 3);
    if (m_count <= 0) {
        m_count = 0;
        return;
    }

    GLCall(glBindVertexArray(m_vao));
    GLCall(glBindBuffer(GL_ARRAY_BUFFER, m_vbo));

    GLCall(glBufferData(GL_ARRAY_BUFFER,
                 positions.size() * sizeof(float),
                 positions.data(),
                 GL_DYNAMIC_DRAW));

    // layout(location = 0) in vec3 aPos;
    GLCall(glEnableVertexAttribArray(0));
    GLCall(glVertexAttribPointer(
        0,
        3,
        GL_FLOAT,
        GL_FALSE,
        3 * sizeof(float),
        (const void*)0
    ));

    GLCall(glBindVertexArray(0));
}

} // namespace voxprint::view
