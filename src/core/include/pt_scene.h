#ifndef PT_SCENE_H
#define PT_SCENE_H

#include <stdint.h>
#include "pt_bvh.h"

typedef enum {
    PT_SCENE_BVH,
    PT_SCENE_UNIFORM_GRID,
} PT_SceneKind;

#define PT_SCENE_FLAG_DIRTY 1u

typedef struct {
    PT_SceneKind kind;
    uint32_t flags;

    PT_List objects, planes;
    union {
        PT_BVH bvh;
    } accel;
} PT_Scene;

#endif  // PT_SCENE_H