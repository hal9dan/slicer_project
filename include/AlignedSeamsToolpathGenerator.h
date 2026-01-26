/**********************************************************************************
 * File: AlignedSeamsToolpathGenerator.h                                          *
 * Purpose: Derived class implementing a toolpath generator that aligns seams     *
 *          of perimeters to a specified side of the model.                       *
**********************************************************************************/

#ifndef VOXEL_PRINTER_SLICER_ALIGNEDSEAMSTOOLPATHGENERATOR_H
#define VOXEL_PRINTER_SLICER_ALIGNEDSEAMSTOOLPATHGENERATOR_H

/*********************************** INCLUDES ************************************/
#include "SimpleToolpathGenerator.h"
#include "Toolpath.h"
#include "DataTypes.h"

namespace voxprint::toolpath {

    using voxprint::Vec3;

    /**************************** ENUM DECLARATIONS **********************************/
    enum class SeamSide {
        Front,
        Back,
        Left,
        Right
    };

    /***************************** CLASS DECLARATIONS ********************************/
    /*=============================================================================
    * Class: AlignedSeamsToolpathGenerator
	* Purpose: A step above SimpleToolpathGenerator that aligns the start points
	*          to a specified side (Front, Back, Left, Right) of the model.
	*          A new line segment generation method is used for perimeters.
	*          Infill and support generation use the base class methods.
    */
    class AlignedSeamsToolpathGenerator : public SimpleToolpathGenerator {
    public:
        explicit AlignedSeamsToolpathGenerator(SeamSide side) : seam_side(side) {
        }

    private:
        SeamSide seam_side;

		// New segment generation method for aligned seams
        ContinuousLine generateAlignedSegments(const std::vector<Vec3>& polygon, double layer_height, double z, const Settings& settings);
        // Member hiding for perimeter generation (hides SimpleToolpathGenerator version)
        std::vector<ContinuousLine> generatePerimeters(const Layer& layer, const Settings& settings) override;

        // seam helper
        size_t findSeamStartIndex(const std::vector<Vec3>& poly) const;
    };

} // namespace voxprint::toolpath

#endif // VOXEL_PRINTER_SLICER_ALIGNEDSEAMSTOOLPATHGENERATOR_H
