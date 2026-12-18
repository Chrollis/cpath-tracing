#include "pt_texture.h"
#include <assert.h>
#include <limits.h>
#include <math.h>
#include <stdlib.h>

PT_ColorSample pt_texture_sample(const PT_Texture* texture, double u, double v) {
    assert(texture != NULL);
    switch (texture->kind) {
        case PT_TEXTURE_IMAGE:
            return pt_image_texture_sample(&texture->as.image, u, v);
        case PT_TEXTURE_CUSTOM:
            return texture->as.custom.sample(texture->as.custom.params, u, v);
        default:
            assert(false);
    }
    return (PT_ColorSample){PT_COLOR_BLACK, 1.0};
}

PT_ColorSample pt_image_texture_sample(const PT_ImageTexture* texture, double u, double v) {
    assert(texture != NULL);
    assert(texture->pixels != NULL);
    assert(texture->width > 0 && texture->height > 0);
    assert(texture->channels >= 1 && texture->channels <= 4);
    assert(texture->height <= INT_MAX / texture->width / texture->channels);

    u -= floor(u);
    v -= floor(v);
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

PT_BakedTexture pt_baked_texture_create(const PT_Texture* src, int width, int height) {
    assert(src != NULL && width > 0 && height > 0);
    assert(width <= INT_MAX / height / 4);
    PT_BakedTexture tex = {0};
    tex.height = height;
    tex.width = width;
    tex.pixels = (uint8_t*)malloc(4 * width * height);
    assert(tex.pixels != NULL);
    double rw = 1.0 / width, rh = 1.0 / height;
    double u, v;
    uint32_t* pixel = (uint32_t*)tex.pixels;
    for (int ih = 0; ih < height; ++ih) {
        for (int iw = 0; iw < width; ++iw) {
            u = (iw + 0.5) * rw;
            v = (ih + 0.5) * rh;
            PT_ColorSample color = pt_texture_sample(src, u, v);
            *(pixel++) = pt_color_sample_to_R8G8B8A8(color);
        }
    }
    return tex;
}

void pt_baked_texture_destroy(PT_BakedTexture* self) {
    assert(self != NULL);
    free(self->pixels);
    *self = (PT_BakedTexture){0};
}

PT_ColorSample pt_color_texture_sample(const PT_ColorTexture* texture, double u, double v) {
    assert(texture != NULL);
    PT_ColorSample raw = pt_texture_sample(&texture->data, u, v);
    if (texture->color_space == PT_COLOR_SPACE_SRGB) {
        raw.rgb = pt_color_srgb_to_linear(raw.rgb);
    }
    return raw;
}

PT_Vector3D pt_normal_texture_sample(const PT_NormalTexture* texture, double u, double v) {
    assert(texture != NULL);
    PT_ColorSample raw = pt_texture_sample(&texture->data, u, v);
    PT_Vector3D n = {raw.rgb.r * 2.0 - 1.0, raw.rgb.g * 2.0 - 1.0, raw.rgb.b * 2.0 - 1.0};
    if (texture->flip_y) {
        n.y = -n.y;
    }
    n.x *= texture->strength;
    n.y *= texture->strength;
    return n;
}
