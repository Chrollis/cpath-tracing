#ifndef PT_TEXTURE_H
#define PT_TEXTURE_H

#include <stdbool.h>
#include "pt_color.h"
#include "pt_geometry.h"

typedef enum PT_TextureKind {
    PT_TEXTURE_IMAGE,
    PT_TEXTURE_CUSTOM,
} PT_TextureKind;

typedef struct PT_ImageTexture {
    uint8_t* pixels;
    int width, height, channels;
} PT_ImageTexture;

typedef struct PT_Texture {
    PT_TextureKind kind;
    union PT_TextureUnion {
        PT_ImageTexture image;
        struct PT_TextureCustom {
            PT_ColorSample (*sample)(const void* params, double u, double v);
            const void* params;
        } custom;
    } as;
} PT_Texture;

typedef struct PT_BakedTexture {
    float* pixels;  // RGBA: linear color values or tangent-space normal xyz + alpha
    int width, height;
} PT_BakedTexture;

PT_ColorSample pt_texture_sample(const PT_Texture* texture, double u, double v);
PT_ColorSample pt_image_texture_sample(const PT_ImageTexture* texture, double u, double v);
void pt_baked_texture_destroy(PT_BakedTexture* self);

typedef struct PT_ColorTexture {
    PT_Texture data;
    PT_ColorSpace color_space;
} PT_ColorTexture;

PT_ColorSample pt_color_texture_sample(const PT_ColorTexture* texture, double u, double v);

typedef struct PT_NormalTexture {
    PT_Texture data;
    bool flip_y;
    double strength;
} PT_NormalTexture;

PT_BakedTexture pt_baked_color_texture_create(const PT_ColorTexture* src, int width, int height);
PT_BakedTexture pt_baked_normal_texture_create(const PT_NormalTexture* src, int width, int height);

// Returns a tangent-space normal. Apply it to shading with pt_tbn_apply_normal().
PT_Vector3D pt_normal_texture_sample(const PT_NormalTexture* texture, double u, double v);

#endif  // PT_TEXTURE_H
