/************************************************************
 * File: Viewer.cpp - Visualization manager for point clouds
 * Compilation: CMake, C++20
 * Dependencies: Viewer.h, GLEW
 ************************************************************/
// Includes 
#include "Viewer.h"
#include <GL/glew.h>

Viewer::Viewer(const std::string& shaderPath) 
    : renderer(shaderPath), supportRenderer(shaderPath)
{
    supportRenderer.setColor(0.0f, 1.0f, 0.0f, 1.0f); // Green for supports
}

void Viewer::sync(Pipeline& pipeline, int sliceK) {
    bool gridDirty = pipeline.dirty_grid;
    bool supportDirty = pipeline.dirty_support;

    // Grid update
    if (gridDirty && pipeline.grid.nz > 0) {
        syncBoundsFromGrid(pipeline.grid);
        uploadGridSlice(pipeline.grid, sliceK);
        pipeline.dirty_grid = false;
    } 
    
    // Support update
    // If grid changed, bounds might change, so we re-upload supports to be safe/consistent
    if ((supportDirty || gridDirty) && pipeline.grid.nz > 0) {
       uploadSupports(pipeline.support_points);
       pipeline.dirty_support = false;
    }
}

void Viewer::draw() {
    renderer.draw();
    supportRenderer.draw();
}

void Viewer::syncBoundsFromGrid(const voxprint::voxel::VoxelGrid3D& grid) {
    if (grid.nx <= 0) return;
    
    float minx = static_cast<float>(grid.iToX(0));
    float miny = static_cast<float>(grid.jToY(0));
    float minz = static_cast<float>(grid.kToZ(0));
    float maxx = static_cast<float>(grid.iToX(grid.nx - 1));
    float maxy = static_cast<float>(grid.jToY(grid.ny - 1));
    float maxz = static_cast<float>(grid.kToZ(grid.nz - 1));

    renderer.setCustomBounds(minx, miny, minz, maxx, maxy, maxz);
    supportRenderer.setCustomBounds(minx, miny, minz, maxx, maxy, maxz);
}

void Viewer::uploadGridSlice(const voxprint::voxel::VoxelGrid3D& grid, int sliceK) {
    renderer.updateFromGrid(grid, sliceK);
}

void Viewer::uploadSupports(const std::vector<voxprint::Vec3>& pts) {
    supportRenderer.updateFromPoints(pts);
}
