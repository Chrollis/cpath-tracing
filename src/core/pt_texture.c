#include "pt_texture.h"
#include <assert.h>
#include <math.h>

PT_ColorSample pt_color_texture_sample(const PT_ColorTexture* texture, const PT_HitRecord* hit) {
    assert(texture != NULL && hit != NULL);
    switch (texture->kind) {
        case PT_COLOR_TEXTURE_IMAGE:
            return pt_image_color_sample(&texture->as.image, hit);
        case PT_COLOR_TEXTURE_CHECKER:
            return pt_checker_color_sample(&texture->as.checker, hit);
        case PT_COLOR_TEXTURE_CUSTOM:
            return texture->as.custom.sample(texture->as.custom.params, hit);
    }
    return (PT_ColorSample){(PT_Color){0.0, 0.0, 0.0}, 1.0};
}

PT_ColorSample pt_image_color_sample(const PT_ImageColorTexture* texture, const PT_HitRecord* hit) {
    assert(texture != NULL && hit != NULL);
    assert(texture->pixels != NULL);
    assert(texture->width > 0 && texture->height > 0);

    double u = hit->u - floor(hit->u);
    double v = hit->v - floor(hit->v);
    int x = (int)floor(u * texture->width);
    int y = (int)floor(v * texture->height);  // v == 0, the top of the image

    if (x < 0) x = 0;
    if (y < 0) y = 0;
    if (x >= (int)texture->width) x = (int)texture->width - 1;
    if (y >= (int)texture->height) y = (int)texture->height - 1;

    size_t index = ((size_t)y * texture->width + (size_t)x) * texture->channels;
    const uint8_t* pixel = &texture->pixels[index];
    double inv = 1.0 / 255.0;
    PT_ColorSample raw = (PT_ColorSample){(PT_Color){0.0, 0.0, 0.0}, 1.0};

    switch (texture->channels) {
        case 1: {
            double g = pixel[0] * inv;
            raw.rgb = (PT_Color){g, g, g};
            break;
        }
        case 3:
            raw.rgb = (PT_Color){pixel[0] * inv, pixel[1] * inv, pixel[2] * inv};
            break;
        case 4:
            raw.rgb = (PT_Color){pixel[0] * inv, pixel[1] * inv, pixel[2] * inv};
            raw.alpha = pixel[3] * inv;
            break;
    }

    if (texture->color_space == PT_COLOR_SPACE_SRGB) {
        raw.rgb = pt_color_srgb_to_linear(raw.rgb);
    }

    return raw;
}

PT_ColorSample pt_checker_color_sample(const PT_CheckerColorTexture* texture, const PT_HitRecord* hit) {
    assert(texture != NULL && hit != NULL);
    int x = (int)floor(hit->u * texture->scale_u);
    int y = (int)floor(hit->v * texture->scale_v);
    return ((x + y) & 1) ? texture->color_a : texture->color_b;
}

PT_Vector3D pt_normal_texture_sample(const PT_NormalTexture* texture, const PT_HitRecord* hit) {
    assert(texture != NULL && hit != NULL);

    switch (texture->kind) {
        case PT_NORMAL_TEXTURE_IMAGE:
            return pt_image_normal_sample(&texture->as.image, hit);

        case PT_NORMAL_TEXTURE_CUSTOM:
            return texture->as.custom.sample(texture->as.custom.params, hit);
    }

    return (PT_Vector3D){0.0, 0.0, 1.0};
}

PT_Vector3D pt_image_normal_sample(const PT_ImageNormalTexture* texture, const PT_HitRecord* hit) {
    assert(texture != NULL && hit != NULL);
    assert(texture->pixels != NULL);
    assert(texture->width > 0 && texture->height > 0);

    if (texture->channels < 3) {
        return (PT_Vector3D){0.0, 0.0, 1.0};
    }

    double u = hit->u - floor(hit->u);
    double v = hit->v - floor(hit->v);

    int x = (int)floor(u * texture->width);
    int y = (int)floor(v * texture->height);

    if (x < 0) x = 0;
    if (y < 0) y = 0;
    if (x >= (int)texture->width) x = (int)texture->width - 1;
    if (y >= (int)texture->height) y = (int)texture->height - 1;

    size_t index = ((size_t)y * texture->width + (size_t)x) * texture->channels;

    const uint8_t* pixel = &texture->pixels[index];
    const double inv = 1.0 / 255.0;

    PT_Vector3D normal = {
        pixel[0] * inv * 2.0 - 1.0,
        pixel[1] * inv * 2.0 - 1.0,
        pixel[2] * inv * 2.0 - 1.0,
    };

    if (texture->flip_y) {
        normal.y = -normal.y;
    }

    normal.x *= texture->strength;
    normal.y *= texture->strength;

    return pt_vector3d_unit(pt_vector3d_add(
        pt_vector3d_mul(hit->tangent, normal.x),
        pt_vector3d_add(pt_vector3d_mul(hit->bitangent, normal.y), pt_vector3d_mul(hit->normal, normal.z))));
}
