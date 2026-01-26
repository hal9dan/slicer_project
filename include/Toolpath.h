/**********************************************************************************
 * File: Toolpath.h                                                               *
 * Purpose: Architecture for representing 3D printer toolpaths, including layers, *
 *          lines, and segments.                                                  *
**********************************************************************************/

#ifndef VOXEL_PRINTER_SLICER_TOOLPATH_H
#define VOXEL_PRINTER_SLICER_TOOLPATH_H

/*********************************** INCLUDES ************************************/
#include <vector>
#include "DataTypes.h" // use the project header that defines ::voxprint::Vec3


namespace voxprint::toolpath {

    using ::voxprint::Vec3;

    /**************************** ENUM DECLARATIONS **********************************/
    enum class TrajectoryType {
        linear,
        // Future trajectory types could be added here, e.g.
        // arc,
        // bezier
    };

    /*************************** STRUCT DECLARATIONS *********************************/
    /*=============================================================================
    * Struct: ToolpathSegment
	* Purpose: Represents a single segment of a toolpath with start and end points,
	*          and associated extrusion and trajectory type.
    */
    struct ToolpathSegment {
        Vec3 start;
        Vec3 end;
        double extrusion = 0.0;
        TrajectoryType trajectory = TrajectoryType::linear;
		// Additional parameters would go here for other trajectory types (e.g., center for arc)
    };

    /*=============================================================================
    * Struct: ContinuousLine
	* Purpose: Represents a continuous line made up of multiple connected toolpath
	*          segments where end point of one segment is the start point of the next.
    */
    struct ContinuousLine {
        std::vector<ToolpathSegment> segments;

        void addSegment(const ToolpathSegment& s) {
            segments.emplace_back(s);
        }
    };

    /***************************** CLASS DECLARATIONS ********************************/
    /*=============================================================================
    * Class: ToolpathLayer
	* Purpose: Represents a single layer in the toolpath, containing groups of
	*          perimeters, infills, and supports.
    */
    class ToolpathLayer {
    public:
        ToolpathLayer() = default;
        explicit ToolpathLayer(double zVal) : z(zVal) {}

        double getZ() const { return z; }

        const std::vector<ContinuousLine>& getPerimeterGroups() const { return perimeters; }
        const std::vector<ContinuousLine>& getInfillGroups() const { return infills; }
        const std::vector<ContinuousLine>& getSupportGroups() const { return supports; }

        void setPerimeter(const std::vector<ContinuousLine>& perim_groups) { perimeters = perim_groups; }
        void setInfill(const std::vector<ContinuousLine>& infill_groups) { infills = infill_groups; }
        void setSupport(const std::vector<ContinuousLine>& supp_groups) { supports = supp_groups; }

    private:
        double z = 0.0;
        std::vector<ContinuousLine> perimeters;
        std::vector<ContinuousLine> infills;
        std::vector<ContinuousLine> supports;
    };

    /*=============================================================================
    * Class: ToolpathModel
	* Purpose: Represents the complete toolpath model, consisting of multiple layers.
    */
    class ToolpathModel {
    public:
        ToolpathModel() = default;

        void addLayer(ToolpathLayer layer) {
            layers.emplace_back(layer);
        }

        const std::vector<ToolpathLayer>& getLayers() const { return layers; }

    private:
        std::vector<ToolpathLayer> layers;
    };

} // namespace voxprint::toolpath

#endif // VOXEL_PRINTER_SLICER_TOOLPATH_H