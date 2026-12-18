#include "pt_texture.h"
#include <assert.h>
#include <limits.h>
#include <math.h>

PT_ColorSample pt_texture_sample(const PT_Texture* texture, const PT_HitRecord* hit) {
    assert(texture != NULL && hit != NULL);
    switch (texture->kind) {
        case PT_TEXTURE_IMAGE:
            return pt_image_texture_sample(&texture->as.image, hit);
        case PT_TEXTURE_CUSTOM:
            return texture->as.custom.sample(texture->as.custom.params, hit);
        default:
            assert(false);
    }
    return (PT_ColorSample){PT_COLOR_BLACK, 1.0};
}

PT_ColorSample pt_image_texture_sample(const PT_ImageTexture* texture, const PT_HitRecord* hit) {
    assert(texture != NULL && hit != NULL);
    assert(texture->pixels != NULL);
    assert(texture->width > 0 && texture->height > 0);
    assert(texture->channels >= 1 && texture->channels <= 4);
    assert(texture->height <= INT_MAX / texture->width / texture->channels);

    double u = hit->u - floor(hit->u);
    double v = hit->v - floor(hit->v);
    int x = (int)floor(u * texture->width);
    int y = (int)floor(v * texture->height);  // v == 0, the top of the image

    if (x < 0) x = 0;
    if (y < 0) y = 0;
    if (x >= texture->width) x = texture->width - 1;
    if (y >= texture->height) y = texture->height - 1;

    int index = (y * texture->width + x) * texture->channels;
    const uint8_t* pixel = &texture->pixels[index];
    double inv = 1.0 / 255.0;
    PT_ColorSample raw = (PT_ColorSample){PT_COLOR_BLACK, 1.0};

    switch (texture->channels) {
        case 1: {
            double g = pixel[0] * inv;
            raw.rgb = (PT_Color){g, g, g};
            break;
        }
        case 2: {
            double g = pixel[0] * inv;
            raw.rgb = (PT_Color){g, g, g};
            raw.alpha = pixel[1] * inv;
            break;
        }
        case 3:
            raw.rgb = (PT_Color){pixel[0] * inv, pixel[1] * inv, pixel[2] * inv};
            break;
        case 4:
            raw.rgb = (PT_Color){pixel[0] * inv, pixel[1] * inv, pixel[2] * inv};
            raw.alpha = pixel[3] * inv;
            break;
        default:
            assert(false);
    }

    return raw;
}

PT_ColorSample pt_color_texture_sample(const PT_ColorTexture* texture, const PT_HitRecord* hit) {
    assert(texture != NULL && hit != NULL);
    PT_ColorSample raw = pt_texture_sample(&texture->data, hit);
    if (texture->color_space == PT_COLOR_SPACE_SRGB) {
        raw.rgb = pt_color_srgb_to_linear(raw.rgb);
    }
    return raw;
}

PT_Vector3D pt_normal_texture_sample(const PT_NormalTexture* texture, const PT_HitRecord* hit) {
    assert(texture != NULL && hit != NULL);
    PT_ColorSample raw = pt_texture_sample(&texture->data, hit);
    PT_Vector3D n = {raw.rgb.r * 2.0 - 1.0, raw.rgb.g * 2.0 - 1.0, raw.rgb.b * 2.0 - 1.0};
    if (texture->flip_y) {
        n.y = -n.y;
    }
    n.x *= texture->strength;
    n.y *= texture->strength;
    return pt_vector3d_unit(pt_vector3d_add(
        pt_vector3d_mul(hit->tbn.tangent, n.x),
        pt_vector3d_add(pt_vector3d_mul(hit->tbn.bitangent, n.y), pt_vector3d_mul(hit->tbn.normal, n.z))));
}
