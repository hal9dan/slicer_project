#define _USE_MATH_DEFINES
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <fstream>
#include <limits>
#include <stdexcept>
#include <vector>
#include <cstring>
#include <iomanip>
#include <sstream>
#include <iostream>
#include <filesystem> // Added for robust file size checking

#include "voxprint.h" 

namespace voxprint::mesh {

// helper func
static inline bool starts_with(const std::string& s, const char* prefix){
    return s.rfind(prefix, 0) == 0;
}

// check ASCII vs Binary:
// Reads start of file to detect "solid" keyword or non-ASCII chars
static bool guess_ascii_stl(const std::string& path) {
    std::ifstream ifs(path, std::ios::binary);
    if (!ifs) return false;

    // Check file size first. Binary STL is 80 header + 4 count + N * 50.
    // So (FileSize - 84) % 50 == 0 is a strong hint for Binary.
    ifs.seekg(0, std::ios::end);
    auto size = ifs.tellg();
    ifs.seekg(0, std::ios::beg);

    // If size is huge, reading 512 bytes is fine.
    char buffer[512];
    std::memset(buffer, 0, 512);
    ifs.read(buffer, 512);
    std::string head(buffer, static_cast<size_t>(ifs.gcount()));

    // ASCII STL must start with "solid"
    bool has_solid = (head.size() >= 5 && starts_with(head, "solid"));
    
    // However, some binary files also start with "solid" (bad practice, but exists).
    // We check for "facet" which is required in ASCII but rare in Binary header.
    if (has_solid) {
        if (head.find("facet") != std::string::npos || head.find("FACET") != std::string::npos) {
            return true; // Likely ASCII
        }
    }

    // Binary fallback
    return false; 
}

// parsing ASCII STL 
static bool parse_ascii_stl(const std::string& path, std::vector<Triangle>& out) {
    std::ifstream in(path);
    if (!in) return false;

    std::string line;
    Triangle tri{};
    int vcount = 0;
    out.clear();

    while (std::getline(in, line)) {
        // remove whitespace mess
        if (line.empty()) continue;
        
        // Fast skip comments/ends
        if (line.length() < 6) continue; 

        // Normalize to lowercase for checking keywords
        // (Optimization: only lower what we need or check case-insensitive)
        std::string low = line;
        // Replacing tabs with spaces
        std::replace(low.begin(), low.end(), '\t', ' ');
        
        // Trim leading spaces
        size_t start = low.find_first_not_of(" ");
        if (start == std::string::npos) continue;
        const char* p = low.c_str() + start;

        // Check for "vertex"
        if (strncmp(p, "vertex", 6) == 0 || strncmp(p, "VERTEX", 6) == 0) {
            std::istringstream iss(line); // Use original line for data to preserve precision
            std::string tok;
            iss >> tok; // skip "vertex" string (or whatever it was)
            
            // Advance past "vertex" in the stream if it wasn't consumed correctly above
            // Actually, iss >> tok consumes the first word.
            // If the line was "  vertex 1.0 2.0 3.0", tok is "vertex".
            
            double x, y, z;
            if (iss >> x >> y >> z) {
                if (vcount == 0) tri.v1 = {x, y, z};
                else if (vcount == 1) tri.v2 = {x, y, z};
                else if (vcount == 2) tri.v3 = {x, y, z};
                vcount++;
            }

            if (vcount == 3) {
                out.push_back(tri);
                vcount = 0;
            }
        }
    }
    return !out.empty();
}

// Parsing Binary STL
#pragma pack(push, 1)
struct BinTri { float n[3]; float v1[3]; float v2[3]; float v3[3]; uint16_t attr; };
#pragma pack(pop)

static bool parse_binary_stl(const std::string& path, std::vector<Triangle>& out) {
    std::ifstream in(path, std::ios::binary);
    if (!in) return false;

    // Get file size for diagnostics
    in.seekg(0, std::ios::end);
    size_t file_size = in.tellg();
    in.seekg(0, std::ios::beg);

    // 80 bytes header
    if (file_size < 84) {
        std::cerr << "[parse_binary] File too small (" << file_size << " bytes)\n";
        return false;
    }

    char header[80];
    in.read(header, 80);

    // Number of triangles
    uint32_t ntri = 0;
    in.read(reinterpret_cast<char*>(&ntri), 4);

    // Sanity check size
    size_t expected_size = 84 + ntri * 50;
    if (file_size != expected_size) {
        std::cout << "[parse_binary] WARNING: File size mismatch. Header claims " << ntri 
                  << " triangles (" << expected_size << " bytes), but file is " 
                  << file_size << " bytes. Attempting to read anyway.\n";
    }

    out.reserve(out.size() + ntri);
    
    BinTri bt;
    for (uint32_t i = 0; i < ntri; ++i) {
        // LENIENT READ: We try to read. If we fail, we stop, but we KEEP what we got.
        if (!in.read(reinterpret_cast<char*>(&bt), sizeof(BinTri))) {
            std::cerr << "[parse_binary] Stream ended unexpectedly at triangle " << i 
                      << "/" << ntri << ". Preserving loaded geometry.\n";
            break; 
        }

        Triangle t;
        // STL is float (32-bit), we convert to double (64-bit)
        t.v1 = { (double)bt.v1[0], (double)bt.v1[1], (double)bt.v1[2] };
        t.v2 = { (double)bt.v2[0], (double)bt.v2[1], (double)bt.v2[2] };
        t.v3 = { (double)bt.v3[0], (double)bt.v3[1], (double)bt.v3[2] };
        out.push_back(t);
    }

    // If we got *any* triangles, we consider it a success, even if the file was truncated.
    return !out.empty();
}

// unified loading: load_stl
bool load_stl(const std::string& path, std::vector<Triangle>& tris) {
    tris.clear();
    
    if (!std::filesystem::exists(path)) {
        std::cerr << "Error: File not found: " << path << "\n";
        return false;
    }

    // 1. Guess format
    bool is_ascii = guess_ascii_stl(path);
    
    bool ok = false;

    // 2. Try preferred format
    if (is_ascii) {
        // std::cout << "[load_stl] Detected ASCII format.\n";
        ok = parse_ascii_stl(path, tris);
    } else {
        // std::cout << "[load_stl] Detected Binary format.\n";
        ok = parse_binary_stl(path, tris);
    }

    // 3. Fallback logic: If preferred failed AND returned no data, try the other
    if (!ok && tris.empty()) {
        std::cerr << "[load_stl] Primary parse failed, trying fallback...\n";
        if (is_ascii) {
            ok = parse_binary_stl(path, tris); // Maybe it was binary with "solid" header
        } else {
            ok = parse_ascii_stl(path, tris); // Unlikely but possible
        }
    }

    // 4. Final check
    if (tris.empty()) {
        std::cerr << "[load_stl] Failed to load any geometry from " << path << "\n";
        return false;
    }

    // If we have triangles, we return true, even if 'ok' was technically false 
    // (e.g. truncated binary file)
    return true;
}

} // namespace voxprint::mesh