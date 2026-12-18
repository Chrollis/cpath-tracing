#ifndef PATH_TRACE_H
#define PATH_TRACE_H

#include <raylib.h>
#include "pt_assets.h"
#include "pt_camera.h"
#include "pt_color.h"
#include "pt_scene.h"

typedef struct PathTraceBuffer {
    int width, height;
    int sample_count;
    PT_Color* accumulation;
} PathTraceBuffer;

PathTraceBuffer path_trace_buffer_create(int width, int height);
void path_trace_buffer_destroy(PathTraceBuffer* buffer);
void path_trace_buffer_reset(PathTraceBuffer* buffer);

typedef struct PathTraceConfig {
    int min_depth, max_depth;
    bool enable_shadows;
} PathTraceConfig;

void path_trace_buffer_to_image(const PathTraceBuffer* buffer, Image* image);
void path_trace_buffer_trace_once(
    PathTraceBuffer* buffer,
    const PT_Camera* camera,
    const PT_Scene* scene,
    const PT_AssetLib* assets,
    const uint32_t* seed,
    PathTraceConfig config);

#endif  // PATH_TRACE_H
