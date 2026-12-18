#ifndef PT_RASTER_H
#define PT_RASTER_H

#include "pt_assets.h"
#include "pt_scene.h"

#define PT_RASTER_OBJECT_FLAG_DOUBLE_SIDED 1u

typedef struct PT_RasterObject {
    int begin, end;  // Index range [begin, end), ready for indexed drawing.
    int material_index;
    uint32_t flags;
} PT_RasterObject;

typedef struct PT_RasterScene {
    PT_List vertices, indices;
    PT_List objects;
    PT_List materials, textures;
    PT_List lights;
} PT_RasterScene;

typedef struct PT_RasterMaterial {
    PT_Color ambient, diffuse;
    PT_Color specular, emission;
    double shininess, opacity;
    int color_texture;
    int normal_texture;
    int emission_texture;
} PT_RasterMaterial;

#define PT_RASTER_TEXTURE_FLAG_SRGB 1u
#define PT_RASTER_TEXTURE_FLAG_FLIP_Y 2u

#define PT_RASTER_TEXTURE_WIDTH 256
#define PT_RASTER_TEXTURE_HEIGHT 256

typedef struct PT_RasterTexture {
    PT_BakedTexture image;
    uint32_t flags;
    double normal_strength;
} PT_RasterTexture;

PT_RasterScene pt_raster_scene_create(const PT_Scene* scene, const PT_AssetLib* assets);
void pt_raster_scene_destroy(PT_RasterScene* self);

#endif  // PT_RASTER_H
