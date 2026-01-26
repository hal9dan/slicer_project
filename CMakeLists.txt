cmake_minimum_required(VERSION 3.20)
project(VoxelPrinterSlicer LANGUAGES CXX)

if(COMMAND cmake_policy)
  cmake_policy(SET CMP0003 NEW)
endif()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# ------------------------------------------------------------------------------
# MSVC Runtime Config
# ------------------------------------------------------------------------------
# Static Runtime 
if (MSVC)
  set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded")
endif()

include(FetchContent)
enable_testing()

# ------------------------------------------------------------------------------
# GoogleTest
# ------------------------------------------------------------------------------
FetchContent_Declare(
  googletest
  URL https://github.com/google/googletest/archive/refs/tags/v1.15.2.zip
)
# Force GTest to use static CRT (/MT) to match the project
set(gtest_force_shared_crt OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

# ------------------------------------------------------------------------------
# GLFW (FetchContent)
# ------------------------------------------------------------------------------
FetchContent_Declare(
  glfw
  GIT_REPOSITORY https://github.com/glfw/glfw.git
  GIT_TAG        3.3.9
)
set(GLFW_BUILD_DOCS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(GLFW_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)

FetchContent_MakeAvailable(glfw)

# ------------------------------------------------------------------------------
# GLEW (FetchContent)
# ------------------------------------------------------------------------------
FetchContent_Declare(
  glew
  URL https://github.com/nigels-com/glew/releases/download/glew-2.2.0/glew-2.2.0.zip
)

# Robustly load GLEW, handling the 'build/cmake' subdirectory if present
FetchContent_GetProperties(glew)
if(NOT glew_POPULATED)
  FetchContent_Populate(glew)
  set(glew_SOURCE_DIR "${glew_SOURCE_DIR}") # Ensure scope visibility
  
  if(EXISTS "${glew_SOURCE_DIR}/build/cmake/CMakeLists.txt")
    add_subdirectory("${glew_SOURCE_DIR}/build/cmake" "${glew_BINARY_DIR}")
  else()
    add_subdirectory("${glew_SOURCE_DIR}" "${glew_BINARY_DIR}")
  endif()
  
  if(TARGET glew_s AND NOT TARGET libglew_static)
      add_library(libglew_static ALIAS glew_s)
  endif()
endif()

# ------------------------------------------------------------------------------
# ImGui Sources
# ------------------------------------------------------------------------------
set(IMGUI_DIR "${CMAKE_SOURCE_DIR}/src/vendor/imgui")
set(IMGUI_SRC
    "${IMGUI_DIR}/imgui.cpp"
    "${IMGUI_DIR}/imgui_demo.cpp"
    "${IMGUI_DIR}/imgui_draw.cpp"
    "${IMGUI_DIR}/imgui_widgets.cpp"
    "${IMGUI_DIR}/imgui_tables.cpp"
    "${IMGUI_DIR}/imgui_impl_glfw.cpp"
    "${IMGUI_DIR}/imgui_impl_opengl3.cpp"
)

# System LIBS
set(WIN_SYS_LIBS opengl32 user32 gdi32 shell32)

# Core Library: voxprint_core
add_library(voxprint_core
    src/Voxelizer.cpp
    src/MeshIO.cpp

    # toolpath / generator sources
    src/ToolpathGenerator.cpp
    src/SimpleToolpathGenerator.cpp
    src/AlignedSeamsToolpathGenerator.cpp
    src/GCode.cpp

    # slicing / slice -> geometry producers
    src/Infill.cpp
    src/InfillRectilinear.cpp
    src/Perimeters.cpp
    src/Support.cpp
    src/SliceLayers.cpp
)

target_include_directories(voxprint_core
    PUBLIC  ${CMAKE_SOURCE_DIR}/include
    PRIVATE ${CMAKE_SOURCE_DIR}/src
)

target_compile_features(voxprint_core PUBLIC cxx_std_20)

if (MSVC)
  add_compile_options(/utf-8 /W4 /EHsc)
  target_compile_options(voxprint_core PRIVATE $<$<CONFIG:Release>:/O2>)
endif()

# CLI Integration Smoke Test
add_executable(integration_test src/integration_test.cpp)
target_link_libraries(integration_test PRIVATE voxprint_core)
set_target_properties(integration_test PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_SOURCE_DIR}/app"
)

# Unit Tests
add_subdirectory(tests)
target_link_libraries(test_voxelizer PRIVATE voxprint_core)
add_test(NAME voxelizer COMMAND test_voxelizer)

# Main Application
add_executable(app
    src/main.cpp
    src/GUIApplication.cpp
    src/Pipeline.cpp
    src/UI.cpp
    src/Viewer.cpp
    src/PointCloudRenderer.cpp
    src/ErrorHandling.cpp
    src/Shader.cpp
    src/vendor/stb_image/stb_image.cpp
    ${IMGUI_SRC}
)

# Include paths. 
target_include_directories(app PRIVATE
    "${CMAKE_SOURCE_DIR}/src/vendor"
    "${CMAKE_SOURCE_DIR}/src"
    "${CMAKE_SOURCE_DIR}/include"
    "${IMGUI_DIR}"
    "${glew_SOURCE_DIR}/include" 
)

set_target_properties(app PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_SOURCE_DIR}/app"
)

# Linking:
# 'libglew_static' is the actual CMake target name for static GLEW.
# 'glew32s' is just the output filename, NOT the target name.
# Linking against the target ensures CMake handles paths/dependencies correctly.
target_link_libraries(app PRIVATE
    voxprint_core
    glfw
    libglew_static
    ${WIN_SYS_LIBS}
)

# Definitions needed for Static GLEW
target_compile_definitions(app PRIVATE GLEW_STATIC)

# Post-Build
add_custom_command(TARGET app POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_SOURCE_DIR}/res"
        "$<TARGET_FILE_DIR:app>/res"
)
