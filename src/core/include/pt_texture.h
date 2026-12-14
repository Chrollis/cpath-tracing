#ifndef PT_TEXTURE_H
#define PT_TEXTURE_H

#include "pt_color.h"
#include "pt_geometry.h"

#define PT_TEXTURE_INDEX_NONE UINT32_MAX

typedef struct {
    const uint8_t* pixels;
    size_t width, height, channels;
    PT_ColorSpace color_space;
} PT_ImageColorTexture;

typedef struct {
    PT_ColorSample color_a, color_b;
    double scale_u, scale_v;
} PT_CheckerColorTexture;

typedef enum {
    PT_COLOR_TEXTURE_IMAGE,
    PT_COLOR_TEXTURE_CHECKER,
    PT_COLOR_TEXTURE_CUSTOM,
} PT_ColorTextureKind;

typedef struct {
    PT_ColorTextureKind kind;

    union {
        PT_ImageColorTexture image;
        PT_CheckerColorTexture checker;
        struct {
            PT_ColorSample (*sample)(const void* params, const PT_HitRecord* hit);
            const void* params;
        } custom;
    } as;
} PT_ColorTexture;

PT_ColorSample pt_color_texture_sample(const PT_ColorTexture* texture, const PT_HitRecord* hit);
PT_ColorSample pt_image_color_sample(const PT_ImageColorTexture* texture, const PT_HitRecord* hit);
PT_ColorSample pt_checker_color_sample(const PT_CheckerColorTexture* texture, const PT_HitRecord* hit);

typedef struct {
    const uint8_t* pixels;
    size_t width, height, channels;
    double strength;
    bool flip_y;
} PT_ImageNormalTexture;

typedef enum {
    PT_NORMAL_TEXTURE_IMAGE,
    PT_NORMAL_TEXTURE_CUSTOM,
} PT_NormalTextureKind;

typedef struct {
    PT_NormalTextureKind kind;

    union {
        PT_ImageNormalTexture image;
        struct {
            PT_Vector3D (*sample)(const void* params, const PT_HitRecord* hit);
            const void* params;
        } custom;
    } as;
} PT_NormalTexture;

PT_Vector3D pt_normal_texture_sample(
    const PT_NormalTexture* texture, const PT_HitRecord* hit);  // Returns a normalized world-space shading normal.
PT_Vector3D pt_image_normal_sample(const PT_ImageNormalTexture* texture, const PT_HitRecord* hit);

#endif  // PT_TEXTURE_H
