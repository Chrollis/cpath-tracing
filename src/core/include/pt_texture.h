#ifndef PT_TEXTURE_H
#define PT_TEXTURE_H

#include "pt_color.h"
#include "pt_geometry.h"

#define TEXTURE_INDEX_NONE UINT32_MAX

typedef struct {
    const uint8_t* pixels;
    size_t width, height, channels;
    ColorSpace color_space;
} ImageColorTexture;

typedef struct {
    ColorSample color_a, color_b;
    double scale_u, scale_v;
} CheckerColorTexture;

typedef enum {
    COLOR_TEXTURE_IMAGE,
    COLOR_TEXTURE_CHECKER,
    COLOR_TEXTURE_CUSTOM,
} ColorTextureKind;

typedef struct {
    ColorTextureKind kind;

    union {
        ImageColorTexture image;
        CheckerColorTexture checker;
        struct {
            ColorSample (*sample)(const void* params, const HitRecord* hit);
            const void* params;
        } custom;
    } as;
} ColorTexture;

ColorSample color_texture_sample(const ColorTexture* texture, const HitRecord* hit);
ColorSample image_color_sample(const ImageColorTexture* texture, const HitRecord* hit);
ColorSample checker_color_sample(const CheckerColorTexture* texture, const HitRecord* hit);

typedef struct {
    const uint8_t* pixels;
    size_t width, height, channels;
    double strength;
    bool flip_y;
} ImageNormalTexture;

typedef enum {
    NORMAL_TEXTURE_IMAGE,
    NORMAL_TEXTURE_CUSTOM,
} NormalTextureKind;

typedef struct {
    NormalTextureKind kind;

    union {
        ImageNormalTexture image;
        struct {
            Vector3D (*sample)(const void* params, const HitRecord* hit);
            const void* params;
        } custom;
    } as;
} NormalTexture;

Vector3D normal_texture_sample(
    const NormalTexture* texture, const HitRecord* hit);  // Returns a normalized world-space shading normal.
Vector3D image_normal_sample(const ImageNormalTexture* texture, const HitRecord* hit);

#endif  // PT_TEXTURE_H
