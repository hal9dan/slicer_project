/**********************************************************************************
 * File: AlignedSeamsToolpathGenerator.cpp                                        *
 * Purpose: Defined methods for AlignedSeamsToolpathGenerator, which aligns seams *
 *          of perimeters to a specified side of the model.                       *
**********************************************************************************/

/*********************************** INCLUDES ************************************/
#include "AlignedSeamsToolpathGenerator.h"
#include <limits>
#include <cmath>

namespace voxprint::toolpath {

    /**************************** METHOD DEFINITIONS *****************************/
    /*=============================================================================
    * Method: findSeamStartIndex
	* Arguments: a group of polygon vertices (std::vector<Vec3>)
	* Returns: index of vertex to start seam (size_t)
    */
    size_t AlignedSeamsToolpathGenerator::findSeamStartIndex(const std::vector<Vec3>& poly) const {
        
        // Initialize best_val based on seam side
        size_t best_idx = 0;
        double best_val = 0;

        switch (seam_side) {
            // Front, left: need to find lowest x or y point, set starting value at max
            case SeamSide::Front:
            case SeamSide::Left:
                best_val = std::numeric_limits<double>::max();
                break;
            // Back, right: need to find max x or y point, set starting value at lowest
            case SeamSide::Back:
            case SeamSide::Right:
                best_val = std::numeric_limits<double>::lowest();
                break;
        }

        // Iterate through polygon vertices
        for (size_t i = 0; i < poly.size(); ++i) {
			// Get relevant coordinate depending on seam side
            const Vec3& p = poly[i];
            double value = 0.0;
            switch (seam_side) {
                case SeamSide::Front:
                case SeamSide::Back:
                    value = p.y;
                    break;
                case SeamSide::Left:
                case SeamSide::Right:
                    value = p.x;
                    break;
            }

			// Check if better (higher for back/right, lower for front/left) than current best
            bool better = false;
            switch (seam_side) {
                case SeamSide::Front:
                case SeamSide::Left:
                    better = (value < best_val);
                    break;
                case SeamSide::Back:
                case SeamSide::Right:
                    better = (value > best_val);
                    break;
            }

			// Update index of best if found better
            if (better) {
                best_val = value;
                best_idx = i;
            }
        }

        return best_idx;
    }

    /*=============================================================================
    * Method: generateAlignedSegments
	* Arguments: a group of polygon vertices (std::vector<Vec3>), layer height (double), z (double), settings (Settings)
	* Returns: a line starting at the aligned seam point (ContinuousLine)
    */
    ContinuousLine AlignedSeamsToolpathGenerator::generateAlignedSegments(
        const std::vector<Vec3>& polygon, double layer_height, double z, const Settings& settings) {
    
        if (polygon.size() < 2)
            return ContinuousLine{};

        // Choose start index based on seam side
        size_t start_idx = findSeamStartIndex(polygon);

        // Create continuous line for the polygon
        ContinuousLine continuous_line;

        // Walk the polygon starting at seam point
        const size_t N = polygon.size();
        for (size_t i = 0; i < N; ++i) {

            size_t idx_start = (start_idx + i) % N;
            size_t idx_end = (start_idx + i + 1) % N;

            ToolpathSegment seg;

            seg.start = { polygon[idx_start].x, polygon[idx_start].y, z };
            seg.end = { polygon[idx_end].x, polygon[idx_end].y, z };

            seg.extrusion = calculateExtrusion(seg.start, seg.end, settings.getLineWidth(), layer_height, settings.getDiameter());

            continuous_line.addSegment(seg);
        }

        return continuous_line;
    }

    /*=============================================================================
	* Method: generatePerimeters (hides SimpleToolpathGenerator version)
	* Arguments: layer (Layer), settings (Settings)
	* Returns: perims (std::vector<ContinuousLine>)
    */
    std::vector<ContinuousLine> AlignedSeamsToolpathGenerator::generatePerimeters(
        const Layer& layer, const Settings& settings) {
    
        std::vector<ContinuousLine> perims;

        for (const std::vector<Vec3>& poly : layer.perimeters) {
            ContinuousLine line = generateAlignedSegments(poly, layer.height, layer.z, settings);
            perims.push_back(line);
        }

        return perims;
    }

} // namespace voxprint::toolpath