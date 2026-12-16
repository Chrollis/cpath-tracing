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
            self->as.bvh = pt_bvh_create(&self->objects, self->params.bvh_leaf_size);
            break;
        case PT_SCENE_USS:
            self->as.uss = pt_uss_create(&self->objects, self->params.uss_nx, self->params.uss_ny, self->params.uss_nz);
            break;
        default:
            assert(false);
    }
    self->flags &= ~PT_SCENE_FLAG_DIRTY;
}

PT_Scene pt_scene_create(PT_SceneKind kind, PT_SceneAccelParams params) {
    PT_Scene s = {0};
    s.kind = kind;
    s.objects = pt_list_create(0, NULL, sizeof(PT_Shape));
    s.planes = pt_list_create(0, NULL, sizeof(PT_Shape));
    s.params = params;
    pt_scene_build_accel(&s);
    return s;
}

void pt_scene_destroy(PT_Scene* self) {
    assert(self != NULL);
    pt_list_destroy(&self->objects);
    pt_list_destroy(&self->planes);
    pt_scene_destroy_accel(self);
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
    for (size_t i = 0; i < self->planes.size; ++i) {
        const PT_Shape* plane = (const PT_Shape*)pt_list_get_const(&self->planes, i);
        PT_HitRecord candidate = {0};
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
            hit_object = pt_bvh_intersect(&self->as.bvh, &self->objects, ray, t_mn, object_t_max, &object_rec);
            break;
        case PT_SCENE_USS:
            hit_object = pt_uss_intersect(&self->as.uss, &self->objects, ray, t_mn, object_t_max, &object_rec);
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

    for (size_t i = 0; i < self->planes.size; ++i) {
        const PT_Shape* plane = (const PT_Shape*)pt_list_get_const(&self->planes, i);
        if (pt_shape_any_hit(plane, ray, t_mn, t_mx)) return true;
    }
    switch (self->kind) {
        case PT_SCENE_BVH:
            return pt_bvh_any_hit(&self->as.bvh, &self->objects, ray, t_mn, t_mx);
        case PT_SCENE_USS:
            return pt_uss_any_hit(&self->as.uss, &self->objects, ray, t_mn, t_mx);
        default:
            assert(false);
    }
    return false;
}

void pt_scene_add_object(PT_Scene* self, const PT_Shape* obj) {
    assert(self != NULL && obj != NULL && obj->kind != PT_SHAPE_PLANE);
    pt_list_push_back(&self->objects, obj);
    self->flags |= PT_SCENE_FLAG_DIRTY;
}

void pt_scene_add_plane(PT_Scene* self, const PT_Shape* pln) {
    assert(self != NULL && pln != NULL && pln->kind == PT_SHAPE_PLANE);
    pt_list_push_back(&self->planes, pln);
    self->flags |= PT_SCENE_FLAG_DIRTY;
}

void pt_scene_remove_object(PT_Scene* self, size_t pos) {
    assert(self != NULL && pos < self->objects.size);
    pt_list_erase(&self->objects, pos);
    self->flags |= PT_SCENE_FLAG_DIRTY;
}

void pt_scene_remove_plane(PT_Scene* self, size_t pos) {
    assert(self != NULL && pos < self->planes.size);
    pt_list_erase(&self->planes, pos);
    self->flags |= PT_SCENE_FLAG_DIRTY;
}
