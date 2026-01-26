#pragma once

#include <vector>
#include "Infill.h"
#include "Settings.h"

namespace voxprint::slice {

    using voxprint::voxel::VoxelGrid3D;
    using voxprint::Vec3;
    using voxprint::toolpath::Settings;

    // Derived class implementing the rectilinear infill pattern
    class RectilinearInfill : public Infill
    {
    public:
        // Returns per-layer groups of lines: rectilinear[layer][line][point]
        // Now takes precomputed per-layer infillArea (vec) instead of SliceVariables.
        std::vector<std::vector<std::vector<Vec3>>> GetRectilinear(const VoxelGrid3D& grid,
                                                                   const std::vector<std::vector<Vec3>>& infillArea,
                                                                   const Settings& settings) const;
    };

} // namespace voxprint::slice
