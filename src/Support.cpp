
#include "Support.h"
#include <vector>
#include <cmath>

namespace voxprint::slice {

    // Helper to check 3D grid occupancy safely
    static bool is_occ(const VoxelGrid3D& grid, int i, int j, int k) {
        if (i < 0 || i >= grid.nx || j < 0 || j >= grid.ny || k < 0 || k >= grid.nz) return false;
        return grid.occ[grid.idx(i, j, k)] != 0;
    }

    vec Support::GetSupport(const VoxelGrid3D& grid, const vec& perimeters, const vec& slices, const Settings& settings) const
    {
        // Output structure: vector of layers, each containing support voxel positions
        vec support(static_cast<size_t>(grid.numLayers));

        // Keep track of where we have placed support to avoid duplicates and to allow stacking
        // Using a flat vector for performance
        std::vector<uint8_t> supportOcc(grid.nx * grid.ny * grid.nz, 0);

        auto idx = [&](int i, int j, int k) { return (k * grid.ny + j) * grid.nx + i; };
        auto is_support = [&](int i, int j, int k) {
            if (i < 0 || i >= grid.nx || j < 0 || j >= grid.ny || k < 0 || k >= grid.nz) return false;
            return supportOcc[idx(i, j, k)] == 1;
        };

        // We iterate through layers to find overhangs in the perimeters.
        // We assume 'perimeters' contains the shell voxels for each layer.
        
        // Note: We scan for overhangs. A simple definition of an overhang requiring support
        // is a perimeter voxel that has nothing directly below it (in the model or previous support).
        
        // Iterate over all layers
        for (int k = 1; k < grid.numLayers; ++k)
        {
            // For each voxel in the perimeter of the current layer
            for (const Vec3& p : perimeters[k])
            {
                int i = static_cast<int>(p.x);
                int j = static_cast<int>(p.y);
                int k_curr = static_cast<int>(p.z); // This should match k roughly, but use exact voxel index

                // Check the voxel directly below (k_curr - 1)
                int k_below = k_curr - 1;

                if (k_below >= 0)
                {
                    // Check if the voxel is supported by the layer below.
                    // We check the voxel directly below AND its neighbors to allow for overhangs (e.g. 45 degrees).
                    // If any neighbor in the 3x3 area below is occupied (by model or support), we consider this voxel supported.
                    
                    bool isSupported = false;
                    for (int dy = -1; dy <= 1 && !isSupported; ++dy) {
                        for (int dx = -1; dx <= 1 && !isSupported; ++dx) {
                             if (is_occ(grid, i + dx, j + dy, k_below) || is_support(i + dx, j + dy, k_below)) {
                                 isSupported = true;
                             }
                        }
                    }

                    // If NOT supported, we need to add a support column
                    if (!isSupported)
                    {
                        // Start dropping support from k_below downwards
                        for (int z = k_below; z >= 0; --z)
                        {
                            // If we hit model or existing support, stop
                            if (is_occ(grid, i, j, z) || is_support(i, j, z))
                            {
                                break;
                            }

                            // Place support voxel
                            supportOcc[idx(i, j, z)] = 1;
                            
                            // Map simple Z index to 'support' vector layer index if they differ, 
                            // but usually support[z] corresponds to voxel z.
                            // However, 'slices' might be indexed differently if minHeight != 0.
                            // Here we assume support[:] matches voxel K indices roughly, or we need to map back.
                            // The 'support' vector size is grid.numLayers.
                            // We need to match the storage convention. 
                            // SliceLayers::GetSlices maps k to 'index'.
                            
                            int layer_idx = static_cast<int>(std::floor((grid.kToZ(z) - grid.minHeight) / grid.layerHeight));
                            if (layer_idx >= 0 && layer_idx < static_cast<int>(support.size()))
                            {
                                support[layer_idx].push_back(Vec3{ static_cast<double>(i), static_cast<double>(j), static_cast<double>(z) });
                            }
                        }
                    }
                }
            }
        }

        return support;
    }

} // namespace voxprint::slice