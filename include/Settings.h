#pragma once

#include <algorithm>
#include <cmath>
#include <string>

namespace voxprint::toolpath {

class Settings {
public:
	Settings() = default;

	// Setters: validate and clamp values
	void setDiameter(double d) {
		validate_and_assign(d, kMinDiameter, kMaxDiameter, diameter, "diameter");
	}
	void setNozzleTemperature(double temp) {
		validate_and_assign(temp, kMinNozzleTemp, kMaxNozzleTemp, nozzle_temperature, "nozzle_temperature");
	}
	void setBedTemperature(double temp) {
		validate_and_assign(temp, kMinBedTemp, kMaxBedTemp, bed_temperature, "bed_temperature");
	}
	void setFanSpeed(double speed) {
		validate_and_assign(speed, kMinFanSpeed, kMaxFanSpeed, fan_speed, "fan_speed");
	}
	void setLineWidth(double width) {
		validate_and_assign(width, kMinLineWidth, kMaxLineWidth, line_width, "line_width");
	}
	void setOverhangAngle(double angle) {
		validate_and_assign(angle, kMinOverhangAngle, kMaxOverhangAngle, overhang_angle, "overhang_angle");
	}
	void setInfillLineSpacing(double spacing) {
		validate_and_assign(spacing, kMinInfillLineSpacing, kMaxInfillLineSpacing, infill_line_spacing, "infill_line_spacing");
	}

	// Accessors
	double getDiameter() const { return diameter; }
	double getNozzleTemperature() const { return nozzle_temperature; }
	double getBedTemperature() const { return bed_temperature; }
	double getFanSpeed() const { return fan_speed; }
	double getLineWidth() const { return line_width; }
	double getOverhangAngle() const { return overhang_angle; }
	double getInfillLineSpacing() const { return infill_line_spacing; }

	// Provide feedback information for the most recent setter call
	// Provide feedback information for the most recent setter call
	bool lastSetOk() const { return last_set_success; }
	const std::string& lastSetError() const { return last_set_error_str; }
	void clearLastSetStatus() { last_set_success = true; last_set_error_str.clear(); }

private:
	// Validation helper: clamps value into [minv,maxv], sets `out` and records status/message.
	bool validate_and_assign(double value, double minv, double maxv, double& out, const char* name) {
		if (!std::isfinite(value)) {
			last_set_success = false;
			last_set_error_str = std::string(name) + ": value not finite";
			return false;
		}

		double clamped = std::clamp(value, minv, maxv);

		if (clamped != value) {
			// Out of allowed range: clamp but mark as a non-fatal failure so caller can inspect.
			last_set_success = false;
			last_set_error_str = std::string(name) + ": value out of range; clamped to [" +
				std::to_string(minv) + "," + std::to_string(maxv) + "]";
		}
		else {
			last_set_success = true;
			last_set_error_str.clear();
		}

		out = clamped;
		return last_set_success;
	}

	// Default settings (for PLA)
	double diameter = 1.75;
	double nozzle_temperature = 210;
	double bed_temperature = 60;
	double fan_speed = 255;
	double line_width = 0.4;
	double overhang_angle = 45.0;
	double infill_line_spacing = 1.0;

	double print_speed = 3600; // mm/min

	// Last-set feedback
	bool last_set_success = true;
	std::string last_set_error_str;

	// Allowed input ranges
	static constexpr double kMinDiameter = 1.0;
	static constexpr double kMaxDiameter = 3.0;

	static constexpr double kMinNozzleTemp = 50.0;
	static constexpr double kMaxNozzleTemp = 350.0;

	static constexpr double kMinBedTemp = 0.0;
	static constexpr double kMaxBedTemp = 150.0;

	static constexpr double kMinFanSpeed = 0.0;
	static constexpr double kMaxFanSpeed = 255.0;

	static constexpr double kMinLineWidth = 0.05;
	static constexpr double kMaxLineWidth = 3.0;

	static constexpr double kMinOverhangAngle = 0.0;
	static constexpr double kMaxOverhangAngle = 90.0;

	static constexpr double kMinInfillLineSpacing = 0.1;
	static constexpr double kMaxInfillLineSpacing = 50.0;
};

} // namespace voxprint::toolpath