#ifndef PT_SCENE_H
#define PT_SCENE_H

#include <stddef.h>
#include <stdint.h>
#include "pt_bvh.h"
#include "pt_light.h"
#include "pt_shapes.h"
#include "pt_uss.h"

typedef enum PT_SceneKind {
    PT_SCENE_BVH,
    PT_SCENE_USS,
} PT_SceneKind;

#define PT_SCENE_FLAG_DIRTY 1u

#define PT_SCENE_BOUNDED_SHAPE_MAX_SIZE 1024
#define PT_SCENE_UNBOUNDED_SHAPE_MAX_SIZE 128
#define PT_SCENE_SHAPE_SLOT_MAX_SIZE (PT_SCENE_BOUNDED_SHAPE_MAX_SIZE + PT_SCENE_UNBOUNDED_SHAPE_MAX_SIZE)
#define PT_SCENE_LIGHT_SLOT_MAX_SIZE 128

typedef struct PT_SceneAccelParams {
    int bvh_leaf_size;
    int uss_nx, uss_ny, uss_nz;
} PT_SceneAccelParams;

typedef struct PT_Scene {
    PT_SceneKind kind;
    uint32_t flags;

    PT_Shape* shape_slots[PT_SCENE_SHAPE_SLOT_MAX_SIZE];
    PT_Light* light_slots[PT_SCENE_LIGHT_SLOT_MAX_SIZE];
    int bounded_shape_count, unbounded_shape_count, light_count;
    int next_bounded_shape_slot, next_unbounded_shape_slot, next_light_slot;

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

PT_ObjectId pt_scene_add_shape(PT_Scene* self, const PT_Shape* obj);
const PT_Shape* pt_scene_get_shape(const PT_Scene* self, PT_ObjectId id);
bool pt_scene_remove_shape(PT_Scene* self, PT_ObjectId id);

PT_ObjectId pt_scene_add_light(PT_Scene* self, const PT_Light* lit);
const PT_Light* pt_scene_get_light(const PT_Scene* self, PT_ObjectId id);
bool pt_scene_remove_light(PT_Scene* self, PT_ObjectId id);

#endif  // PT_SCENE_H
