#pragma once

#include <vector>
#include <memory>
#include <string>

#include <GL/glew.h>              
#include "VoxelTypes.h"    
#include "Shader.h"             

namespace voxprint::view {

// Simple point-cloud renderer for voxel centers.
class PointCloudRenderer
{
public:
    explicit PointCloudRenderer(
        const std::string& shaderPath = "res/shaders/PointCloud.shader");

    ~PointCloudRenderer();

    // Build a point cloud from the given voxel grid and upload it to GPU.
    void updateFromGrid(const voxel::VoxelGrid3D& grid, int slice_k);

    // Set X/Y rotation angles (degrees) for the simple model-view transform.
    void setAngles(float angleX_deg, float angleY_deg);

    void draw() const;

    // Set the color (r,g,b,a) for the point cloud
    void setColor(float r, float g, float b, float a);

    // Update point cloud from explicit list of points (world coordinates)
    void updateFromPoints(const std::vector<voxprint::Vec3>& points);

    // Override auto-normalization with custom bounds (useful for multiple renderers sharing space)
    void setCustomBounds(float minx, float miny, float minz, float maxx, float maxy, float maxz) {
        m_customBounds = {minx, miny, minz, maxx, maxy, maxz};
        m_useCustomBounds = true;
    }

    void clearCustomBounds() {
        m_useCustomBounds = false;
    }

private:
    // Local helper types / functions 
    struct Bounds {
        float minx, miny, minz;
        float maxx, maxy, maxz;
    };

    // Collect xyz positions from occupied voxels into out_positions.
    static void buildVoxelPoints(const voxel::VoxelGrid3D& grid,
                                 int slice_k,
                                 std::vector<float>& out_positions);
    
    // Compute bounding box of a flat xyz array.
    static Bounds computeBounds(const std::vector<float>& pos);

    // Normalize positions into roughly [-1,1]^3 for viewing.
    void normalizePositions(std::vector<float>& pos);

    // Upload current positions to GPU.
    void upload(const std::vector<float>& positions);

private:
    GLuint  m_vao   = 0;
    GLuint  m_vbo   = 0;
    GLsizei m_count = 0;       // number of points to draw

    bool   m_useCustomBounds = false;
    Bounds m_customBounds;

    float m_angleX = 35.0f;
    float m_angleY = 45.0f;
    float m_color[4] = { 0.9f, 0.4f, 0.2f, 1.0f }; // Default orange

    std::unique_ptr<Shader> m_shader;
};

} // namespace voxprint::view
