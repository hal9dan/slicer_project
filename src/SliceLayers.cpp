#include <vector>
#include <iostream>
#include <cmath>

#include "VoxelTypes.h"
#include "DataTypes.h"
#include "SliceFunctions.h"

namespace voxprint::slice {

	using namespace voxprint::voxel;
	using vec = std::vector<std::vector<Vec3>>;

    // Helper functions implementation
	bool is_inside(const VoxelGrid3D& grid, int i, int j, int k) {
		return i >= 0 && i < grid.nx &&
		       j >= 0 && j < grid.ny &&
		       k >= 0 && k < grid.nz;
	}

	bool is_occupied(const VoxelGrid3D& grid, int i, int j, int k) {
		return is_inside(grid, i, j, k) && grid.occ[grid.idx(i, j, k)] != 0;
	}

	// Generate slices from the voxel file, returning a vec
	vec GetSlices(const VoxelGrid3D& grid)
	{
		vec slices(grid.numLayers);
		int errorCount = 0;

		for (int k = 0; k < grid.nz; ++k)
		{
			const double worldZ = grid.kToZ(k);
            // Calculate which slice layer this voxel belongs to
			int index = static_cast<int>(std::floor((worldZ - grid.origin.z) / grid.layerHeight));
			
			// Check index bounds
			if (index < 0 || index >= grid.numLayers)
			{
				++errorCount;
				continue;
			}

			for (int j = 0; j < grid.ny; ++j)
			{
				for (int i = 0; i < grid.nx; ++i)
				{
					if (grid.occ[grid.idx(i, j, k)] == 1)
					{
                        // Store voxel index as Vec3 (double)
						slices[index].push_back(Vec3{static_cast<double>(i), static_cast<double>(j), static_cast<double>(k)});
					}
				}
			}
		}

		// Inform user if errors were detected
		if (errorCount > 0)
		{
			std::cout << errorCount << " slice layers skipped due to indexing errors. Geometry may be incomplete.\n";
		}

		return slices;
	}

} // namespace voxprint::slice