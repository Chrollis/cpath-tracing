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

#define RASTER_UNIFORMS(X)                         \
    X(model_mat, "uModelMat")                      \
    X(view_mat, "uViewMat")                        \
    X(proj_mat, "uProjMat")                        \
    X(view_mode, "uViewMode")                      \
    X(near_plane, "uNearPlane")                    \
    X(far_plane, "uFarPlane")                      \
    X(camera_position, "uCameraPosition")          \
    X(light_count, "uLightCount")                  \
    X(light_kind, "uLightKind[0]")                 \
    X(light_pos_dir, "uLightPosDir[0]")            \
    X(light_color, "uLightColor[0]")               \
    X(light_attenuation, "uLightAttenuation[0]")   \
    X(ambient, "uAmbient")                         \
    X(diffuse, "uDiffuse")                         \
    X(specular, "uSpecular")                       \
    X(shininess, "uShininess")                     \
    X(emission, "uEmission")                       \
    X(color_texture, "uColorTexture")              \
    X(has_color_texture, "uHasColorTexture")       \
    X(normal_texture, "uNormalTexture")            \
    X(has_normal_texture, "uHasNormalTexture")     \
    X(emission_texture, "uEmissionTexture")        \
    X(has_emission_texture, "uHasEmissionTexture") \
    X(shadow_atlas, "uShadowAtlas")                \
    X(shadow_tiles, "uShadowTile[0]")              \
    X(shadow_matrices, "uShadowMatrices[0]")       \
    X(shadow_atlas_size, "uShadowAtlasSize")       \
    X(shadow_tile_size, "uShadowTileSize")         \
    X(shadow_tile_columns, "uShadowTileColumns")

#define RASTER_SKY_UNIFORMS(X)     \
    X(forward, "uCameraForward")   \
    X(right, "uCameraRight")       \
    X(up, "uCameraUp")             \
    X(tan_half_fov, "uTanHalfFov") \
    X(aspect, "uAspect")           \
    X(projection_kind, "uProjectionKind")

typedef struct RasterUniformLocation {
#define X(field, name) int field;
    RASTER_UNIFORMS(X)
#undef X
} RasterUniformLocation;

typedef struct RasterSkyUniformLocation {
#define X(field, name) int field;
    RASTER_SKY_UNIFORMS(X)
#undef X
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
