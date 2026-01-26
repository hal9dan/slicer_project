/**********************************************************************************
 * File: GCode.cpp                                                                *
 * Purpose: Defines methods for GCodeWriter.                                      *
 *          Consists of helpers for layers, groups, extrusion, and travel moves.  *
**********************************************************************************/

#include "GCode.h"
#include <stdexcept>
#include <cmath>

namespace voxprint::toolpath {

    /**************************** METHOD DEFINITIONS *****************************/
    /*=============================================================================
    * Method: write
	* Arguments: filename (std::string), toolpath (ToolpathModel), settings (Settings)
    * Returns: None
    */
    void GCodeWriter::write(const std::string& filename, const ToolpathModel& toolpath, const Settings& settings) {
		// Initialize output file
        std::ofstream out(filename);
        if (!out.is_open()) {
            throw std::runtime_error("Failed to open G-code file: " + filename);
        }

        out << std::fixed << std::setprecision(4);

	    // 3D printer initial configurations
        out << "G21 ; Set units to millimeters\n";
	    out << "G28 ; Home all axes\n";
	    out << "G92 ; Set current position to zero\n";
	    out << "G29 ; Auto bed leveling\n";
        out << "G90 ; Absolute positioning\n";
        out << "M83 ; Relative extrusion mode\n\n";

	    out << "M109 S" << settings.getNozzleTemperature() << " ; Set hotend temperature\n";
	    out << "M190 S" << settings.getBedTemperature() << " ; Set bed temperature\n";
	    out << "M106 S" << settings.getFanSpeed() << " ; Set fan speed\n\n";

		// Write each layer
        for (const auto& layer : toolpath.getLayers()) {
            writeLayer(out, layer, settings);
        }

		// Shutdown commands
        out << "\nM104 S0 ; Turn off hotend\n";
        out << "M140 S0 ; Turn off bed\n";
	    out << "M107 ; Turn off fan\n";
        out << "G28 X Y; Home X,Y axes\n";
        out << "M84 ; Disable motors\n";

        out.close();
    }

    /*=============================================================================
    * Method: writeLayer
	* Arguments: out (std::ofstream&), layer (ToolpathLayer), settings (Settings)
    * Returns: None
    */
    void GCodeWriter::writeLayer(std::ofstream& out, const ToolpathLayer& layer, const Settings& settings) {
        double z = layer.getZ();

		// Layer header comment
        out << "\n; ===== Layer Z = " << z << " =====\n";

        // Move up to the new layer height
        writeTravel(out, NAN, NAN, z);

		// Write gcode for support then perimeter then infill
        for (const auto& group : layer.getSupportGroups()) {
		    writeGroup(out, group);
        }

        for (const auto& group : layer.getPerimeterGroups()) {
            writeGroup(out, group);
        }

        for (const auto& group : layer.getInfillGroups()) {
            writeGroup(out, group);
        }
    }

    /*=============================================================================
    * Method: writeGroup
	* Arguments: out (std::ofstream&), group (ContinuousLine)
    * Returns: None
    */
    void GCodeWriter::writeGroup(std::ofstream& out, const ContinuousLine& group) {
        if (group.segments.empty()) {
            return;
        }

        // Travel to the first point
        const auto& firstSeg = group.segments.front();
        writeTravel(out, firstSeg.start.x, firstSeg.start.y, NAN);

        // Extrude each segment
        for (const auto& seg : group.segments) {
            if (seg.trajectory != TrajectoryType::linear) {
                // Future support for arcs or splines
                throw std::runtime_error("Unsupported trajectory type.");
            }
            writeExtrusion(out, seg.end.x, seg.end.y, seg.extrusion);
        }
    }

    /*=============================================================================
    * Method: writeExtrusion
	* Arguments: out (std::ofstream&), x, y coordinates (double), extrusion amount (double)
    * Returns: None
    */
    void GCodeWriter::writeExtrusion(std::ofstream& out, double x, double y, double e) {
        // precision to 0.001 mm for readability
        out << std::fixed << std::setprecision(3);
		// Linear extrusion move
        out << "G1 ";

        out << "X" << x << " Y" << y;
        out << " E" << e;
        out << "\n";
    }

    /*=============================================================================
    * Method: writeTravel
	* Arguments: out (std::ofstream&), x, y, z coordinates (double)
    * Returns: None
    */
    void GCodeWriter::writeTravel(std::ofstream& out, double x, double y, double z) {
        // precision to 0.001 mm for readability
        out << std::fixed << std::setprecision(3);
		// Rapid travel move
        out << "G0 ";

		// NaN values are allowed, meaning "no change" for that axis
        if (!std::isnan(x)) {
            out << "X" << x << " ";
        }
        if (!std::isnan(y)) {
            out << "Y" << y << " ";
        }
        if (!std::isnan(z)) {
            out << "Z" << z;
        }
        out << "\n";
    }

} // namespace voxprint::toolpath


