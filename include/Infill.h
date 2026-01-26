#pragma once

#include <vector>
#include <unordered_set>
#include "VoxelTypes.h"
#include "DataTypes.h"

namespace voxprint::slice {

    using voxprint::voxel::VoxelGrid3D;
    using voxprint::Vec3;
    using VecLayers = std::vector <std::vector<Vec3>>;

    // Base class for infill utilities
    class Infill
    {
    public:
        // Helper types
        struct Vec3Hash {
            std::size_t operator()(const Vec3& v) const;
        };

        struct Vec3Equal {
            bool operator()(const Vec3& a, const Vec3& b) const;
        };

        // Traversal helpers (merged InfillTraverse)
        struct TraverseUp {
            void getAngle(const VoxelGrid3D& grid, int& Ymin, int& Ymax, int& sign) const;
        };
        struct TraverseDown {
            void getAngle(const VoxelGrid3D& grid, int& Ymin, int& Ymax, int& sign) const;
        };

        Infill() = default;
        virtual ~Infill() = default;

        // Extract the infill-area voxels by excluding perimeter voxels.
        // slices and perimeters are per-layer flat lists (VecLayers).
        VecLayers GetInner(const VoxelGrid3D& grid, const VecLayers& slices, const VecLayers& perimeters) const;
    };

} // namespace voxprint::slice