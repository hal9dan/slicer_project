/**********************************************************************************
 * File: GCode.h                                                                  *
 * Purpose: Class for writing G-code files from toolpath models.                  *
**********************************************************************************/

#ifndef VOXEL_PRINTER_SLICER_GCODE_H
#define VOXEL_PRINTER_SLICER_GCODE_H

/*********************************** INCLUDES ************************************/
#include "Toolpath.h"
#include "Settings.h"
#include <fstream>
#include <string>
#include <iomanip>

namespace voxprint::toolpath {

    /***************************** CLASS DECLARATIONS ********************************/
    /*=============================================================================
    * Class: GCodeWriter
	* Purpose: Writes G-code files from a ToolpathModel, using provided settings.
    */
    class GCodeWriter {
    public:
        void write(const std::string& filename, const ToolpathModel& toolpath, const Settings& settings);

    private:
        void writeLayer(std::ofstream& out, const ToolpathLayer& layer, const Settings& settings);
        void writeGroup(std::ofstream& out, const ContinuousLine& group);
        void writeExtrusion(std::ofstream& out, double x, double y, double e);
	    void writeTravel(std::ofstream& out, double x, double y, double z);
    };

} // namespace voxprint::toolpath

#endif // VOXEL_PRINTER_SLICER_GCODE_H
