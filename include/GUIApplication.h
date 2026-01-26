#pragma once

#include "imgui/imgui.h"
#include "imgui/imgui_impl_glfw.h"
#include "imgui/imgui_impl_opengl3.h"

#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <iostream>
#include <memory> 

#include "Pipeline.h"
#include "Viewer.h"
#include "UI.h"

class GUIApplication {
public:
    GUIApplication() = default;
    ~GUIApplication();

    int init();
    void run();

private:
    void cleanup();

    GLFWwindow* window = nullptr;
    
    // Components
    Pipeline pipeline; 
    UI ui;
    std::unique_ptr<Viewer> viewer; 
};