#pragma once

#include "Pipeline.h" 

class UI {
public:
    // UI State
    char stlPath[512] = "1.stl";
    float pitch = 0.4f;
    int curSlice = -1; // -1 = all

    // Draw method updates UI and controls Pipeline
    void draw(Pipeline& pipeline);
};
