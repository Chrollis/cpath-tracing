#include "path_trace.h"
#include "pt_assert.h"
#include <limits.h>
#include <math.h>
#include <omp.h>
#include <stdlib.h>
#include "pt_path.h"

PathTraceBuffer path_trace_buffer_create(int width, int height) {
    PT_ASSERT(width > 0 && height > 0 && width <= INT_MAX / height);
    PathTraceBuffer buffer = {0};
    buffer.width = width;
    buffer.height = height;
    buffer.accumulation = (PT_Color*)calloc(width * height, sizeof(PT_Color));
    PT_ASSERT(buffer.accumulation != NULL);
    return buffer;
}

void path_trace_buffer_destroy(PathTraceBuffer* buffer) {
    PT_ASSERT(buffer != NULL);
    free(buffer->accumulation);
    *buffer = (PathTraceBuffer){0};
}

void path_trace_buffer_reset(PathTraceBuffer* buffer) {
    PT_ASSERT(buffer != NULL);
    buffer->sample_count = 0;
    int size = buffer->width * buffer->height;
    for (int i = 0; i < size; ++i) {
        buffer->accumulation[i] = PT_COLOR_BLACK;
    }
}

void path_trace_buffer_to_image(const PathTraceBuffer* buffer, Image* image) {
    PT_ASSERT(buffer != NULL && image != NULL);
    PT_ASSERT(image->width == buffer->width && image->height == buffer->height);
    PT_ASSERT(image->data != NULL && image->format == PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
    uint32_t* pixel = (uint32_t*)image->data;
    for (int row = 0; row < buffer->height; ++row) {
        for (int col = 0; col < buffer->width; ++col) {
            PT_Color color = buffer->accumulation[row * buffer->width + col];
            if (buffer->sample_count != 0) {
                color = pt_color_mul(color, 1.0 / buffer->sample_count);
            }
            color = pt_color_tonemap(color);
            color = pt_color_linear_to_srgb(color);
            *(pixel++) = pt_color_to_R8G8B8A8(color);
        }
    }
}

void path_trace_buffer_trace_once(
    PathTraceBuffer* buffer,
    const PT_Camera* camera,
    const PT_Scene* scene,
    const PT_AssetLib* assets,
    const uint32_t* seed,
    PathTraceConfig config) {
    PT_ASSERT(buffer != NULL && buffer->width > 0 && buffer->height > 0);
    PT_ASSERT(camera != NULL && scene != NULL && assets != NULL);
    PT_ASSERT(config.min_depth >= 0 && config.min_depth <= config.max_depth);

    double inv_width = 1.0 / buffer->width, inv_height = 1.0 / buffer->height;

#pragma omp parallel for schedule(dynamic, 1)
    for (int row = 0; row < buffer->height; ++row) {
        PT_XorRng rng = {0};
        if (seed != NULL) {
            rng =
                pt_xor_rng_from_seed(*seed + (uint32_t)buffer->sample_count * (uint32_t)buffer->height + (uint32_t)row);
        } else {
            rng = pt_xor_rng_from_time_and_thread();
        }
        PT_MediumStack medium_stack = pt_medium_stack_create(config.max_depth + 1);
        double v = (row + pt_xor_rng_rand(&rng)) * inv_height;
        for (int col = 0; col < buffer->width; ++col) {
            double u = (col + pt_xor_rng_rand(&rng)) * inv_width;
            PT_Ray ray = pt_camera_get_ray(camera, u, v);
            pt_path_init_medium(scene, assets, ray, &medium_stack);

            buffer->accumulation[row * buffer->width + col] = pt_color_add(
                buffer->accumulation[row * buffer->width + col],
                pt_path_trace_ray(
                    scene, assets, ray, &rng, &medium_stack, config.min_depth, config.max_depth,
                    config.enable_shadows));
        }
        pt_medium_stack_destroy(&medium_stack);
    }
    buffer->sample_count += 1;
}
