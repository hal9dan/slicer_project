add_executable(test_voxelizer
    ${CMAKE_CURRENT_SOURCE_DIR}/voxel/test_voxelizer.cpp
)

target_link_libraries(test_voxelizer
    PRIVATE
      voxprint_core         
      gtest_main      
)

target_include_directories(test_voxelizer
    PRIVATE
      ${CMAKE_SOURCE_DIR}/src
)

add_test(NAME voxelizer_test COMMAND test_voxelizer)