# MECH524 Project: Voxel Printer Slicer

## Basic Information
- **Language Used:** C++
- **IDE Used:** Visual Studio Code
- **Compiler Used:** MSVC
- **Standard Used:** C++20  
- **Compilation:** CMake
---
## Backgrounds


## Data Structure
### Voxelization
```
// Voxelization Data Structure
// one set of points(coordinates)
struct Vec3 { double x, y, z; };

// Triangle consists of 3 points
struct Triangle { Vec3 v1, v2, v3; };

// the Axis-Aligned Bounding Box;  
struct AABB { Vec3 min, max; }; // min corner; max corner
```
### Slicing
Slicing contains extracting layers from the voxel file, and turning them into
useful vectors like perimeters, infill, support
```
// Slicing Data Structure
std::vector<std::vector<Vec3>>;            // vector return types

// Variables use data defined in Voxelization section
double layerHeight;
double minHeight = origin.z;
double maxHeight = kToZ(nz - 1);
int numLayers = static_cast<int>(std::floor((maxHeight - minHeight) / layerHeight)) + 1;
double extrusionWidth;
```
### Toolpath
Tool path cotains the points, as well as MoveType(Travel/Extrude) and feed speed
```
// Toolpath Data Structure (minimized, without methods)
struct ToolpathSegment {
    Vec3 start;
    Vec3 end;
    double extrusion = 0.0;
    TrajectoryType trajectory = TrajectoryType::linear;
};

struct ContinuousLine {
    std::vector<ToolpathSegment> segments;
};

class ToolpathLayer {
    double z = 0.0;
    std::vector<ContinuousLine> perimeters;
    std::vector<ContinuousLine> infills;
    std::vector<ContinuousLine> supports;
};

class ToolpathModel {
    std::vector<ToolpathLayer> layers;
};
```

## PartA.1: Voxelization

### Voxelization Slicing
- Traditional slicing cuts triangles using a geometric plane and computes the exact intersection lines.

- Voxel slicing instead builds a 3D grid of voxels across the entire space.

- For each triangle, it checks whether its Axis-Aligned Bounding Box (AABB) overlaps with the AABB of each voxel.   
```
// Axis-Aligned overlap test (triangle AABB overlap check)
bool triBoxOverlap(const Triangle& tri, const AABB& box)
```
- If they overlap, that voxel is marked as “occupied” (1); otherwise, it’s empty (0). Each layer of voxels can thus be represented as a 2D bitmap of occupancy values.

- Compared to plane-based slicing, voxel slicing behaves more like “3D slicing”, capturing volumetric occupancy rather than precise geometric intersections.

### STL
STL(Standard Tessellation Language)
- Just a triangle mesh, each facet in the STL file is an independent triangle (Triangle{v1, v2, v3}).
- They do not contain any topology information (no connectivity list); it’s simply a collection of points and triangular faces.

- When an STL file is exported, triangles are usually written out in the model’s scan or tessellation order,
but **this order has no geometric meaning**.

#### Parsing STL files
- file loader
- specifc determination of ASCII/Binary STL
- convert the into `std::vector<Triangle>`

### AABB(Axis-Aligned Bounding Box)
- An AABB is the smallest rectangular box (cuboid) that completely contains a 3D object, where the box’s faces are aligned with the X, Y, and Z axes.
- defined by two points:  
**min corner** `(xmin, ymin, zmin)`   
**max corner** `(xmax, ymax, zmax)`   

### Voxel3DGrid
- A 3D binary grid (voxel volume) aligned with axes (X→i, Y→j, Z→k). Each voxel is a cube of edge length pitch (mm). occ marks whether a voxel is “on” (inside/solid or surface, depending on your convention).  
 ![voxel](./images/Voxels.svg.png)  

- nx, ny, nz: number of voxels along X, Y, Z.

- pitch: voxel size (same along all axes). E.g., pitch=0.5 mm means each voxel is a 0.5×0.5×0.5 mm cube.

#### **index and occ**
- The grid doesnt store the entity(memory) of each voxels so we dont have struct for voxel
- 3D linear indexing is applied so that voxels can be "stored" by:
```
// sparse encoding:
    std::vector<uint8_t> occ; // 0/1 occupancy, size = nx*ny*nz
    //linear 3D indexing layout: all X of a row → then next Y row → then next Z slice.
    // X-fastest, them Y, then Z
    inline int idx(int i,int j,int k) const { return (k*ny + j)*nx + i; } 

    // grid index from world
    inline int worldToI(double x) const { return (int)floor((x - origin.x)/pitch); }
    inline int worldToJ(double y) const { return (int)floor((y - origin.y)/pitch); }
    inline int worldToK(double z) const { return (int)floor((z - origin.z)/pitch); }

    // world from grid origin
    inline double iToX(int i) const { return origin.x + (i + 0.5)*pitch; }
    inline double jToY(int j) const { return origin.y + (j + 0.5)*pitch; }
    inline double kToZ(int k) const { return origin.z + (k + 0.5)*pitch; }
```
- any attributes of voxel can be calculated through the index
```
int i = 12, j = 7, k = 5;
Vec3 center{
  origin.x + (i + 0.5) * pitch,
  origin.y + (j + 0.5) * pitch,
  origin.z + (k + 0.5) * pitch
};
```
```
Vec3 cmin = {origin.x + i*pitch, origin.y + j*pitch, origin.z + k*pitch};
Vec3 cmax = {cmin.x + pitch, cmin.y + pitch, cmin.z + pitch};
```

#### **origin and center**
- origin: world coordinate (in mm) of the grid cell (0,0,0) corner convention. You’ll typically sample voxel centers at:  
  ``center(i) = origin + (i + 0.5) * pitch  (per axis)``

- origin: for coordinates calculation and positioning  
center: for toolpath connecting and generating



## PartB: Slicing

### Slices
- Takes the voxel file and searches coordinates within each layer (z index) to see if it is occupied.
- If it is, then that coordinate is placed into a 2D vector std::vector<std::vector<Vec3>>.
- the outer vector is a fixed size (number of slices) and the inner is defined by how many occupied coordinates exist in that layer.

### Perimeters (walls)
- Searches the "slices" vector for coordinates that do not have all adjacent coordinates occupied, which means it is an edge.
- a 2D and 3D vector are returned.
- The 3D vector uses breadth-first search method to store the coordinates in an order that toolpath generation can follow.
- the 2D vector is used in support and infill generation where stored order does not matter.

### Infill
- Uses the "slices" and "perimeters" vectors, subtracting them from each other so that only the inner area remains
- Uses hashing for easy lookup to see if both vectors contain a value, if not then it is added to infill area vector.
- Infill area vector can easily be used to create new classes of more infill types.
  
Rectilinear: traverses the defined infill area in each slice by i and j, alternating each layer i+1 j+/-1 to get +/- 45 degrees
```
+-------------------+
| \ \ \ \ \ \ \ \  |
|  \ \ \ \ \ \ \ \ |
| \ \ \ \ \ \ \ \  |
|  \ \ \ \ \ \ \ \ |
| \ \ \ \ \ \ \ \  |
+-------------------+
```

### Support
- Uses the "slices" vector to compare coordinates between layers k and k+1, detecting if an overhang angle is smaller than the threshold
```
  angle = std::atan(layerHeight / horizontalDistance) * 180.0 / std::numbers::pi
 ``` 
- e.g. overhang threshold is 30 degrees for printability, if a section has a cantilever (0 degrees), it will be flagged
- generates support straight down from the location to the base or until it reaches an occupied coordinate below

## Part C: Toolpath

The toolpath generator converts the sliced voxel data into a sequence of printer commands (G-code) that the 3D printer can execute layer by layer.

### Layer to Line Segments Conversion
- The perimeter, infill, and support are passed as 3D vectors of groups of ordered coordinates for each layer. Where each group is a continuous shape or line that is disconnected from any other group.

```
=============Layer 1==============
                       +---------+
+---------+            |         |
|         |            | group 2 |
| group 1 |            |         |
|         |            +---------+
+---------+

=============Layer 2==============
                     +---------+
  +---------+        |         |
  |         |        | group 2 |
  | group 1 |        |         |
  |         |        +---------+
  +---------+

```
- Each group of coordinates is converted into a ContinuousLine object, which contains multiple ToolpathSegment objects connecting each coordinate in order.
- The extrusion amount for each segment is calculated based on the distance between the two coordinates and the printer's extrusion settings (nozzle diameter, layer height, filament diameter).
- The final toolpath for the model is stored as a ToolpathModel object containing multiple ToolpathLayer objects, each with its own perimeters, infills, and supports, which are ContinuousLine objects.

## Polymorphism Strategy
- The base class ToolpathGenerator defines a common interface for generating toolpaths from sliced voxel data.
- Derived classes (e.g., SimpleToolpathGenerator, AlignedSeamsToolpathGenerator) implement specific strategies for line generation, allowing easy extension and customization of toolpath generation methods without modifying other interacting code.

### G-code Generation and Export
- The gcode writer produces standard G-code commands, including instructions for initialization and completion in addition to movement and extrusion.
- The writer iterates through each layer and travels without extrusion (G0) to the corresponding Z height.
- For each layer, the writer iterates through its ContinuousLine objects, travelling (G0) to the first point, then generating G1 commands for each segment with the appropriate XY coordinates and extrusion values.

## Testing

## PartA.2 GUI
A simple interactive GUI is achieved for loading STL meshes, voxelizing them, performing slicing and toolpath generation, and visualizing voxel data using an OpenGL point cloud renderer. The GUI is built with **Dear ImGui**, and rendering is powered by **OpenGL**.

### Interactive GUI (Dear ImGui)
The interface provides a linear workflow control panel:
- **Input Controls**:
  - **STL Path**: Text buffer to specify the model file to load.
  - **Pitch**: Numeric setting for voxel size/layer height/width.
  
- **Workflow Buttons**:
  - **`Load STL`**: Parses the specified STL file and prepares it for processing.
  - **`Voxelize & Slice`**: Voxelize the mesh -> slice the voxel grid -> generate perimeters and infill.
  - **`Generate Support`**: Analyzes the voxel grid for overhangs and generates support structures (visualized in green).
  - **`Generate Toolpath`**: Compiles perimeters, infill, and supports into ordered toolpath layers.
  - **`Export G-code`**: Serializes the toolpath into a `.gcode` file for 3D printing.

- **Visualization Controls**:
  - **Slice Slider**: Allows stepping through individual Z-layers (`k`-index) to inspect internal geometry, or viewing the entire model (`-1`).
  - **Real-time Status**: Displays immediate feedback on current operations (e.g., voxel count, layer count, errors).

### OpenGL-Based Point Cloud Rendering

- Real-time visualization of voxel grids using a custom, Cherno-style `PointCloudRenderer`.
- Adjustable slice view: Show a specific k-slice or show overall pointcloud(slice -1).
- GPU-accelerated Vertex Buffer Objects (VBOs) + Vertex Array Objects (VAOs) pipeline.

### OOP Architecture
The GUI follows a modular OOP design, splitting responsibilities into distinct classes:

- **GUIApplication**: Managing the application lifecycle (init, run, cleanup), window creation, and the main event loop.
- **Pipeline**: Encapsulates the core processing logic (load, voxelize, slice, support, toolpath). It maintains the state of the manufacturing process and exposes high-level operations to the UI.
- **UI**: Handles the ImGui-based user interface, drawing controls (buttons, sliders) and relaying user actions to the `Pipeline`.
- **Viewer**: Manages the 3D visualization. It coordinates multiple `PointCloudRenderer` instances (one for the main model, one for supports) and handles rendering state updates.
- **PointCloudRenderer**: A custom OpenGL wrapper for rendering voxel data using VBOs, VAOs and shaders.

## Support Integration (Work in Progress)

Support generation logic has been integrated into the pipeline.   
However, full visualization in the GUI is still under active development. While the support algorithm itself is implemented, rendering support structures correctly in the OpenGL viewer proved more complex than expected due to matrix transformations and projection handling.  
Several approaches were explored, including AI-assisted debugging, but this part remains an area for further optimization and refinement.

## Run
```
bash:
.\app.exe 
```
