#pragma once
#include <string>
#include <vector>
#include "DataTypes.h"

namespace voxprint::mesh {

using ::voxprint::Triangle;

// Load STL
bool load_stl(const std::string& path, std::vector<Triangle>& tris);

} // namespace voxprint::mesh
