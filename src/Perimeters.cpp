#include "Perimeters.h"
#include <queue>

namespace voxprint::slice {

	using namespace voxprint::voxel;

	bool Perimeters::PerimeterCheck(const VoxelGrid3D& grid, int i, int j, int k)
{
		if ((i + 1 < grid.nx && grid.occ[grid.idx(i + 1, j, k)] == 0) ||
			(i - 1 >= 0 && grid.occ[grid.idx(i - 1, j, k)] == 0) ||
			(j + 1 < grid.ny && grid.occ[grid.idx(i, j + 1, k)] == 0) ||
			(j - 1 >= 0 && grid.occ[grid.idx(i, j - 1, k)] == 0))
		{
			return true;
		}
		return false;
	}
	
	vecInt Perimeters::ComputePerimeterMask(const VoxelGrid3D& grid, const std::vector<Vec3>& sliceLayer,
		int layerIndex)
	{
		(void)layerIndex; // parameter kept for interface consistency, but not used
		vecInt isPerim(grid.nx, std::vector<uint8_t>(grid.ny, 0));

		// mark voxels from the slice that satisfy the perimeter condition
		for (const Vec3& v : sliceLayer) {
			int i = static_cast<int>(v.x);
			int j = static_cast<int>(v.y);
			int voxelK = static_cast<int>(v.z);  // use actual voxel Z coordinate from the Vec3

			if (i < 0 || i >= grid.nx || j < 0 || j >= grid.ny) continue;

			if (PerimeterCheck(grid, i, j, voxelK))
			{
				isPerim[i][j] = 1;
			}
		}

		return isPerim;
	}

	vec Perimeters::GetEdgesGeneral(const VoxelGrid3D& grid, const vec& slices)
		{
		vec perimeters(grid.numLayers);

		for (int layerIdx = 0; layerIdx < grid.numLayers; layerIdx++)
		{
			for (size_t indexInLayer = 0; indexInLayer < slices[layerIdx].size(); indexInLayer++)
			{
				Vec3 current = slices[layerIdx][indexInLayer];
				int i = static_cast<int>(current.x);
				int j = static_cast<int>(current.y);
				int voxelK = static_cast<int>(current.z);  // voxel grid k coordinate

				if (PerimeterCheck(grid, i, j, voxelK))
				{
					perimeters[layerIdx].push_back(current);
				}
			}
		}

	return perimeters;
}

	std::vector<std::vector<std::vector<Vec3>>> Perimeters::GetEdges(const VoxelGrid3D& grid, const vec& slices)
	{
		// define new perimeter groups: outer index = layer, inner = groups
		std::vector<std::vector<std::vector<Vec3>>> perimeters(grid.numLayers);

		// temporary 2D masks and visited flags per layer
		for (int layerIdx = 0; layerIdx < grid.numLayers; layerIdx++)
		{
			// compute isPerim mask using helper
			vecInt isPerim = ComputePerimeterMask(grid, slices[layerIdx], layerIdx);

			// Build a map from (i,j) to voxel Z coordinate for this layer
			std::vector<std::vector<double>> voxelZMap(grid.nx, std::vector<double>(grid.ny, -1.0));
			for (const Vec3& v : slices[layerIdx]) {
				int i = static_cast<int>(v.x);
				int j = static_cast<int>(v.y);
				if (i >= 0 && i < grid.nx && j >= 0 && j < grid.ny) {
					if (voxelZMap[i][j] < 0) {  // store first occurrence
						voxelZMap[i][j] = v.z;
					}
				}
			}

			// visited mask (i.e. visited as a neighbour of a checked perimeter)
			vecInt visited(grid.nx, std::vector<uint8_t>(grid.ny, 0));

			// 4-neighbor offsets
			const int di[4] = { 1, -1, 0, 0 };
			const int dj[4] = { 0, 0, 1, -1 };

			for (int i = 0; i < grid.nx; ++i) {
				for (int j = 0; j < grid.ny; ++j) {
					// First find a point that is marked as a perimeter in previous step
					if (!isPerim[i][j] || visited[i][j]) continue;
					if (voxelZMap[i][j] < 0) continue;  // skip if no voxel Z found

					// Breadth-First Search queue to collect connected perimeters
					std::vector<Vec3> group;
					std::queue<std::pair<int, int>> q;
					q.push({ i,j });
					visited[i][j] = 1;

					while (!q.empty()) {
						// Follow a "check if neighbour is also perimeter" algorithm until one perimeter round 
						// is finished
						auto p = q.front(); q.pop();
						int ci = p.first;
						int cj = p.second;
						double voxelZ = voxelZMap[ci][cj];
						group.push_back(Vec3(static_cast<double>(ci), static_cast<double>(cj), voxelZ));

						for (int n = 0; n < 4; ++n) {
							int ni = ci + di[n];
							int nj = cj + dj[n];
							if (ni >= 0 && ni < grid.nx && nj >= 0 && nj < grid.ny) {
								if (isPerim[ni][nj] && !visited[ni][nj] && voxelZMap[ni][nj] >= 0) {
									visited[ni][nj] = 1;
									q.push({ ni,nj });
								}
							}
						}
					}

					// push the connected run (group) if non-empty
					if (!group.empty()) {
						perimeters[layerIdx].push_back(std::move(group));
					}
				}
			}
		}

		return perimeters;
	}

} // namespace voxprint::slice