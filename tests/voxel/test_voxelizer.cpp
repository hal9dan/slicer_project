// tests/voxel/test_voxelizer.cpp
#include <gtest/gtest.h>
#include <vector>
#include <cmath>
#include <DataTypes.h>
#include <VoxelTypes.h>
#include <Voxelizer.h>

using namespace voxprint::voxel;

// helper: [0,1]^3 unit cube triangles
static std::vector<Triangle> make_unit_cube_tris() {
    std::vector<Triangle> cube = {
        // +Z
        {{0,0,1},{1,0,1},{1,1,1}}, {{0,0,1},{1,1,1},{0,1,1}},
        // -Z
        {{0,0,0},{1,1,0},{1,0,0}}, {{0,0,0},{0,1,0},{1,1,0}},
        // +X
        {{1,0,0},{1,1,1},{1,1,0}}, {{1,0,0},{1,0,1},{1,1,1}},
        // -X
        {{0,0,0},{0,1,0},{0,0,1}}, {{0,1,0},{0,1,1},{0,0,1}},
        // +Y
        {{0,1,0},{1,1,1},{1,1,0}}, {{0,1,0},{0,1,1},{1,1,1}},
        // -Y
        {{0,0,0},{1,0,0},{1,0,1}}, {{0,0,0},{1,0,1},{0,0,1}},
    };
    return cube;
}

// count occupancy
static int count_occ(const VoxelGrid3D& g) {
    int c=0; for (auto v: g.occ) if (v) ++c; return c;
}

// Test 1：AABB minimum/maximum check
TEST(Voxelizer_AABB, UnitCubeExtents) {
    auto tris = make_unit_cube_tris();
    auto box  = ComputeAABB(tris);
    // expectation：min=(0,0,0), max=(1,1,1)
    EXPECT_NEAR(box.min.x, 0.0, 1e-12);
    EXPECT_NEAR(box.min.y, 0.0, 1e-12);
    EXPECT_NEAR(box.min.z, 0.0, 1e-12);
    EXPECT_NEAR(box.max.x, 1.0, 1e-12);
    EXPECT_NEAR(box.max.y, 1.0, 1e-12);
    EXPECT_NEAR(box.max.z, 1.0, 1e-12);
}

// Test 2：triBoxOverlap check
TEST(Voxelizer_Overlap, TangencyCases) {
    // Creating a triangle that lies in the z-plane
    Triangle tri{{0,0,0},{1,0,0},{0,1,0}};

    // Creating various Bounding Box to test different Tangency cases 
    // (a) Face tangency: box touches the triangle plane at z = 0
    AABB faceTouch{{0,0,0}, {1,1,1}};
    EXPECT_TRUE(TriBoxOverlap(tri, faceTouch));

    // (b) Edge tangency: a thin slab intersecting the triangle's edge at y = 0
    AABB edgeTouch{{0.2, 0.0, 0.0}, {0.8, 0.2, 0.1}};
    EXPECT_TRUE(TriBoxOverlap(tri, edgeTouch));

    // (c) Vertex tangency: tiny box enclosing the triangle vertex (0,0,0)
    AABB vertexTouch{{-1e-9, -1e-9, -1e-9}, {1e-9, 1e-9, 1e-9}};
    EXPECT_TRUE(TriBoxOverlap(tri, vertexTouch));
}

// Test 3：Tris2VoxelGrid Voxel Occupancy Scaling with Resolution
TEST(Voxelizer_Surface, OccupancyScaling) {
    auto tris = make_unit_cube_tris();

    // Different voxel pitches
    // coarse resolution
    double p1 = 0.5;
    auto g1 = Tris2VoxelGrid(tris, p1);
    int occ1 = count_occ(g1);

    // finer resolution
    double p2 = 0.25;
    auto g2 = Tris2VoxelGrid(tris, p2);
    int occ2 = count_occ(g2);

    // Basic sanity checks
    EXPECT_GT(occ1, 0);
    EXPECT_GT(occ2, 0);
    EXPECT_LE(occ1, g1.nx * g1.ny * g1.nz);
    EXPECT_LE(occ2, g2.nx * g2.ny * g2.nz);

    // For surface voxelization, occupancy roughly scales with 1/p^2.
    // Theoretical ratio: (p1/p2)^2 = 4. Give a tolerance: at least ×3.
    EXPECT_GE(occ2, 3 * occ1);

    // Occupancy should appear mainly in boundary layers.
    // Check that at least one of the boundary slices contains voxels.
    auto layer_has_occ = [](const VoxelGrid3D& g, int k){
        for (int j=0;j<g.ny;++j)
         for (int i=0;i<g.nx;++i)
           if (g.occ[g.idx(i,j,k)]) return true;
        return false;
    };
    EXPECT_TRUE(layer_has_occ(g1, 0) || layer_has_occ(g1, g1.nz-1));
    EXPECT_TRUE(layer_has_occ(g2, 0) || layer_has_occ(g2, g2.nz-1));
}
