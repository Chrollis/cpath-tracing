#include "pt_uss.h"
#include <assert.h>
#include <math.h>
#include <stdlib.h>
#include "pt_shapes.h"

PT_USS pt_uss_create(PT_List* objects, const PT_AABB* box, size_t nx, size_t ny, size_t nz) {
    assert(objects != NULL && box != NULL);
    assert(nx != 0 && ny != 0 && nz != 0);
    assert(nx <= SIZE_MAX / ny);
    size_t xy = nx * ny;
    assert(xy <= SIZE_MAX / nz);
    size_t cell_count = xy * nz;
    assert(cell_count <= SIZE_MAX / sizeof(PT_USSCell));

    PT_USS uss = {0};
    uss.nx = nx;
    uss.ny = ny;
    uss.nz = nz;
    uss.cell_count = cell_count;
    uss.bounds = *box;

    PT_Vector3D diag = pt_vector3d_sub(box->mx, box->mn);
    assert(diag.x > 0.0 && diag.y > 0.0 && diag.z > 0.0);
    uss.step = (PT_Vector3D){diag.x / nx, diag.y / ny, diag.z / nz};
    uss.inv_step = (PT_Vector3D){1.0 / uss.step.x, 1.0 / uss.step.y, 1.0 / uss.step.z};

    if (objects->size == 0) return uss;
    uss.cells = (PT_USSCell*)calloc(cell_count, sizeof(PT_USSCell));
    assert(uss.cells != NULL);
    for (size_t i = 0; i < cell_count; ++i) {
        uss.cells[i].indices = pt_list_create(0, NULL, sizeof(size_t));
    }

    PT_AABB all_box = pt_shape_bounding_box((PT_Shape*)pt_list_front(objects));
    for (size_t i = 1; i < objects->size; ++i) {
        PT_Shape* obj = (PT_Shape*)pt_list_get(objects, i);
        PT_AABB b = pt_shape_bounding_box(obj);
        all_box = pt_aabb_merge(&all_box, &b);
    }
    assert(all_box.mn.x >= box->mn.x && all_box.mx.x <= box->mx.x);
    assert(all_box.mn.y >= box->mn.y && all_box.mx.y <= box->mx.y);
    assert(all_box.mn.z >= box->mn.z && all_box.mx.z <= box->mx.z);

    for (size_t i = 0; i < objects->size; ++i) {
        PT_Shape* obj = (PT_Shape*)pt_list_get(objects, i);
        PT_AABB b = pt_shape_bounding_box(obj);

        double dx0 = (b.mn.x - box->mn.x) * uss.inv_step.x;
        double dx1 = (b.mx.x - box->mn.x) * uss.inv_step.x;
        double dy0 = (b.mn.y - box->mn.y) * uss.inv_step.y;
        double dy1 = (b.mx.y - box->mn.y) * uss.inv_step.y;
        double dz0 = (b.mn.z - box->mn.z) * uss.inv_step.z;
        double dz1 = (b.mx.z - box->mn.z) * uss.inv_step.z;

        size_t ix0 = (size_t)floor(pt_clamp(dx0, 0.0, nx - 1.0)), ix1 = (size_t)floor(pt_clamp(dx1, 0.0, nx - 1.0));
        size_t iy0 = (size_t)floor(pt_clamp(dy0, 0.0, ny - 1.0)), iy1 = (size_t)floor(pt_clamp(dy1, 0.0, ny - 1.0));
        size_t iz0 = (size_t)floor(pt_clamp(dz0, 0.0, nz - 1.0)), iz1 = (size_t)floor(pt_clamp(dz1, 0.0, nz - 1.0));

        for (size_t ix = ix0; ix <= ix1; ++ix)
            for (size_t iy = iy0; iy <= iy1; ++iy)
                for (size_t iz = iz0; iz <= iz1; ++iz)
                    pt_list_push_back(&uss.cells[ix + nx * (iy + ny * iz)].indices, &i);
    }
    return uss;
}

void pt_uss_destroy(PT_USS* self) {
    assert(self != NULL);
    if (self->cells != NULL) {
        for (size_t i = 0; i < self->cell_count; ++i) {
            pt_list_destroy(&self->cells[i].indices);
        }
    }
    free(self->cells);
    *self = (PT_USS){0};
}

bool pt_uss_intersect(
    const PT_USS* self, const PT_List* objects, PT_Ray ray, double t_mn, double t_mx, PT_HitRecord* rec) {
    assert(self != NULL && objects != NULL && rec != NULL);
    if (self->cells == NULL) return false;
    double t_en, t_ex;
    if (!pt_aabb_hit(&self->bounds, ray, t_mn, t_mx, &t_en, &t_ex)) {
        return false;
    }
    PT_Vector3D p = pt_ray_at(ray, t_en);
    PT_Vector3D dp = pt_vector3d_sub(p, self->bounds.mn);
    size_t ix = (size_t)floor(pt_clamp(dp.x * self->inv_step.x, 0.0, self->nx - 1.0));
    size_t iy = (size_t)floor(pt_clamp(dp.y * self->inv_step.y, 0.0, self->ny - 1.0));
    size_t iz = (size_t)floor(pt_clamp(dp.z * self->inv_step.z, 0.0, self->nz - 1.0));

    double t = t_en;
    double closest_so_far = t_mx;
    bool hit = false;
    while (t <= t_ex && t <= closest_so_far + PT_EPS) {
        double ntx = (ix + (ray.dir.x > 0.0 ? 1 : 0)) * self->step.x + self->bounds.mn.x;
        double nty = (iy + (ray.dir.y > 0.0 ? 1 : 0)) * self->step.y + self->bounds.mn.y;
        double ntz = (iz + (ray.dir.z > 0.0 ? 1 : 0)) * self->step.z + self->bounds.mn.z;
        double tx = (fabs(ray.dir.x) > PT_EPS) ? (ntx - ray.ori.x) / ray.dir.x : INFINITY;
        double ty = (fabs(ray.dir.y) > PT_EPS) ? (nty - ray.ori.y) / ray.dir.y : INFINITY;
        double tz = (fabs(ray.dir.z) > PT_EPS) ? (ntz - ray.ori.z) / ray.dir.z : INFINITY;

        double cell_exit = fmin(fmin(tx, ty), fmin(tz, t_ex));
        double shape_t_min = fmax(t_mn, t - PT_EPS);
        double shape_t_max = fmin(closest_so_far, cell_exit + PT_EPS);
        PT_List* cell_indices = &self->cells[ix + self->nx * (iy + self->ny * iz)].indices;
        for (size_t i = 0; i < cell_indices->size; ++i) {
            PT_HitRecord candidate = {0};
            size_t obj_index = *(const size_t*)pt_list_get_const(cell_indices, i);
            const PT_Shape* obj = (const PT_Shape*)pt_list_get_const(objects, obj_index);
            if (pt_shape_intersect(obj, ray, shape_t_min, shape_t_max, &candidate)) {
                if (candidate.t < closest_so_far) {
                    closest_so_far = candidate.t;
                    *rec = candidate;
                    hit = true;
                }
            }
        }

        if (tx < ty && tx < tz) {
            if (ray.dir.x > 0) {
                if (ix == self->nx - 1) break;
                ix += 1;
            } else {
                if (ix == 0) break;
                ix -= 1;
            }
            t = tx;
        } else if (ty < tz) {
            if (ray.dir.y > 0) {
                if (iy == self->ny - 1) break;
                iy += 1;
            } else {
                if (iy == 0) break;
                iy -= 1;
            }
            t = ty;
        } else {
            if (ray.dir.z > 0) {
                if (iz == self->nz - 1) break;
                iz += 1;
            } else {
                if (iz == 0) break;
                iz -= 1;
            }
            t = tz;
        }
    }
    return hit;
}

bool pt_uss_any_hit(const PT_USS* self, const PT_List* objects, PT_Ray ray, double t_mn, double t_mx) {
    assert(self != NULL && objects != NULL);
    if (self->cells == NULL) return false;
    double t_en, t_ex;
    if (!pt_aabb_hit(&self->bounds, ray, t_mn, t_mx, &t_en, &t_ex)) {
        return false;
    }
    PT_Vector3D p = pt_ray_at(ray, t_en);
    PT_Vector3D dp = pt_vector3d_sub(p, self->bounds.mn);
    size_t ix = (size_t)floor(pt_clamp(dp.x * self->inv_step.x, 0.0, self->nx - 1.0));
    size_t iy = (size_t)floor(pt_clamp(dp.y * self->inv_step.y, 0.0, self->ny - 1.0));
    size_t iz = (size_t)floor(pt_clamp(dp.z * self->inv_step.z, 0.0, self->nz - 1.0));

    double t = t_en;
    while (t <= t_ex) {
        double ntx = (ix + (ray.dir.x > 0.0 ? 1 : 0)) * self->step.x + self->bounds.mn.x;
        double nty = (iy + (ray.dir.y > 0.0 ? 1 : 0)) * self->step.y + self->bounds.mn.y;
        double ntz = (iz + (ray.dir.z > 0.0 ? 1 : 0)) * self->step.z + self->bounds.mn.z;
        double tx = (fabs(ray.dir.x) > PT_EPS) ? (ntx - ray.ori.x) / ray.dir.x : INFINITY;
        double ty = (fabs(ray.dir.y) > PT_EPS) ? (nty - ray.ori.y) / ray.dir.y : INFINITY;
        double tz = (fabs(ray.dir.z) > PT_EPS) ? (ntz - ray.ori.z) / ray.dir.z : INFINITY;

        double cell_exit = fmin(fmin(tx, ty), fmin(tz, t_ex));
        double shape_t_min = fmax(t_mn, t - PT_EPS);
        double shape_t_max = fmin(t_mx, cell_exit + PT_EPS);
        PT_List* cell_indices = &self->cells[ix + self->nx * (iy + self->ny * iz)].indices;
        for (size_t i = 0; i < cell_indices->size; ++i) {
            size_t obj_index = *(const size_t*)pt_list_get_const(cell_indices, i);

            const PT_Shape* obj = (const PT_Shape*)pt_list_get_const(objects, obj_index);

            if (shape_t_min <= shape_t_max && pt_shape_any_hit(obj, ray, shape_t_min, shape_t_max)) {
                return true;
            }
        }

        if (tx < ty && tx < tz) {
            if (ray.dir.x > 0) {
                if (ix == self->nx - 1) break;
                ix += 1;
            } else {
                if (ix == 0) break;
                ix -= 1;
            }
            t = tx;
        } else if (ty < tz) {
            if (ray.dir.y > 0) {
                if (iy == self->ny - 1) break;
                iy += 1;
            } else {
                if (iy == 0) break;
                iy -= 1;
            }
            t = ty;
        } else {
            if (ray.dir.z > 0) {
                if (iz == self->nz - 1) break;
                iz += 1;
            } else {
                if (iz == 0) break;
                iz -= 1;
            }
            t = tz;
        }
    }
    return false;
}