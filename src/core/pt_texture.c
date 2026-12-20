#include "pt_texture.h"
#include "pt_assert.h"
#include <limits.h>
#include <math.h>
#include <stdlib.h>

PT_ColorSample pt_texture_sample(const PT_Texture* texture, double u, double v) {
    PT_ASSERT(texture != NULL);
    switch (texture->kind) {
        case PT_TEXTURE_IMAGE:
            return pt_image_texture_sample(&texture->as.image, u, v);
        case PT_TEXTURE_CUSTOM:
            return texture->as.custom.sample(texture->as.custom.params, u, v);
        default:
            PT_ASSERT(false);
    }
    return (PT_ColorSample){PT_COLOR_BLACK, 1.0};
}

PT_ColorSample pt_image_texture_sample(const PT_ImageTexture* texture, double u, double v) {
    PT_ASSERT(texture != NULL);
    PT_ASSERT(texture->pixels != NULL);
    PT_ASSERT(texture->width > 0 && texture->height > 0);
    PT_ASSERT(texture->channels >= 1 && texture->channels <= 4);
    PT_ASSERT(texture->height <= INT_MAX / texture->width / texture->channels);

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
            PT_ASSERT(false);
    }

    return raw;
}

static PT_BakedTexture pt_baked_texture_create_empty(int width, int height) {
    PT_ASSERT(width > 0 && height > 0);
    PT_ASSERT((size_t)width <= SIZE_MAX / (size_t)height / (4 * sizeof(float)));
    PT_BakedTexture tex = {0};
    tex.height = height;
    tex.width = width;
    tex.pixels = (float*)malloc(4 * sizeof(float) * (size_t)width * (size_t)height);
    PT_ASSERT(tex.pixels != NULL);
    return tex;
}

PT_BakedTexture pt_baked_color_texture_create(const PT_ColorTexture* src, int width, int height) {
    PT_ASSERT(src != NULL);
    PT_BakedTexture tex = pt_baked_texture_create_empty(width, height);
    double rw = 1.0 / width, rh = 1.0 / height;
    float* pixel = tex.pixels;
    for (int ih = 0; ih < height; ++ih) {
        for (int iw = 0; iw < width; ++iw) {
            double u = (iw + 0.5) * rw;
            double v = (ih + 0.5) * rh;
            PT_ColorSample color = pt_color_texture_sample(src, u, v);
            pixel[0] = (float)color.rgb.r;
            pixel[1] = (float)color.rgb.g;
            pixel[2] = (float)color.rgb.b;
            pixel[3] = (float)color.alpha;
            pixel += 4;
        }
    }
    return tex;
}

PT_BakedTexture pt_baked_normal_texture_create(const PT_NormalTexture* src, int width, int height) {
    PT_ASSERT(src != NULL);
    PT_BakedTexture tex = pt_baked_texture_create_empty(width, height);
    double rw = 1.0 / width, rh = 1.0 / height;
    float* pixel = tex.pixels;
    for (int ih = 0; ih < height; ++ih) {
        for (int iw = 0; iw < width; ++iw) {
            double u = (iw + 0.5) * rw;
            double v = (ih + 0.5) * rh;
            PT_Vector3D normal = pt_normal_texture_sample(src, u, v);
            pixel[0] = (float)normal.x;
            pixel[1] = (float)normal.y;
            pixel[2] = (float)normal.z;
            pixel[3] = 1.0f;
            pixel += 4;
        }
    }
    return tex;
}

void pt_baked_texture_destroy(PT_BakedTexture* self) {
    PT_ASSERT(self != NULL);
    free(self->pixels);
    *self = (PT_BakedTexture){0};
}

PT_ColorSample pt_color_texture_sample(const PT_ColorTexture* texture, double u, double v) {
    PT_ASSERT(texture != NULL);
    PT_ColorSample raw = pt_texture_sample(&texture->data, u, v);
    if (texture->color_space == PT_COLOR_SPACE_SRGB) {
        raw.rgb = pt_color_srgb_to_linear(raw.rgb);
    }
    return raw;
}

PT_Vector3D pt_normal_texture_sample(const PT_NormalTexture* texture, double u, double v) {
    PT_ASSERT(texture != NULL);
    PT_ColorSample raw = pt_texture_sample(&texture->data, u, v);
    PT_Vector3D n = {raw.rgb.r * 2.0 - 1.0, raw.rgb.g * 2.0 - 1.0, raw.rgb.b * 2.0 - 1.0};
    if (texture->flip_y) {
        n.y = -n.y;
    }
    n.x *= texture->strength;
    n.y *= texture->strength;
    return n;
}
