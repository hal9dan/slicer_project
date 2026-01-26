#pragma once

#include "voxprint.h"
#include "PointcloudRenderer.h"

#include <vector>
#include <string>
#include <filesystem>
#include <iostream>

// Define SlicingData struct, using voxprint::VoxelLayers and voxprint::LayerVoxels from DataTypes.h        
struct SlicingData {
    bool has_grid = false;
    bool has_slices = false;
    bool has_support = false;

    // Flattened data (Layer -> Voxels)
    voxprint::VoxelLayers slices;
    voxprint::VoxelLayers perimeters_flat;

    // Grouped data (Layer -> Groups -> Voxels)
    std::vector<voxprint::VoxelLayers> perimeters_grouped;
    std::vector<voxprint::VoxelLayers> infill_voxels;
    std::vector<voxprint::VoxelLayers> supports_grouped;
};

class Pipeline {
public:
    // Core Data
    std::vector<voxprint::Triangle> tris;
    voxprint::voxel::VoxelGrid3D grid;
    voxprint::toolpath::ToolpathModel toolpath;
    voxprint::LayerVoxels support_points;
    SlicingData slice_data;
    
    // Shared settings
    voxprint::toolpath::Settings settings;

    std::string status = "Idle";

    // Dirty Flags for Rendering
    bool dirty_grid = false;
    bool dirty_support = false;
    bool dirty_toolpath = false;

    // Operations
    void loadStl(const std::string& path);
    void voxelizeAndSlice(float pitch);
    void generateSupport(float pitch);
    void generateToolpath(float pitch);
    void exportGcode(float pitch, const std::string& path);

    // Helpers
    void setStatus(const std::string& msg) { status = msg; }
};
