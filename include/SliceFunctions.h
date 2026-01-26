#pragma once

#ifndef SLICEFUNCTIONS_H
#define SLICEFUNCTIONS_H

#include <vector>
#include "VoxelTypes.h"
#include "DataTypes.h"

namespace voxprint::slice {

	using namespace voxprint::voxel;
	using vec = std::vector<std::vector<Vec3>>;

	// Helper functions
	bool is_inside(const VoxelGrid3D& grid, int i, int j, int k);
	bool is_occupied(const VoxelGrid3D& grid, int i, int j, int k);

	// put GetSlices as a free function in the namespace so it can be accessed from other translation units
	vec GetSlices(const VoxelGrid3D& grid);

} // namespace voxprint::slice

#endif