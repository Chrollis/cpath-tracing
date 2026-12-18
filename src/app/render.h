#ifndef RENDER_H
#define RENDER_H

#include <raylib.h>
#include "pt_assets.h"
#include "pt_camera.h"
#include "pt_color.h"
#include "pt_scene.h"

typedef struct RenderBuffer {
    int width, height;
    int sample_cnt;
    PT_Color* data;
} RenderBuffer;

RenderBuffer render_buffer_create(int width, int height);
void render_buffer_destroy(RenderBuffer* buf);

typedef struct RenderContext {
    int min_depth, max_depth;
    bool enable_shadows;
} RenderContext;

void render_buffer_convert_to_image(const RenderBuffer* buf, Image* img);
void render_buffer_path_trace_once(
    RenderBuffer* buf,
    const PT_Camera* cam,
    const PT_Scene* scene,
    const PT_AssetLib* assets,
    const uint32_t* seed,
    RenderContext context);

#endif  // RENDER_H
