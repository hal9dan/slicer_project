/************************************************************
 * File: Pipeline.cpp - Core slicing and processing pipeline logic
 * Compilation: CMake, C++20
 * Dependencies: voxprint.h, Pipeline.h
 ************************************************************/
// Includes 
#include "Pipeline.h"
#include "voxprint.h"

using namespace voxprint;

/************************************************************
 * Function: Pipeline::loadStl
 *
 * Description:
 *   Load an STL mesh from disk into the pipeline. On success,
 *   resets all downstream data (voxel grid, slices, supports,
 *   toolpath) and marks render/toolpath caches as dirty.
 *
 * Parameters:
 *   path - Input STL file path
 *
 * Effects:
 *   Updates: tris
 *   Resets: grid, sliceData, supportPoints, toolpath
 *   Flags: dirtyGrid=true, dirtySupport=true
 *   Status: updated via setStatus()
 ************************************************************/
void Pipeline::loadStl(const std::string& path) {
    try {
        std::vector<Triangle> new_tris;
        if (!mesh::load_stl(path, new_tris)) {
            setStatus(std::string("Failed to load STL: ") + path);
        } else {
            tris.swap(new_tris);
            // Reset downstream data
            grid = voxel::VoxelGrid3D();
            toolpath = toolpath::ToolpathModel();
            slice_data = SlicingData(); 
            support_points.clear();
            
            // Mark dirty
            dirty_grid = true;
            dirty_support = true; // cleared
            
            setStatus("STL loaded. tris=" + std::to_string(tris.size()));
        }
    } catch (const std::exception& e) {
        setStatus(std::string("Exception: ") + e.what());
    }
}

/************************************************************
 * Function: Pipeline::voxelizeAndSlice
 *
 * Description:
 *   Convert the loaded triangle mesh into a voxel grid, then
 *   compute slices, perimeters, and rectilinear infill.
 *   Clears any previously generated supports and toolpath.
 *
 * Parameters:
 *   pitch - Voxel pitch / line width in mm
 *
 * Preconditions:
 *   tris must be non-empty (STL loaded)
 *
 * Effects:
 *   Updates: grid, sliceData (slices/perimeters/infill)
 *   Resets: supports/toolpath data (supportPoints cleared, hasSupport=false)
 *   Flags: dirtyGrid=true, dirtySupport=true
 *   Status: updated via setStatus()
 ************************************************************/
void Pipeline::voxelizeAndSlice(float pitch) {
    if (tris.empty()) {
        setStatus("No STL loaded.");
        return;
    }
    try {
        setStatus("Voxelizing...");
        
        // Voxelization
        grid = voxel::Tris2VoxelGrid(tris, static_cast<double>(pitch));
        
        grid.layerHeight = static_cast<double>(pitch);
        grid.recalcSlicingParams();
        slice_data.has_grid = true;

        // Slicing
        setStatus("Slicing...");
        slice_data.slices = slice::GetSlices(grid);
        
        slice::Perimeters perim_gen;
        slice_data.perimeters_grouped = perim_gen.GetEdges(grid, slice_data.slices);
        slice_data.perimeters_flat = perim_gen.GetEdgesGeneral(grid, slice_data.slices);
        
        slice::Infill infill_gen;
        auto infill_area = infill_gen.GetInner(grid, slice_data.slices, slice_data.perimeters_flat);
        
        settings.setLineWidth(static_cast<double>(pitch));
        slice::RectilinearInfill rect_gen;
        slice_data.infill_voxels = rect_gen.GetRectilinear(grid, infill_area, settings);

        slice_data.has_slices = true;
        
        // Reset downstream
        slice_data.has_support = false;
        toolpath = toolpath::ToolpathModel();
        support_points.clear(); 
        
        dirty_grid = true;
        dirty_support = true; // cleared
        setStatus("Slicing done. Layers: " + std::to_string(grid.numLayers));

    } catch (const std::exception& e) {
        setStatus(std::string("Slice exception: ") + e.what());
    }
}

/************************************************************
 * Function: Pipeline::generateSupport
 *
 * Description:
 *   Compute support voxels based on current slices/perimeters,
 *   store supports in grouped form for toolpath conversion,
 *   and also flatten support voxels for visualization.
 *
 * Parameters:
 *   pitch - Line width in mm (used for settings)
 *
 * Preconditions:
 *   sliceData.hasSlices must be true (slicing completed)
 *
 * Effects:
 *   Updates: sliceData.supports_grouped, supportPoints
 *   Flags: dirtySupport=true
 *   Status: updated via setStatus()
 ************************************************************/
void Pipeline::generateSupport(float pitch) {
    if (!slice_data.has_slices) {
        setStatus("Please Slice first.");
        return;
    }
    try {
        setStatus("Generating support...");
        settings.setLineWidth(static_cast<double>(pitch));

        slice::Support support_gen;
        auto support_voxels = support_gen.GetSupport(grid, slice_data.perimeters_flat, slice_data.slices, settings);

        // Group supports
        slice_data.supports_grouped.assign(support_voxels.size(), {});
        support_points.clear();
        
        size_t total_support_voxels = 0;
        for (size_t i = 0; i < support_voxels.size(); ++i) {
            if (!support_voxels[i].empty()) {
                slice_data.supports_grouped[i].push_back(support_voxels[i]);
                support_points.insert(support_points.end(), support_voxels[i].begin(), support_voxels[i].end());
                total_support_voxels += support_voxels[i].size();
            }
        }

        slice_data.has_support = true;
        dirty_support = true;
        setStatus("Support generated. Voxels: " + std::to_string(total_support_voxels));
    } catch (const std::exception& e) {
        setStatus(std::string("Support exception: ") + e.what());
    }
}

/************************************************************
 * Function: Pipeline::generateToolpath
 *
 * Description:
 *   Convert perimeters/infill/supports into toolpath layers,
 *   then run the toolpath generator to produce a ToolpathModel.
 *   If supports were not generated, uses empty supports.
 *
 * Parameters:
 *   pitch - Line width in mm (used for toolpath settings)
 *
 * Preconditions:
 *   sliceData.hasSlices must be true (slicing completed)
 *
 * Effects:
 *   Updates: toolpath
 *   Flags: dirtyToolpath=true (on success)
 *   Status: updated via setStatus()
 ************************************************************/
void Pipeline::generateToolpath(float pitch) {
    if (!slice_data.has_slices) {
        setStatus("Please Slice first.");
        return;
    }
    try {

        setStatus("Generating toolpath...");
        
        std::vector<std::vector<std::vector<Vec3>>> empty_supports(grid.numLayers);
        const auto& supports_voxels = slice_data.has_support ? slice_data.supports_grouped : empty_supports;

        // Helper to scale voxel indices to world coordinates before creating Toolpath Layers
        auto scale_to_world = [&](const std::vector<std::vector<std::vector<Vec3>>>& voxel_data) {
            auto world_data = voxel_data;
            for (auto& layer : world_data) {
                for (auto& poly : layer) {
                    for (auto& pt : poly) {
                        pt.x = grid.iToX(static_cast<int>(pt.x));
                        pt.y = grid.jToY(static_cast<int>(pt.y));
                        // z is determined by layer Z, so we don't strictly need to transform pt.z here,
                        // but layers are generated based on grid.minHeight + k * layerHeight
                    }
                }
            }
            return world_data;
        };

        auto perimeters_world = scale_to_world(slice_data.perimeters_grouped);
        auto infill_world = scale_to_world(slice_data.infill_voxels);
        auto supports_world = scale_to_world(supports_voxels);

        auto layers = toolpath::convert_layers(
            perimeters_world, 
            infill_world, 
            supports_world, 
            grid.layerHeight, 
            grid.minHeight
        );

        if (layers.empty()) {
            setStatus("Layer generation yielded no geometry.");
        } else {
            settings.setLineWidth(static_cast<double>(pitch));
            
            toolpath::SimpleToolpathGenerator generator;
            toolpath = generator.generate(layers, settings);
            
            dirty_toolpath = true;
            setStatus("Toolpath generated. Layers: " + std::to_string(toolpath.getLayers().size()));
        }
    } catch (const std::exception& e) {
        setStatus(std::string("Toolpath exception: ") + e.what());
    }
}

/************************************************************
 * Function: Pipeline::exportGcode
 *
 * Description:
 *   Serialize the generated toolpath to a G-code file using
 *   the current print settings (line width derived from pitch).
 *
 * Parameters:
 *   pitch - Line width in mm (used for settings)
 *   path  - Output G-code file path
 *
 * Preconditions:
 *   toolpath must be non-empty (toolpath generated)
 *
 * Effects:
 *   Writes: file at 'path'
 *   Status: updated via setStatus()
 ************************************************************/
void Pipeline::exportGcode(float pitch, const std::string& path) {
    if (toolpath.getLayers().empty()) {
        setStatus("No toolpath. Slice first.");
        return;
    }
    try {
        settings.setLineWidth(static_cast<double>(pitch));
        
        toolpath::GCodeWriter writer;
        writer.write(path, toolpath, settings);
        
        const auto bytes = std::filesystem::file_size(path);
        setStatus(std::string("Saved ") + path + " (" + std::to_string(bytes) + " bytes)");
    } catch (const std::exception& e) {
        setStatus(std::string("Export exception: ") + e.what());
    }
}
