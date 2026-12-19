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
#define RASTER_SHADOW_TILE_SIZE 512
#define RASTER_SHADOW_ATLAS_COLUMNS 4

typedef struct RasterUniformLocation {
    int model_mat, view_mat, proj_mat;
    int view_mode, near_plane, far_plane;
    int camera_position, light_count;
    int light_kind, light_pos_dir, light_color, light_attenuation;
    int ambient, diffuse, specular;
    int shininess, emission;
    int color_texture, has_color_texture;
    int normal_texture, has_normal_texture;
    int emission_texture, has_emission_texture;
    int shadow_atlas, shadow_tiles, shadow_matrices;
    int shadow_atlas_size, shadow_tile_size, shadow_tile_columns;
} RasterUniformLocation;

typedef struct RasterSkyUniformLocation {
    int forward, right, up;
    int tan_half_fov, aspect, projection_kind;
} RasterSkyUniformLocation;

typedef struct RasterShadowAtlas {
    unsigned int fbo_id;
    unsigned int target_texture_id;
    int width, height;
    int tile_columns;
    int shadow_count;
    int light_tile[RASTER_MAX_LIGHTS];
    PT_Matrix4D light_view_proj[RASTER_MAX_LIGHTS];
} RasterShadowAtlas;

typedef struct RasterRenderer {
    PT_RasterScene scene;
    RasterGpuMesh mesh;

    unsigned int shader_program;
    RasterUniformLocation locations;
    RasterShadowAtlas shadow;

    unsigned int sky_shader_program;
    unsigned int sky_vao_id;
    RasterSkyUniformLocation sky_locations;

    unsigned int shadow_shader_program;
    int shadow_light_view_proj_location;

    RasterViewMode view_mode;
    unsigned int* texture_ids;
} RasterRenderer;

RasterRenderer raster_renderer_create(const PT_Scene* scene, const PT_AssetLib* assets);
void raster_renderer_draw(RasterRenderer* self, const PT_Camera* cam);
void raster_renderer_destroy(RasterRenderer* self);

#endif  // RASTER_H
