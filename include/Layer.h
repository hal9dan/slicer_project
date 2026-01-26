/**********************************************************************************
 * File: Layer.h                                                                  *
 * Purpose: Serves as an interface for representing a single layer of a 3D model  *
 *          from slicing, containing per-layer geometry data.                     *
**********************************************************************************/

#ifndef VOXEL_PRINTER_SLICER_LAYER_H
#define VOXEL_PRINTER_SLICER_LAYER_H

/*********************************** INCLUDES ************************************/
#include <vector>
#include <cstddef>
#include <iostream>
#include "DataTypes.h"

namespace voxprint::toolpath {
    
    using voxprint::Vec3;

    /***************************** CLASS DECLARATIONS ********************************/
    /*=============================================================================
    * Class: Layer
	* Purpose: Represents a single layer of a 3D model from slicing, containing
	*          per-layer geometry data such as perimeters, infill, and supports.
    */
    class Layer {
      public:
        Layer() = default;

        // Construct with explicit z (world Z) and layer height (thickness).
        explicit Layer(double z_val, double layer_height = 0.0, std::size_t idx = 0u)
            : z(z_val), height(layer_height), index(idx) {
        }

        // Per-layer polygon groups (each inner vector is a sequence of Vec3 vertices)
        // - perimeters: shell polygons for the layer
        // - infill: polygons/point-runs representing infill patterns for the layer
        // - supports: polygons representing support geometry for the layer
        std::vector<std::vector<Vec3>> perimeters;
        std::vector<std::vector<Vec3>> infill;
        std::vector<std::vector<Vec3>> supports;

        // Geometric / bookkeeping info
        double z{ 0.0 };        // world Z coordinate for this layer
        double height{ 0.0 };   // layer thickness (layer_height)
        std::size_t index{ 0 }; // layer index (0-based)

        bool empty() const {
            return perimeters.empty() && infill.empty() && supports.empty();
        }
    };

    /*************************** FUNCTION DEFINITIONS ****************************/
    /*=============================================================================
    * Function: convert_layers
	* Arguments: perimeters, infills, supports (3D vectors of Vec3), layerHeight (double), z0 (double)
	* Purpose: Converts raw per-layer geometry data into a vector of Layer objects.
	* Returns: layers (vector of Layer objects)
    */
    inline std::vector<Layer> convert_layers(
        const std::vector<std::vector<std::vector<Vec3>>>& perimeters,
        const std::vector<std::vector<std::vector<Vec3>>>& infills,
        const std::vector<std::vector<std::vector<Vec3>>>& supports,
        double layerHeight,
        double z0 = 0.0)
    {
		// Make a Layer object for each set of per-layer data
        std::size_t numLayers = perimeters.size();
        std::vector<Layer> layers;
        layers.reserve(numLayers);

		// Iterate through each layer index and create Layer objects from perimeter, infill, support
        for (std::size_t k = 0; k < numLayers; ++k) {
            double z = z0 + k * layerHeight;

            Layer layer(z, layerHeight, k);

            layer.perimeters = perimeters[k];
            layer.infill = infills[k];
            layer.supports = supports[k];

            layers.emplace_back(std::move(layer));
        }

		// Notify if no layers were created
        if (layers.empty()) {
            std::cout << "Warning: No layers were created in convert_layers().\n";
		}

        return layers;
    }

} // namespace voxprint::toolpath

#endif // VOXEL_PRINTER_SLICER_LAYER_H
