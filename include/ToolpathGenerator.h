/**********************************************************************************
 * File: ToolpathGenerator.h                                                      *
 * Purpose: Abstract base class for generating 3D printer toolpaths from sliced   *
 *          layer geometry.                                                       *
**********************************************************************************/

#ifndef VOXEL_PRINTER_SLICER_TOOLPATHGENERATOR_H
#define VOXEL_PRINTER_SLICER_TOOLPATHGENERATOR_H

/*********************************** INCLUDES ************************************/
#include "Layer.h"
#include "Toolpath.h"
#include "Settings.h"
#include <vector>

namespace voxprint::toolpath {

	using voxprint::Vec3;

	/***************************** CLASS DECLARATIONS ********************************/
	/*=============================================================================
	* Class: IToolpathGenerator
	* Purpose: Abstract interface for toolpath generators.
	*          Consists of pure virtual methods for generating perimeters, infill,
    *          and support toolpaths for a given layer, as well as a method for
    *          generating the full toolpath model from a series of layers.
    *          Includes a utility method for calculating extrusion amounts.
	*/
	class IToolpathGenerator {
	public:
		ToolpathModel generate(const std::vector<Layer>& layers, const Settings& settings);
		virtual std::vector<ContinuousLine> generatePerimeters(const Layer& layer, const Settings& settings) = 0;
		virtual std::vector<ContinuousLine> generateInfill(const Layer& layer, const Settings& settings) = 0;
		virtual std::vector<ContinuousLine> generateSupport(const Layer& layer, const Settings& settings) = 0;
		double calculateExtrusion(
			const Vec3& start, const Vec3& end, double line_width, double layer_height, double filament_diameter);
		virtual ~IToolpathGenerator() = default;
	};
} // namespace voxprint::toolpath

#endif // VOXEL_PRINTER_SLICER_TOOLPATHGENERATOR_H