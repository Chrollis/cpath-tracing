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
                pt_bvh_create(self->shape_slots, PT_SCENE_BOUNDED_SHAPE_MAX_SIZE, self->params.bvh_leaf_size);
            break;
        case PT_SCENE_USS:
            self->as.uss = pt_uss_create(
                self->shape_slots, PT_SCENE_BOUNDED_SHAPE_MAX_SIZE, self->params.uss_nx, self->params.uss_ny,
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
    for (size_t i = 0; i < PT_SCENE_SHAPE_SLOT_MAX_SIZE; ++i) {
        free(self->shape_slots[i]);
    }
    for (size_t i = 0; i < PT_SCENE_LIGHT_SLOT_MAX_SIZE; ++i) {
        free(self->light_slots[i]);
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

    double closest_unbounded_t = t_mx;
    bool hit_unbounded = false;
    PT_HitRecord unbounded_rec = {0};
    for (size_t slot = PT_SCENE_BOUNDED_SHAPE_MAX_SIZE; slot < PT_SCENE_SHAPE_SLOT_MAX_SIZE; ++slot) {
        const PT_Shape* shape = self->shape_slots[slot];
        if (shape == NULL) continue;
        PT_HitRecord candidate = {0};
        candidate.object_id = (PT_ObjectId)slot;
        if (pt_shape_intersect(shape, ray, t_mn, closest_unbounded_t, &candidate)) {
            closest_unbounded_t = candidate.t;
            unbounded_rec = candidate;
            hit_unbounded = true;
        }
    }

    bool hit_bounded = false;
    PT_HitRecord bounded_rec = {0};
    double bounded_t_max = hit_unbounded ? closest_unbounded_t : t_mx;
    switch (self->kind) {
        case PT_SCENE_BVH:
            hit_bounded = pt_bvh_intersect(
                &self->as.bvh,
                self->shape_slots,
                PT_SCENE_BOUNDED_SHAPE_MAX_SIZE,
                ray,
                t_mn,
                bounded_t_max,
                &bounded_rec);
            break;
        case PT_SCENE_USS:
            hit_bounded = pt_uss_intersect(
                &self->as.uss,
                self->shape_slots,
                PT_SCENE_BOUNDED_SHAPE_MAX_SIZE,
                ray,
                t_mn,
                bounded_t_max,
                &bounded_rec);
            break;
        default:
            assert(false);
    }

    if (hit_unbounded && (!hit_bounded || unbounded_rec.t < bounded_rec.t)) {
        *rec = unbounded_rec;
        return true;
    }
    if (hit_bounded) {
        *rec = bounded_rec;
        return true;
    }
    return false;
}

bool pt_scene_any_hit(const PT_Scene* self, PT_Ray ray, double t_mn, double t_mx) {
    assert(self != NULL);
    assert(!pt_scene_dirty(self));
    if (pt_scene_dirty(self)) return false;

    for (size_t slot = PT_SCENE_BOUNDED_SHAPE_MAX_SIZE; slot < PT_SCENE_SHAPE_SLOT_MAX_SIZE; ++slot) {
        const PT_Shape* shape = self->shape_slots[slot];
        if (shape == NULL) continue;
        if (pt_shape_any_hit(shape, ray, t_mn, t_mx)) return true;
    }
    switch (self->kind) {
        case PT_SCENE_BVH:
            return pt_bvh_any_hit(
                &self->as.bvh, self->shape_slots, PT_SCENE_BOUNDED_SHAPE_MAX_SIZE, ray, t_mn, t_mx);
        case PT_SCENE_USS:
            return pt_uss_any_hit(
                &self->as.uss, self->shape_slots, PT_SCENE_BOUNDED_SHAPE_MAX_SIZE, ray, t_mn, t_mx);
        default:
            assert(false);
    }
    return false;
}

static PT_ObjectId pt_scene_add_shape_to_region(
    PT_Scene* self, size_t slot_begin, size_t slot_capacity, size_t* count, size_t* next_slot, const PT_Shape* shape) {
    assert(self != NULL && shape != NULL && count != NULL && next_slot != NULL);
    assert(slot_begin + slot_capacity <= PT_SCENE_SHAPE_SLOT_MAX_SIZE);
    if (*count >= slot_capacity) return PT_OBJECT_ID_INVALID;

    size_t local = *next_slot;
    for (size_t scanned = 0; scanned < slot_capacity; ++scanned) {
        size_t slot = slot_begin + local;
        if (self->shape_slots[slot] == NULL) {
            PT_Shape* stored = (PT_Shape*)malloc(sizeof(PT_Shape));
            assert(stored != NULL);
            *stored = *shape;
            self->shape_slots[slot] = stored;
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

PT_ObjectId pt_scene_add_shape(PT_Scene* self, const PT_Shape* obj) {
    assert(self != NULL && obj != NULL);
    if (pt_shape_kind_is_unbounded(obj->kind)) {
        return pt_scene_add_shape_to_region(
            self,
            PT_SCENE_BOUNDED_SHAPE_MAX_SIZE,
            PT_SCENE_UNBOUNDED_SHAPE_MAX_SIZE,
            &self->unbounded_shape_count,
            &self->next_unbounded_shape_slot,
            obj);
    }
    return pt_scene_add_shape_to_region(
        self,
        0,
        PT_SCENE_BOUNDED_SHAPE_MAX_SIZE,
        &self->bounded_shape_count,
        &self->next_bounded_shape_slot,
        obj);
}

const PT_Shape* pt_scene_get_shape(const PT_Scene* self, PT_ObjectId id) {
    assert(self != NULL);
    if (id >= (PT_ObjectId)PT_SCENE_SHAPE_SLOT_MAX_SIZE) return NULL;
    return self->shape_slots[(size_t)id];
}

bool pt_scene_remove_shape(PT_Scene* self, PT_ObjectId id) {
    assert(self != NULL);
    if (id >= (PT_ObjectId)PT_SCENE_SHAPE_SLOT_MAX_SIZE) return false;

    size_t slot = (size_t)id;
    if (self->shape_slots[slot] == NULL) return false;

    free(self->shape_slots[slot]);
    self->shape_slots[slot] = NULL;
    if (slot < PT_SCENE_BOUNDED_SHAPE_MAX_SIZE) {
        assert(self->bounded_shape_count > 0);
        self->bounded_shape_count -= 1;
        self->next_bounded_shape_slot = slot;
    } else {
        assert(self->unbounded_shape_count > 0);
        self->unbounded_shape_count -= 1;
        self->next_unbounded_shape_slot = slot - PT_SCENE_BOUNDED_SHAPE_MAX_SIZE;
    }
    self->flags |= PT_SCENE_FLAG_DIRTY;
    return true;
}

static PT_ObjectId pt_scene_add_light_helper(PT_Scene* self, const PT_Light* light) {
    assert(self != NULL && light != NULL);
    if (self->light_count >= PT_SCENE_LIGHT_SLOT_MAX_SIZE) return PT_OBJECT_ID_INVALID;

    size_t slot = self->next_light_slot;
    for (size_t scanned = 0; scanned < PT_SCENE_LIGHT_SLOT_MAX_SIZE; ++scanned) {
        if (self->light_slots[slot] == NULL) {
            PT_Light* stored = (PT_Light*)malloc(sizeof(PT_Light));
            assert(stored != NULL);
            *stored = *light;
            self->light_slots[slot] = stored;
            self->light_count += 1;
            self->next_light_slot = (slot + 1) % PT_SCENE_LIGHT_SLOT_MAX_SIZE;
            return (PT_ObjectId)slot;
        }
        slot = (slot + 1) % PT_SCENE_LIGHT_SLOT_MAX_SIZE;
    }
    assert(false);
    return PT_OBJECT_ID_INVALID;
}

PT_ObjectId pt_scene_add_light(PT_Scene* self, const PT_Light* lit) {
    assert(self != NULL && lit != NULL);
    return pt_scene_add_light_helper(self, lit);
}

const PT_Light* pt_scene_get_light(const PT_Scene* self, PT_ObjectId id) {
    assert(self != NULL);
    if (id >= (PT_ObjectId)PT_SCENE_LIGHT_SLOT_MAX_SIZE) return NULL;
    return self->light_slots[(size_t)id];
}

bool pt_scene_remove_light(PT_Scene* self, PT_ObjectId id) {
    assert(self != NULL);
    if (id >= (PT_ObjectId)PT_SCENE_LIGHT_SLOT_MAX_SIZE) return false;

    size_t slot = (size_t)id;
    if (self->light_slots[slot] == NULL) return false;

    free(self->light_slots[slot]);
    self->light_slots[slot] = NULL;

    assert(self->light_count > 0);
    self->light_count -= 1;
    self->next_light_slot = slot;
    return true;
}
