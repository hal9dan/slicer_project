/**********************************************************************************
 * File: AlignedSeamsToolpathGenerator.cpp                                        *
 * Purpose: Defined methods for AlignedSeamsToolpathGenerator, which aligns seams *
 *          of perimeters to a specified side of the model.                       *
**********************************************************************************/

/*********************************** INCLUDES ************************************/
#include "SimpleToolpathGenerator.h"

namespace voxprint::toolpath {

    /**************************** METHOD DEFINITIONS *****************************/
    /*=============================================================================
    * Method: generateSegments
	* Arguments: a group of polygon vertices (std::vector<Vec3>), layer height (double), z (double), settings (Settings)
	* Returns: a line connecting points sequentially (ContinuousLine)
    */
    ContinuousLine SimpleToolpathGenerator::generateSegments(
        const std::vector<Vec3>& polygon, double layer_height, double z, const Settings& settings) {
    
        if (polygon.size() < 2)
            return ContinuousLine{};

        ContinuousLine continuous_line;

        for (size_t i = 0; i + 1 < polygon.size(); ++i) {

            ToolpathSegment seg;

            seg.start = { polygon[i].x, polygon[i].y, z };
            seg.end = { polygon[i + 1].x, polygon[i + 1].y, z };

            seg.extrusion = calculateExtrusion(seg.start, seg.end, settings.getLineWidth(), layer_height, settings.getDiameter());

            continuous_line.addSegment(seg);
        }
        return continuous_line;
    }

    /*=============================================================================
	* Methods: generate_support, generate_perimeters, generate_infill
	* Arguments:  layer (Layer), settings (Settings)
	* Returns: supports/perimeters/infills (std::vector<ContinuousLine>)
	* Note: all three methods use the same segment generation method
    */
    std::vector<ContinuousLine> SimpleToolpathGenerator::generateSupport(const Layer& layer, const Settings& settings) {
        std::vector<ContinuousLine> supports;
        for (const std::vector<Vec3>& polygon : layer.supports) {
            ContinuousLine line = generateSegments(polygon, layer.height, layer.z, settings);
            supports.push_back(line);
        }
        return supports;
    }

    std::vector<ContinuousLine> SimpleToolpathGenerator::generatePerimeters(const Layer& layer, const Settings& settings) {
        std::vector<ContinuousLine> perimeters;
        for (const std::vector<Vec3>& polygon : layer.perimeters) {
            ContinuousLine line = generateSegments(polygon, layer.height, layer.z, settings);
            perimeters.push_back(line);
        }
        return perimeters;
    }

    std::vector<ContinuousLine> SimpleToolpathGenerator::generateInfill(const Layer& layer, const Settings& settings) {
        std::vector<ContinuousLine> infills;
        for (const std::vector<Vec3>& polygon : layer.infill) {
            ContinuousLine line = generateSegments(polygon, layer.height, layer.z, settings);
            infills.push_back(line);
        }
        return infills;
    }

} // namespace voxprint::toolpath