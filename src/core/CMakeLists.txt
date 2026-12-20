find_package(OpenMP REQUIRED)

set(CORE_SOURCES
    pt_assert.c
    pt_assets.c
    pt_bvh.c
    pt_camera.c
    pt_color.c
    pt_geometry.c
    pt_light.c
    pt_list.c
    pt_maths.c
    pt_medium.c
    pt_path.c
    pt_pbr.c
    pt_random.c
    pt_raster.c
    pt_scene.c
    pt_shapes.c
    pt_texture.c
    pt_uss.c
)

add_library(cpath_core STATIC ${CORE_SOURCES})
target_include_directories(cpath_core PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include")
target_link_libraries(cpath_core PUBLIC OpenMP::OpenMP_C)

if(NOT WIN32)
    target_link_libraries(cpath_core PUBLIC m)
endif()

cpath_enable_warnings(cpath_core)
