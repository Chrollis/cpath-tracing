#ifndef PT_TEXTURE_H
#define PT_TEXTURE_H

#include <stdbool.h>
#include "pt_color.h"
#include "pt_geometry.h"

typedef enum {
    PT_TEXTURE_IMAGE,
    PT_TEXTURE_CUSTOM,
} PT_TextureKind;

typedef struct PT_ImageTexture {
    const uint8_t* pixels;
    size_t width, height, channels;
} PT_ImageTexture;

typedef struct PT_Texture {
    PT_TextureKind kind;
    union PT_TextureUnion {
        PT_ImageTexture image;
        struct PT_TextureCustom {
            PT_ColorSample (*sample)(const void* params, const PT_HitRecord* hit);
            const void* params;
        } custom;
    } as;
} PT_Texture;

PT_ColorSample pt_texture_sample(const PT_Texture* texture, const PT_HitRecord* hit);
PT_ColorSample pt_image_texture_sample(const PT_ImageTexture* texture, const PT_HitRecord* hit);

typedef struct PT_ColorTexture {
    PT_Texture data;
    PT_ColorSpace color_space;
} PT_ColorTexture;

PT_ColorSample pt_color_texture_sample(const PT_ColorTexture* texture, const PT_HitRecord* hit);

typedef struct PT_NormalTexture {
    PT_Texture data;
    bool flip_y;
    double strength;
} PT_NormalTexture;

PT_Vector3D pt_normal_texture_sample(const PT_NormalTexture* texture, const PT_HitRecord* hit);

#endif  // PT_TEXTURE_H
