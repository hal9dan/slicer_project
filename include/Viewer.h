#pragma once

#include "PointcloudRenderer.h"
#include "VoxelTypes.h"
#include "Pipeline.h" // Access to data
#include <string>

class Viewer {
public:
    Viewer(const std::string& shaderPath = "res/shaders/PointCloud.shader");
    
    // Updates internal renderers from Pipeline data if dirty
    void sync(Pipeline& pipeline, int sliceK);
    void draw();

private:
    void syncBoundsFromGrid(const voxprint::voxel::VoxelGrid3D& grid);
    void uploadGridSlice(const voxprint::voxel::VoxelGrid3D& grid, int sliceK);
    void uploadSupports(const std::vector<voxprint::Vec3>& pts);

    voxprint::view::PointCloudRenderer renderer;
    voxprint::view::PointCloudRenderer supportRenderer;
};
