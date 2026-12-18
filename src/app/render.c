#include "render.h"
#include <assert.h>
#include <limits.h>
#include <math.h>
#include <omp.h>
#include <stdlib.h>
#include "pt_path.h"

RenderBuffer render_buffer_create(int width, int height) {
    assert(width > 0 && height > 0 && width <= INT_MAX / height);
    RenderBuffer buf = {0};
    buf.width = width;
    buf.height = height;
    buf.data = (PT_Color*)calloc(width * height, sizeof(PT_Color));
    assert(buf.data != NULL);
    return buf;
}

void render_buffer_destroy(RenderBuffer* buf) {
    assert(buf != NULL);
    free(buf->data);
    *buf = (RenderBuffer){0};
}

static inline uint8_t render_double_to_uint8(double x) {
    if (x <= 0.0) return 0;
    if (x >= 1.0) return 255;
    return (uint8_t)floor(x * 255.0 + 0.5);
}

void render_buffer_convert_to_image(const RenderBuffer* buf, Image* img) {
    assert(buf != NULL && img != NULL);
    assert(img->width == buf->width && img->height == buf->height);
    assert(img->data != NULL && img->format == PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
    uint8_t* pixel = (uint8_t*)img->data;
    for (int i = 0; i < buf->height; ++i) {
        for (int j = 0; j < buf->width; ++j) {
            PT_Color color = buf->data[i * buf->width + j];
            if (buf->sample_cnt != 0) color = pt_color_mul(color, 1.0 / buf->sample_cnt);
            color = pt_color_tonemap(color);
            color = pt_color_linear_to_srgb(color);
            pixel[0] = render_double_to_uint8(color.r);
            pixel[1] = render_double_to_uint8(color.g);
            pixel[2] = render_double_to_uint8(color.b);
            pixel[3] = 255u;
            pixel += 4;
        }
    }
}

void render_buffer_path_trace_once(
    RenderBuffer* buf,
    const PT_Camera* cam,
    const PT_Scene* scene,
    const PT_AssetLib* assets,
    const uint32_t* seed,
    RenderContext context) {
    assert(
        buf != NULL && buf->width > 0 && buf->height > 0 && cam != NULL && scene != NULL &&
        assets != NULL);
    assert(context.min_depth >= 0 && context.min_depth <= context.max_depth);

    double rw = 1.0 / buf->width, rh = 1.0 / buf->height;

#pragma omp parallel for schedule(dynamic, 1)
    for (int ih = 0; ih < buf->height; ++ih) {
        PT_XorRng rng = {0};
        if (seed != NULL) {
            rng = pt_xor_rng_from_seed(
                *seed + (uint32_t)buf->sample_cnt * (uint32_t)buf->height + (uint32_t)ih);
        } else {
            rng = pt_xor_rng_from_time_and_thread();
        }
        PT_MediumStack medium = pt_medium_stack_create(context.max_depth + 1);
        PT_CameraBasis basis = pt_camera_get_basis(cam);
        double v = (ih + pt_xor_rng_rand(&rng)) * rh;
        for (int iw = 0; iw < buf->width; ++iw) {
            double u = (iw + pt_xor_rng_rand(&rng)) * rw;
            PT_Ray ray = pt_camera_get_ray(cam, &basis, u, v);
            pt_medium_stack_clear(&medium);

            buf->data[ih * buf->width + iw] = pt_color_add(
                buf->data[ih * buf->width + iw],
                pt_path_trace_ray(
                    scene,
                    assets,
                    ray,
                    &rng,
                    &medium,
                    context.min_depth,
                    context.max_depth,
                    context.enable_shadows));
        }
        pt_medium_stack_destroy(&medium);
    }
    buf->sample_cnt += 1;
}
