/**********************************************************************************
 * File: ToolpathGenerator.cpp                                                    *
 * Purpose: Defined methods for IToolpathGenerator, the abstract base class for   *
 *          generating 3D printer toolpaths from sliced layer geometry.           *
**********************************************************************************/

/*********************************** INCLUDES ************************************/
#include "ToolpathGenerator.h"
#include <numbers>

namespace voxprint::toolpath {
    
    using voxprint::Vec3;

    /**************************** METHOD DEFINITIONS *****************************/
    /*=============================================================================
	* Method: generate (accessible to all derived classes)
	* Arguments: layers (std::vector<Layer>), settings (Settings)
	* Returns: tp (ToolpathModel)
    */
    ToolpathModel IToolpathGenerator::generate(const std::vector<Layer>& layers, const Settings& settings) {
        ToolpathModel tp;

        const size_t num_layers = layers.size();
        if (num_layers == 0) {
            return tp;
        }

		// Iterate through each layer and generate toolpath data
        for (size_t i = 0; i < num_layers; ++i) {
            const Layer& layer = layers[i];

            ToolpathLayer tp_layer(layer.z);

		    // Generate perimeters and infill for the layer, using derived class methods
            tp_layer.setPerimeter(generatePerimeters(layer, settings));
            tp_layer.setInfill(generateInfill(layer, settings));
            tp_layer.setSupport(generateSupport(layer, settings));

            tp.addLayer(tp_layer);
        }

        return tp;
    }

    /*=============================================================================
    * Method: calculateExtrusion (accessible to all derived classes)
	* Arguments: start (Vec3), end (Vec3), line_width (double), layer_height (double), filament_diameter (double)
	* Returns: extrusion amount = extruded_volume / filament_area (double)
    */
    double IToolpathGenerator::calculateExtrusion(
        const Vec3& start, const Vec3& end, double line_width, double layer_height, double filament_diameter) {

        double length = (end - start).length();
        double extruded_volume = length * line_width * layer_height;
        double filament_area = std::numbers::pi * (filament_diameter * filament_diameter) * 0.25;

        return extruded_volume / filament_area;
    }

} // namespace voxprint::toolpath