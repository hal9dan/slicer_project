#pragma once
#include <vector>
#include "DataTypes.h"
#include "VoxelTypes.h"

namespace voxprint::voxel {

using ::voxprint::Triangle;
using ::voxprint::AABB;
// Compute AABB
AABB ComputeAABB(const std::vector<Triangle>& tris);

// Check axis-aligned overlap (triangle AABB overlap check)
bool TriBoxOverlap(const Triangle& tri, const AABB& box);

// Triangle facets to 3d grid
VoxelGrid3D Tris2VoxelGrid(const std::vector<Triangle>& tris, double pitch);

} // namespace voxprint::voxel
