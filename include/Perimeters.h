#pragma once

#include <vector>
#include <cstdint>
#include "VoxelTypes.h"
#include "DataTypes.h"
#include "Settings.h"

namespace voxprint::slice {

	using voxprint::voxel::VoxelGrid3D;
	using voxprint::Vec3;
	using vec = std::vector<std::vector<Vec3>>;
	using vecInt = std::vector<std::vector<uint8_t>>;

	class Perimeters
	{
	private:
		// Helper: checks if a voxel at (i,j,k) is a perimeter voxel
		// detect in the file if there are empty spaces beside the data, if yes then it's an edge
		bool PerimeterCheck(const VoxelGrid3D& grid, int i, int j, int k);

		// Helper: compute a 2D mask (nx x ny) marking perimeter voxels for a single layer.
		// returns vecInt where value 1 indicates a perimeter voxel, 0 otherwise.
		vecInt ComputePerimeterMask(const VoxelGrid3D& grid, const std::vector<Vec3>& sliceLayer,
			int layerIndex);
	public:
		// Finds the perimeter voxels in each layer without sorting which is not necessary 
		// for infill and support generation classes. Returns vec type
		vec GetEdgesGeneral(const VoxelGrid3D& grid, const vec& slices);

		// Finds the perimeter voxels in each layer as ordered runs and with sorting into groups
		// Returns per-layer groups of perimeter voxel runs: perimeters[layer][group][point]
		// extrusionWidth currently not implemented (future multiple-wall support)
		std::vector<std::vector<std::vector<Vec3>>> GetEdges(const VoxelGrid3D& grid, const vec& slices);
	};
} // namespace voxprint::slice