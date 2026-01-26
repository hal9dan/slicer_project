/**********************************************************************************
 * File: SimpleToolpathGenerator.h                                                *
 * Purpose: Derived class implementing a simple toolpath generation strategy.     *
**********************************************************************************/

#ifndef VOXEL_PRINTER_SLICER_SIMPLETOOLPATHGENERATOR_H
#define VOXEL_PRINTER_SLICER_SIMPLETOOLPATHGENERATOR_H

/*********************************** INCLUDES ************************************/
#include "ToolpathGenerator.h"

namespace voxprint::toolpath {

    using voxprint::Vec3;

    /***************************** CLASS DECLARATIONS ********************************/
    /*=============================================================================
    * Class: SimpleToolpathGenerator
	* Purpose: Implements a basic toolpath generation strategy with a straightforward
	*          line segment generation method used for perimeters, infill, and support.
    */
    class SimpleToolpathGenerator : public IToolpathGenerator {
    public:
        SimpleToolpathGenerator() = default;

    protected:
        // ContinuousLine generate_segments(const std::vector<Vec3>& polygon, double layer_height, double z, const Settings& settings);
        std::vector<ContinuousLine> generatePerimeters(const Layer& layer, const Settings& settings) override;
        std::vector<ContinuousLine> generateInfill(const Layer& layer, const Settings& settings) override;
        std::vector<ContinuousLine> generateSupport(const Layer& layer, const Settings& settings) override;
    private:
        ContinuousLine generateSegments(const std::vector<Vec3>& polygon, double layer_height, double z, const Settings& settings);
    };

} // namespace voxprint::toolpath

#endif // VOXEL_PRINTER_SLICER_SIMPLETOOLPATHGENERATOR_H