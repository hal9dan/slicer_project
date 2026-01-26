/************************************************************
 * File: GUIApplication.cpp - GUIApplication class implementation integrating pipeline, viewer, and UI
 * Compilation: CMake, C++20
 * Dependencies: imgui, glew, glfw, Pipeline.h, Viewer.h, UI.h
 ************************************************************/
// ================== Includes ==================
#include "GUIApplication.h"

// Destructor
GUIApplication::~GUIApplication() { 
    cleanup(); 
}

// Initialize Application
int GUIApplication::init() {
    // Initialize GLFW
    std::cout << "Starting application..." << std::endl;
    if (!glfwInit()) {
        std::cerr << "Failed to init GLFW\n";
        return 1;
    }
    
    const char* glsl_version = "#version 130";
    window = glfwCreateWindow(800, 800, "voxprint viewer", nullptr, nullptr);
    if (!window) {
        std::cerr << "Failed to create window\n";
        glfwTerminate();
        return 1;
    }
    glfwMakeContextCurrent(window);
    glfwSwapInterval(1); // Enable vsync

    // Initialize GLEW
    glewExperimental = GL_TRUE;
    if (glewInit() != GLEW_OK) {
        std::cerr << "Failed to init GLEW\n";
        return 1;
    }

    // Initialize ImGui
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGui::StyleColorsDark();
    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui_ImplOpenGL3_Init(glsl_version);

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_PROGRAM_POINT_SIZE);

    // Initialize Viewer now that GL context exists
    viewer = std::make_unique<Viewer>("res/shaders/PointCloud.shader");

    return 0;
}

// Run Application Loop
void GUIApplication::run() {
    while (!glfwWindowShouldClose(window)) {
        glfwPollEvents();

        // ImGui Frame
        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();

        // Draw UI (pass pipeline)
        // UI controls pipeline data and sets flags, it also holds its own state for inputs (pitch, curSlice)
        ui.draw(pipeline);

        // Sync Viewer with Pipeline data
        // Viewer needs current slice from UI to filter the grid view
        viewer->sync(pipeline, ui.curSlice);

        // Render 3D Scene
        int w, h;
        glfwGetFramebufferSize(window, &w, &h);
        glViewport(0, 0, w, h);
        glClearColor(0.1f, 0.1f, 0.12f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        viewer->draw();

        // Render ImGui
        ImGui::Render();
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

        glfwSwapBuffers(window);
    }
}

// Cleanup Resources
void GUIApplication::cleanup() {
    if (window) {
        ImGui_ImplOpenGL3_Shutdown();
        ImGui_ImplGlfw_Shutdown();
        ImGui::DestroyContext();
        glfwDestroyWindow(window);
        glfwTerminate();
        window = nullptr;
    }
}

