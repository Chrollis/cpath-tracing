#ifndef PT_SCENE_H
#define PT_SCENE_H

#include <stdint.h>
#include "pt_bvh.h"
#include "pt_shapes.h"
#include "pt_uss.h"

typedef enum {
    PT_SCENE_BVH,
    PT_SCENE_USS,
} PT_SceneKind;

#define PT_SCENE_FLAG_DIRTY 1u

typedef struct PT_Scene {
    PT_SceneKind kind;
    uint32_t flags;

    PT_List objects, planes;
    union PT_SceneAccel {
        PT_BVH* bvh;
        PT_USS* uss;
    } as;
} PT_Scene;

PT_Scene pt_scene_create(PT_SceneKind kind);
PT_Scene pt_scene_destroy(PT_Scene* self);
bool pt_scene_intersect(const PT_Scene* self, PT_Ray ray, double t_mn, double t_mx, PT_HitRecord* rec);
bool pt_scene_any_hit(const PT_USS* scene, PT_Ray ray, double t_mn, double t_mx);

#endif  // PT_SCENE_H
