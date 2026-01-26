#pragma once
#include <vector>
#include <cstdint>
#include <cmath>
#include "DataTypes.h"

namespace voxprint {
namespace voxel {

using ::voxprint::Vec3;

struct VoxelGrid3D {
    int nx{}, ny{}, nz{};
    double pitch{};
    Vec3 origin{};
    std::vector<uint8_t> occ; // 0/1 occupancy, size = nx*ny*nz

    inline int idx(int i,int j,int k) const { return (k*ny + j)*nx + i; }

    inline int worldToI(double x) const { return (int)floor((x - origin.x)/pitch); }
    inline int worldToJ(double y) const { return (int)floor((y - origin.y)/pitch); }
    inline int worldToK(double z) const { return (int)floor((z - origin.z)/pitch); }

    inline double iToX(int i) const { return origin.x + (i + 0.5)*pitch; }
    inline double jToY(int j) const { return origin.y + (j + 0.5)*pitch; }
    inline double kToZ(int k) const { return origin.z + (k + 0.5)*pitch; }

	// used in Slicing classes ** this needs to be re calculated after voxelization
    double layerHeight = 0.4;
    double minHeight;
    double maxHeight;
    int numLayers;

	// Recalculate slicing parameters
    void recalcSlicingParams()
    {
        minHeight = origin.z;
        maxHeight = kToZ(nz - 1);
        numLayers = static_cast<int>(std::floor((maxHeight - minHeight) / layerHeight)) + 1;
	}
};

} // namespace voxel
} // namespace voxprint
