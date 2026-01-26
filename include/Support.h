#pragma once

#include <vector>
#include "VoxelTypes.h"
#include "DataTypes.h"
#include "Settings.h"

namespace voxprint::slice {

    using voxprint::voxel::VoxelGrid3D;
    using voxprint::Vec3;
    using voxprint::toolpath::Settings;
    using vec = std::vector<std::vector<Vec3>>;

    // Support generation utilities
    class Support
    {
    public:
        // Returns true if voxel (i,j) exists in provided per-layer slice vector at layer k
        bool sliceOccupied(const vec& slice, int i, int j, int k) const;

        // Compute support voxels given grid, perimeters and slices.
        // overhangAngle in degrees, layerHeight in same units used in angle calc (world units)
        vec GetSupport(const VoxelGrid3D& grid,
                       const vec& perimeters,
                       const vec& slices,
                       const Settings& settings) const;
    };

} // namespace voxprint::slice
