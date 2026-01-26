#define _USE_MATH_DEFINES
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <fstream>
#include <limits>
#include <stdexcept>
#include <vector>

#include "Voxelizer.h"
#include "DataTypes.h"
#include "VoxelTypes.h"

namespace voxprint::voxel {

// Check axis-aligned overlap (triangle AABB overlap check)
bool TriBoxOverlap(const Triangle& tri, const AABB& box)
{
    double triMin[3] = { std::min({tri.v1.x, tri.v2.x, tri.v3.x}),
                         std::min({tri.v1.y, tri.v2.y, tri.v3.y}),
                         std::min({tri.v1.z, tri.v2.z, tri.v3.z}) };
    double triMax[3] = { std::max({tri.v1.x, tri.v2.x, tri.v3.x}),
                         std::max({tri.v1.y, tri.v2.y, tri.v3.y}),
                         std::max({tri.v1.z, tri.v2.z, tri.v3.z}) };

    return !( triMax[0] < box.min.x || triMin[0] > box.max.x ||
              triMax[1] < box.min.y || triMin[1] > box.max.y ||
              triMax[2] < box.min.z || triMin[2] > box.max.z );
}


// Compute AABB
AABB ComputeAABB(const std::vector<Triangle>& tris)
{
    AABB box;

    // initializing
    Vec3 inf = { std::numeric_limits<double>::infinity(),
             std::numeric_limits<double>::infinity(),
             std::numeric_limits<double>::infinity()};
    box.min = inf;
    box.max = {-inf.x, -inf.y, -inf.z};

    // updating
    for (auto& t : tris) {
        for (const auto& v : {t.v1, t.v2, t.v3}) {
            box.min.x = std::min(box.min.x, v.x);
            box.min.y = std::min(box.min.y, v.y);
            box.min.z = std::min(box.min.z, v.z);
            box.max.x = std::max(box.max.x, v.x);
            box.max.y = std::max(box.max.y, v.y);
            box.max.z = std::max(box.max.z, v.z);
        }
    }
    return box;
}

// Core: voxelize
VoxelGrid3D Tris2VoxelGrid(const std::vector<Triangle>& tris, double pitch)
{
    //overall(global) AABB
    AABB aabb = ComputeAABB(tris);

    VoxelGrid3D grid;
    grid.pitch = pitch;
    //padding 
    grid.nx = static_cast<int>(std::ceil((aabb.max.x - aabb.min.x) / pitch)) + 2;
    grid.ny = static_cast<int>(std::ceil((aabb.max.y - aabb.min.y) / pitch)) + 2;
    grid.nz = static_cast<int>(std::ceil((aabb.max.z - aabb.min.z) / pitch)) + 2;
    grid.origin = {aabb.min.x - pitch, aabb.min.y - pitch, aabb.min.z - pitch};
    grid.occ.assign(static_cast<size_t>(grid.nx) * grid.ny * grid.nz, 0);

    for (const auto& tri : tris) {
        // each triangle’s local AABB in world
        AABB tb;
        tb.min = { std::min({tri.v1.x, tri.v2.x, tri.v3.x}),
                   std::min({tri.v1.y, tri.v2.y, tri.v3.y}),
                   std::min({tri.v1.z, tri.v2.z, tri.v3.z}) };
        tb.max = { std::max({tri.v1.x, tri.v2.x, tri.v3.x}),
                   std::max({tri.v1.y, tri.v2.y, tri.v3.y}),
                   std::max({tri.v1.z, tri.v2.z, tri.v3.z}) };

        // convert to voxel indices (clamp to grid)
        int i0 = std::max(0, grid.worldToI(tb.min.x));
        int j0 = std::max(0, grid.worldToJ(tb.min.y));
        int k0 = std::max(0, grid.worldToK(tb.min.z));
        int i1 = std::min(grid.nx - 1, grid.worldToI(tb.max.x));
        int j1 = std::min(grid.ny - 1, grid.worldToJ(tb.max.y));
        int k1 = std::min(grid.nz - 1, grid.worldToK(tb.max.z));

        // loop through voxel candidates
        for (int k = k0; k <= k1; ++k)
        for (int j = j0; j <= j1; ++j)
        for (int i = i0; i <= i1; ++i)
        {
            // build voxel AABB
            Vec3 cmin = { grid.origin.x + i * grid.pitch,
                          grid.origin.y + j * grid.pitch,
                          grid.origin.z + k * grid.pitch };
            Vec3 cmax = { cmin.x + grid.pitch,
                          cmin.y + grid.pitch,
                          cmin.z + grid.pitch };
            AABB voxelBox{cmin, cmax};

            if (TriBoxOverlap(tri, voxelBox))
                grid.occ[grid.idx(i, j, k)] = 1;
        }
    }

    return grid;
}
} 