#include "Infill.h"
#include <functional>
#include <iostream>
#include <unordered_set>

namespace voxprint::slice {

using voxprint::voxel::VoxelGrid3D;
using voxprint::Vec3;
using VecLayers = std::vector<std::vector<Vec3>>;

std::size_t Infill::Vec3Hash::operator()(const Vec3& v) const
{
    std::size_t hx = std::hash<double>{}(v.x);
    std::size_t hy = std::hash<double>{}(v.y);
    std::size_t hz = std::hash<double>{}(v.z);
    return hx ^ (hy << 1) ^ (hz << 2);
}

bool Infill::Vec3Equal::operator()(const Vec3& a, const Vec3& b) const
{
    return (a.x == b.x) && (a.y == b.y) && (a.z == b.z);
}

void Infill::TraverseUp::getAngle(const VoxelGrid3D& grid, int& Ymin, int& Ymax, int& sign) const
{
    // Range of c = y - x. Min is 0 - (nx-1), Max is (ny-1) - 0.
    Ymin = -grid.nx + 1;
    Ymax = grid.ny;
    sign = 1;
}

void Infill::TraverseDown::getAngle(const VoxelGrid3D& grid, int& Ymin, int& Ymax, int& sign) const
{
    // Range of c = y + x. Min is 0, Max is (nx-1) + (ny-1).
    Ymin = grid.nx + grid.ny - 2;
    Ymax = 0;
    sign = -1;
}

VecLayers Infill::GetInner(const VoxelGrid3D& grid, const VecLayers& slices, const VecLayers& perimeters) const
{
    VecLayers infillArea(static_cast<size_t>(grid.numLayers));

    // error checking: ensure layer counts match
    if (slices.size() != perimeters.size())
    {
        std::cerr << "Layer mismatch: slices = " << slices.size()
                  << " perimeters = " << perimeters.size() << '\n';
        return {};
    }

    // Compare slices and perimeters vectors, separating shell from the infill
    for (int k = 0; k < slices.size(); ++k)
    {
        std::unordered_set<Vec3, Vec3Hash, Vec3Equal> perimeterSet;

        for (const Vec3& pv : perimeters[k]) {
            perimeterSet.emplace(pv);
        }

        // Iterate over all slice voxels to select infill voxels (those not in perimeter)
        for (const Vec3& sv : slices[k]) {
            if (perimeterSet.find(sv) == perimeterSet.end())
            {
                infillArea[k].push_back(sv);
            }
        }
    }

    return infillArea;
}

} // namespace voxprint::slice
