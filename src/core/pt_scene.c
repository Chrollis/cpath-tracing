#include "pt_scene.h"
#include <assert.h>
#include <stdlib.h>
#include "pt_shapes.h"

static void pt_scene_destroy_accel(PT_Scene* self) {
    assert(self != NULL);
    switch (self->kind) {
        case PT_SCENE_BVH:
            pt_bvh_destroy(&self->as.bvh);
            break;
        case PT_SCENE_USS:
            pt_uss_destroy(&self->as.uss);
            break;
        default:
            assert(false);
    }
}

static void pt_scene_build_accel(PT_Scene* self) {
    assert(self != NULL);
    switch (self->kind) {
        case PT_SCENE_BVH:
            self->as.bvh =
                pt_bvh_create(self->slots, PT_SCENE_OBJECT_MAX_SIZE, self->params.bvh_leaf_size);
            break;
        case PT_SCENE_USS:
            self->as.uss = pt_uss_create(
                self->slots,
                PT_SCENE_OBJECT_MAX_SIZE,
                self->params.uss_nx,
                self->params.uss_ny,
                self->params.uss_nz);
            break;
        default:
            assert(false);
    }
    self->flags &= ~PT_SCENE_FLAG_DIRTY;
}

PT_Scene pt_scene_create(PT_SceneKind kind, PT_SceneAccelParams params) {
    PT_Scene s = {0};
    s.kind = kind;
    s.params = params;
    pt_scene_build_accel(&s);
    return s;
}

void pt_scene_destroy(PT_Scene* self) {
    assert(self != NULL);
    pt_scene_destroy_accel(self);
    for (size_t i = 0; i < PT_SCENE_SLOT_MAX_SIZE; ++i) {
        free(self->slots[i]);
    }
    *self = (PT_Scene){0};
}

bool pt_scene_dirty(const PT_Scene* self) {
    assert(self != NULL);
    return (bool)(self->flags & PT_SCENE_FLAG_DIRTY);
}

void pt_scene_rebuild(PT_Scene* self) {
    assert(self != NULL);
    pt_scene_destroy_accel(self);
    pt_scene_build_accel(self);
}

void pt_scene_set_accel(PT_Scene* self, PT_SceneKind kind, PT_SceneAccelParams params) {
    assert(self != NULL);
    pt_scene_destroy_accel(self);
    self->kind = kind;
    self->params = params;
    pt_scene_build_accel(self);
}

bool pt_scene_intersect(const PT_Scene* self, PT_Ray ray, double t_mn, double t_mx, PT_HitRecord* rec) {
    assert(self != NULL && rec != NULL);
    assert(!pt_scene_dirty(self));
    if (pt_scene_dirty(self)) return false;

    double closest_plane_t = t_mx;
    bool hit_plane = false;
    PT_HitRecord plane_rec = {0};
    for (size_t slot = PT_SCENE_OBJECT_MAX_SIZE; slot < PT_SCENE_SLOT_MAX_SIZE; ++slot) {
        const PT_Shape* plane = self->slots[slot];
        if (plane == NULL) continue;
        PT_HitRecord candidate = {0};
        candidate.object_id = (PT_ObjectId)slot;
        if (pt_shape_intersect(plane, ray, t_mn, closest_plane_t, &candidate)) {
            closest_plane_t = candidate.t;
            plane_rec = candidate;
            hit_plane = true;
        }
    }

    bool hit_object = false;
    PT_HitRecord object_rec = {0};
    double object_t_max = hit_plane ? closest_plane_t : t_mx;
    switch (self->kind) {
        case PT_SCENE_BVH:
            hit_object = pt_bvh_intersect(
                &self->as.bvh,
                self->slots,
                PT_SCENE_OBJECT_MAX_SIZE,
                ray,
                t_mn,
                object_t_max,
                &object_rec);
            break;
        case PT_SCENE_USS:
            hit_object = pt_uss_intersect(
                &self->as.uss,
                self->slots,
                PT_SCENE_OBJECT_MAX_SIZE,
                ray,
                t_mn,
                object_t_max,
                &object_rec);
            break;
        default:
            assert(false);
    }

    if (hit_plane && (!hit_object || plane_rec.t < object_rec.t)) {
        *rec = plane_rec;
        return true;
    }
    if (hit_object) {
        *rec = object_rec;
        return true;
    }
    return false;
}

bool pt_scene_any_hit(const PT_Scene* self, PT_Ray ray, double t_mn, double t_mx) {
    assert(self != NULL);
    assert(!pt_scene_dirty(self));
    if (pt_scene_dirty(self)) return false;

    for (size_t slot = PT_SCENE_OBJECT_MAX_SIZE; slot < PT_SCENE_SLOT_MAX_SIZE; ++slot) {
        const PT_Shape* plane = self->slots[slot];
        if (plane == NULL) continue;
        if (pt_shape_any_hit(plane, ray, t_mn, t_mx)) return true;
    }
    switch (self->kind) {
        case PT_SCENE_BVH:
            return pt_bvh_any_hit(
                &self->as.bvh, self->slots, PT_SCENE_OBJECT_MAX_SIZE, ray, t_mn, t_mx);
        case PT_SCENE_USS:
            return pt_uss_any_hit(
                &self->as.uss, self->slots, PT_SCENE_OBJECT_MAX_SIZE, ray, t_mn, t_mx);
        default:
            assert(false);
    }
    return false;
}

static PT_ObjectId pt_scene_add_shape(
    PT_Scene* self,
    size_t slot_begin,
    size_t slot_capacity,
    size_t* count,
    size_t* next_slot,
    const PT_Shape* shape) {
    assert(self != NULL && shape != NULL && count != NULL && next_slot != NULL);
    assert(slot_begin + slot_capacity <= PT_SCENE_SLOT_MAX_SIZE);
    if (*count >= slot_capacity) return PT_OBJECT_ID_INVALID;

    size_t local = *next_slot;
    for (size_t scanned = 0; scanned < slot_capacity; ++scanned) {
        size_t slot = slot_begin + local;
        if (self->slots[slot] == NULL) {
            PT_Shape* stored = (PT_Shape*)malloc(sizeof(PT_Shape));
            assert(stored != NULL);
            *stored = *shape;
            self->slots[slot] = stored;
            *count += 1;
            *next_slot = (local + 1) % slot_capacity;
            self->flags |= PT_SCENE_FLAG_DIRTY;
            return (PT_ObjectId)slot;
        }
        local = (local + 1) % slot_capacity;
    }
    assert(false);
    return PT_OBJECT_ID_INVALID;
}

PT_ObjectId pt_scene_add_object(PT_Scene* self, const PT_Shape* obj) {
    assert(self != NULL && obj != NULL && obj->kind != PT_SHAPE_PLANE);
    return pt_scene_add_shape(
        self,
        0,
        PT_SCENE_OBJECT_MAX_SIZE,
        &self->object_count,
        &self->next_object_slot,
        obj);
}

PT_ObjectId pt_scene_add_plane(PT_Scene* self, const PT_Shape* pln) {
    assert(self != NULL && pln != NULL && pln->kind == PT_SHAPE_PLANE);
    return pt_scene_add_shape(
        self,
        PT_SCENE_OBJECT_MAX_SIZE,
        PT_SCENE_PLANE_MAX_SIZE,
        &self->plane_count,
        &self->next_plane_slot,
        pln);
}

const PT_Shape* pt_scene_get(const PT_Scene* self, PT_ObjectId id) {
    assert(self != NULL);
    if (id >= (PT_ObjectId)PT_SCENE_SLOT_MAX_SIZE) return NULL;
    return self->slots[(size_t)id];
}

bool pt_scene_remove(PT_Scene* self, PT_ObjectId id) {
    assert(self != NULL);
    if (id >= (PT_ObjectId)PT_SCENE_SLOT_MAX_SIZE) return false;

    size_t slot = (size_t)id;
    if (self->slots[slot] == NULL) return false;

    free(self->slots[slot]);
    self->slots[slot] = NULL;
    if (slot < PT_SCENE_OBJECT_MAX_SIZE) {
        assert(self->object_count > 0);
        self->object_count -= 1;
        self->next_object_slot = slot;
    } else {
        assert(self->plane_count > 0);
        self->plane_count -= 1;
        self->next_plane_slot = slot - PT_SCENE_OBJECT_MAX_SIZE;
    }
    self->flags |= PT_SCENE_FLAG_DIRTY;
    return true;
}
