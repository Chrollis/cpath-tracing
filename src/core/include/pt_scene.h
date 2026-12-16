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

typedef struct PT_SceneAccelParams {
    size_t bvh_leaf_size;
    size_t uss_nx, uss_ny, uss_nz;
} PT_SceneAccelParams;

typedef struct PT_Scene {
    PT_SceneKind kind;
    uint32_t flags;

    PT_List objects, planes;
    PT_SceneAccelParams params;
    union PT_SceneAccel {
        PT_BVH bvh;
        PT_USS uss;
    } as;
} PT_Scene;

PT_Scene pt_scene_create(PT_SceneKind kind, PT_SceneAccelParams params);
void pt_scene_destroy(PT_Scene* self);
bool pt_scene_dirty(const PT_Scene* self);
void pt_scene_rebuild(PT_Scene* self);
void pt_scene_set_accel(PT_Scene* self, PT_SceneKind kind, PT_SceneAccelParams params);
bool pt_scene_intersect(const PT_Scene* self, PT_Ray ray, double t_mn, double t_mx, PT_HitRecord* rec);
bool pt_scene_any_hit(const PT_Scene* self, PT_Ray ray, double t_mn, double t_mx);

void pt_scene_add_object(PT_Scene* self, const PT_Shape* obj);
void pt_scene_add_plane(PT_Scene* self, const PT_Shape* pln);
void pt_scene_remove_object(PT_Scene* self, size_t pos);
void pt_scene_remove_plane(PT_Scene* self, size_t pos);

#endif  // PT_SCENE_H
