/************************************************************
 * File: main.cpp - Main entry point for the application
 * Compilation: CMake, C++20
 * Dependencies: GUIApplication.h
 ************************************************************/
#include "GUIApplication.h"
/************************************************************
 * Function: main
 *
 * Description:
 *   Program entry point for the voxprint GUI application.
 *   Responsible for creating the App instance, initializing
 *   all subsystems (GLFW, OpenGL, ImGui, Viewer, Pipeline),
 *   and entering the main application loop.
 *
 * Parameters:
 *   argc - Number of command-line arguments
 *   argv - Array of command-line argument strings
 *
 * Returns:
 *   0 on successful execution
 *   1 if initialization fails
 ************************************************************/
int main(int argc, char** argv) {
    GUIApplication app;
    if (app.init() != 0) {
        return 1;
    }
    app.run();
    return 0;
}