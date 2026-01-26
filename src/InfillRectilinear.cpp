#include "InfillRectilinear.h"
#include "VoxelTypes.h"
#include "DataTypes.h"
#include <algorithm>

namespace voxprint::slice {

    std::vector<std::vector<std::vector<Vec3>>> RectilinearInfill::GetRectilinear(const VoxelGrid3D& grid,
        const VecLayers& infillArea,
                                                                                   const Settings& settings) const
    {
        // Prepare return structure: per-layer groups of lines (rectilinear[layer][line][point])
        std::vector<std::vector<std::vector<Vec3>>> rectilinear(static_cast<size_t>(grid.numLayers));

        // Convert infillDensity (world units) to voxel step; ensure at least 1
        int infillDensityVox = std::max(1, static_cast<int>(settings.getInfillLineSpacing() / grid.pitch));

        // Fill the rectilinear vector with diagonal entries, alternating +/-45 degrees per layer
        for (int k = 0; k < grid.numLayers; ++k)
        {
            // Mark if location has values in infillArea, initially set to false
            std::vector<std::vector<bool>> containingValue(grid.nx, std::vector<bool>(grid.ny, false));
            int Ymin, Ymax, sign;

            for (const Vec3& point : infillArea[k]) {
                int i = static_cast<int>(point.x);
                int j = static_cast<int>(point.y);
                if (i >= 0 && i < grid.nx && j >= 0 && j < grid.ny)
                    containingValue[i][j] = true;
            }

            if ((k % 2) == 0)
            {
                // -45 degree pattern (traverse up)
                Infill::TraverseUp{}.getAngle(grid, Ymin, Ymax, sign);
            }
            else
            {
                // +45 degree pattern (traverse down)
                Infill::TraverseDown{}.getAngle(grid, Ymin, Ymax, sign);
            }

            for (int Y = Ymin; (sign > 0 ? Y < Ymax : Y >= Ymax); Y += infillDensityVox * sign)
            {
                int i = 0;
                int j = Y;

                // Adjust start point if the line intercepts "outside" the grid at x=0
                if (sign > 0) { // y = x + Y
                    if (Y < 0) {
                        i = -Y;
                        j = 0;
                    }
                } else { // y = -x + Y
                    if (Y >= grid.ny) {
                        i = Y - grid.ny + 1;
                        j = grid.ny - 1;
                    }
                }
                std::vector<Vec3> line;
                while (i < grid.nx && j >= 0 && j < grid.ny)
                {
                    if (containingValue[i][j]) {
                        line.emplace_back(static_cast<double>(i),
                            static_cast<double>(j),
                            static_cast<double>(k));
                    }
                    ++i;
                    j += sign;
                }
                if (!line.empty()) rectilinear[k].push_back(std::move(line));
            }
        }

        return rectilinear;
    }

} // namespace voxprint::slice