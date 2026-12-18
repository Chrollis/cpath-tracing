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

typedef struct RasterRenderer {
    PT_RasterScene scene;
    RasterGpuMesh mesh;

    unsigned int shader_program;
    int model_location;
    int view_location;
    int projection_location;
    int view_mode_location;

    RasterViewMode view_mode;
} RasterRenderer;

RasterRenderer raster_renderer_create(const PT_Scene* scene, const PT_AssetLib* assets);
void raster_renderer_draw(RasterRenderer* self, const PT_Camera* cam);
void raster_renderer_destroy(RasterRenderer* self);

#endif  // RASTER_H
