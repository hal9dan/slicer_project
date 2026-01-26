/************************************************************
 * File: UI.cpp - ImGui window and control logic
 * Compilation: CMake, C++20
 * Dependencies: ImGui, UI.h
 ************************************************************/
// Includes
#include "UI.h"
#include "imgui/imgui.h"

void UI::draw(Pipeline& pipeline) {
    ImGui::Begin("voxprint control");

    ImGui::InputText("STL path", stlPath, IM_ARRAYSIZE(stlPath));
    ImGui::InputFloat("Pitch (mm)", &pitch, 0.01f, 0.1f, "%.3f");
    if (pitch <= 0.0f) pitch = 0.01f;

    if (ImGui::Button("Load STL")) {
        pipeline.loadStl(stlPath);
    }

    if (ImGui::Button("Voxelize & Slice")) {
        pipeline.voxelizeAndSlice(pitch);
    }

    if (ImGui::Button("Generate Support")) {
        pipeline.generateSupport(pitch);
    }

    if (ImGui::Button("Generate Toolpath")) {
        pipeline.generateToolpath(pitch);
    }

    if (ImGui::Button("Export G-code")) {
        pipeline.exportGcode(pitch, "out.gcode");
    }

    ImGui::Separator();

    // Slice controls
    if (pipeline.grid.nz > 0) {
        int maxSlice = pipeline.grid.nz - 1;
        int oldSlice = curSlice;
        
        if (ImGui::SliderInt("Slice (k)", &curSlice, -1, maxSlice, "%d")) {
            if (curSlice < -1)        curSlice = -1;
            if (curSlice > maxSlice)  curSlice = maxSlice;
        }

        // Mark grid dirty if slice changed
        if (curSlice != oldSlice) {
            pipeline.dirty_grid = true; 
        }

        ImGui::SameLine();
        if (ImGui::Button("All slices")) {
            curSlice = -1;
            pipeline.dirty_grid = true;
        }

        ImGui::Text("Current: %d / %d  (-1 = all)", curSlice, maxSlice);
    } else {
        ImGui::Text("No voxel grid yet.");
    }

    ImGui::Separator();
    ImGui::TextWrapped("Status: %s", pipeline.status.c_str());

    ImGui::End();
}
