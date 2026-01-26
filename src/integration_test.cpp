/************************************************************
 * File: integration_test.cpp - Voxprint CLI integration smoke test (STL -> voxelize -> slice -> toolpath -> G-code)
 * Compilation: CMake, C++20
 * Dependencies: voxprint.h (umbrella header), C++20 standard library
 ************************************************************/
// ================== Includes ==================
 #include <algorithm>
#include <cmath>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <numeric>
#include <string>
#include <vector>

#include "voxprint.h"

// ================== Namespace Aliases ==================
namespace {
using voxprint::Triangle;
using voxprint::Vec3;
using voxprint::voxel::VoxelGrid3D;
using voxprint::toolpath::ToolpathModel;
using voxprint::toolpath::ToolpathLayer;
using voxprint::toolpath::Settings;
} // namespace

// ================== Main Function ==================
/*
 * Function: main
 * Purpose:
 *   Loads an STL mesh, voxelizes it, generates slices, perimeters, infill, supports,
 *   converts them into Layer objects, generates a toolpath, then emits G-code.
 * Arguments:
 *   - argc, argv:
 *       argv[1] : model.stl (required)
 *       argv[2] : pitch in mm (optional, default 0.5)
 *       argv[3] : output gcode path (optional, default integration_smoke.gcode)
 * Returns:
 *   - int: exit code
 *       0 : success
 *       1 : STL load/voxelization input failure
 *       2 : layer generation failure
 *       3 : G-code emission failure
 */
int main(int argc, char** argv) {
    if(argc<2){ std::cout<<"usage: m2v_cli model.stl [pitch]\n"; return 0; }  // initial help message and default args
    const std::string stl_path = (argc >= 2) ? argv[1] : "hornet.stl";
    const double pitch = (argc >= 3) ? std::stod(argv[2]) : 0.5;
    const std::filesystem::path gcode_path = (argc >= 4) ? argv[3] : "integration_smoke.gcode";

    // Load STL
    std::vector<Triangle> tris;
    if (!voxprint::mesh::load_stl(argv[1], tris)) {
        std::cerr << "Failed to load STL: " << stl_path << "\n";
        return 1;
    }
    if (tris.empty()) {
        std::cerr << "No triangles available for voxelization.\n";
        return 1;
    }

    // Voxelization
    auto grid = voxprint::voxel::Tris2VoxelGrid(tris, pitch);
    std::cout << "Voxel grid: " << grid.nx << " x " << grid.ny << " x " << grid.nz
              << " @ pitch " << grid.pitch << " mm\n";

    // Slicing
    Settings settings;
	grid.recalcSlicingParams();

    // Generate slices (flat per-layer lists)
    auto slices = voxprint::slice::GetSlices(grid);

    // Perimeters (flat per-layer mask -> lists)
    voxprint::slice::Perimeters perim_gen;
    auto perimeters_grouped = perim_gen.GetEdges(grid, slices);

    // Infill area (exclude perimeters)
    voxprint::slice::Infill infill_gen;
    auto infill_area = infill_gen.GetInner(grid, slices, perim_gen.GetEdgesGeneral(grid, slices));

    // Rectilinear infill lines (per-layer groups of lines)
    voxprint::slice::RectilinearInfill rect_gen;
    auto infill_voxels = rect_gen.GetRectilinear(grid, infill_area, settings);

	// Support structures (empty for now)
    voxprint::slice::Support support_gen;
    auto perimeters_flat = perim_gen.GetEdgesGeneral(grid, slices);
    auto support_voxels = support_gen.GetSupport(grid, perimeters_flat, slices, settings);

    // Wrap supports into expected grouped format (layer -> group -> voxel)
    std::vector<std::vector<std::vector<Vec3>>> supports_grouped(support_voxels.size());
    for (size_t i = 0; i < support_voxels.size(); ++i) {
        if (!support_voxels[i].empty()) {
            supports_grouped[i].push_back(support_voxels[i]);
        }
    }

    // Helper to scale voxel indices to world coordinates before creating Toolpath Layers
    auto scale_to_world = [&](const std::vector<std::vector<std::vector<Vec3>>>& voxel_data) {
        auto world_data = voxel_data;
        for (auto& layer : world_data) {
            for (auto& poly : layer) {
                for (auto& pt : poly) {
                    pt.x = grid.iToX(static_cast<int>(pt.x));
                    pt.y = grid.jToY(static_cast<int>(pt.y));
                }
            }
        }
        return world_data;
    };

    auto perimeters_world = scale_to_world(perimeters_grouped);
    auto infill_world = scale_to_world(infill_voxels);
    auto supports_world = scale_to_world(supports_grouped);

    // Build domain Layer objects (Layer.h) from slices/perimeters/infill as required by existing toolpath generator
    // build_layers_from_slices is expected to return std::vector<Layer>
	auto layers = voxprint::toolpath::convert_layers(perimeters_world, infill_world, supports_world, grid.layerHeight, grid.minHeight);
    if (layers.empty()) {
        std::cerr << "Layer generation yielded no geometry.\n";
        return 2;
    }
    std::cout << "Built " << layers.size() << " sliced layers from voxel grid.\n";

    settings.setLineWidth(grid.pitch);

    // Generate toolpath
    voxprint::toolpath::SimpleToolpathGenerator generator;
    ToolpathModel toolpath = generator.generate(layers, settings); // generator returns ToolpathModel now

    std::cout << "Toolpath has " << toolpath.getLayers().size() << " layers.\n";

    // Write G-code
    try {
        voxprint::toolpath::GCodeWriter writer;
        writer.write(gcode_path.string(), toolpath, settings);
        const auto bytes = std::filesystem::file_size(gcode_path);
        std::cout << "Wrote " << gcode_path << " (" << bytes << " bytes).\n";
    } catch (const std::exception& ex) {
        std::cerr << "Failed to emit G-code: " << ex.what() << "\n";
        return 3;
    }

    return 0;
}

