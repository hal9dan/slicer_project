#pragma once
#include <vector>
#include <cmath>
#include <cstddef>
#include <functional>

namespace voxprint {

struct Vec3 {
    double x = 0.0;
    double y = 0.0;
    double z = 0.0;

    double length() const {
        return std::sqrt(x * x + y * y + z * z);
    }
    // Vector subtraction
    Vec3 operator-(const Vec3& other) const {
        return { x - other.x, y - other.y, z - other.z };
    }
};

using LayerVoxels = std::vector<Vec3>;
using VoxelLayers = std::vector<LayerVoxels>;

struct Triangle { Vec3 v1, v2, v3; };

struct AABB {
    Vec3 min, max;
};

} // namespace voxprint
