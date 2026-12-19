#ifndef RASTER_H
#define RASTER_H

#include "pt_camera.h"
#include "pt_raster.h"

typedef struct RasterGpuMesh {
    unsigned int vao_id;
    unsigned int vbo_id;
    unsigned int ebo_id;
    int vertex_count;
    int index_count;
} RasterGpuMesh;

typedef enum RasterViewMode {
    RASTER_VIEW_NORMAL,
    RASTER_VIEW_DEPTH,
    RASTER_VIEW_BLINN_PHONG,
} RasterViewMode;

#define RASTER_MAX_LIGHTS 16  // Must match MAX_LIGHTS in mesh.frag.

typedef struct RasterUniformLocation {
    int model_mat, view_mat, proj_mat;
    int view_mode, near_plane, far_plane;
    int camera_position, light_count;
    int light_kind, light_pos_dir, light_color, light_attenuation;
    int ambient, diffuse, specular;
    int shininess, emission;
    int color_texture, has_color_texture;
    int normal_texture, has_normal_texture;
} RasterUniformLocation;

typedef struct RasterRenderer {
    PT_RasterScene scene;
    RasterGpuMesh mesh;

    unsigned int shader_program;
    RasterUniformLocation locations;

    RasterViewMode view_mode;
    unsigned int* texture_ids;
} RasterRenderer;

RasterRenderer raster_renderer_create(const PT_Scene* scene, const PT_AssetLib* assets);
void raster_renderer_draw(RasterRenderer* self, const PT_Camera* cam);
void raster_renderer_destroy(RasterRenderer* self);

#endif  // RASTER_H
