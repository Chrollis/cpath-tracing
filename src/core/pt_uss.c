#include "pt_uss.h"
#include "pt_assert.h"
#include <limits.h>
#include <math.h>
#include <stdlib.h>
#include "pt_shapes.h"

PT_USS pt_uss_create(PT_Shape* const* slots, int slot_count, int nx, int ny, int nz) {
    PT_ASSERT(slots != NULL || slot_count == 0);
    PT_ASSERT(slot_count >= 0 && nx > 0 && ny > 0 && nz > 0);
    PT_ASSERT(nx <= INT_MAX / ny);
    int xy = nx * ny;
    PT_ASSERT(xy <= INT_MAX / nz);
    int cell_count = xy * nz;
    PT_ASSERT(cell_count <= INT_MAX / (int)sizeof(PT_USSCell));

    PT_USS uss = {0};
    uss.nx = nx;
    uss.ny = ny;
    uss.nz = nz;
    uss.cell_count = cell_count;

    bool found = false;
    PT_AABB bounds = {0};
    for (int i = 0; i < slot_count; ++i) {
        const PT_Shape* shape = slots[i];
        if (shape == NULL) continue;
        PT_AABB shape_bounds = pt_shape_bounding_box(shape);
        if (!found) {
            bounds = shape_bounds;
            found = true;
        } else {
            bounds = pt_aabb_merge(&bounds, &shape_bounds);
        }
    }
    if (!found) return uss;

    PT_Vector3D diag = pt_vector3d_sub(bounds.mx, bounds.mn);
    double max_extent = fmax(diag.x, fmax(diag.y, diag.z));
    double padding = fmax(max_extent * 1e-4, 1e-6);
    PT_Vector3D expansion = {padding, padding, padding};

    uss.bounds.mn = pt_vector3d_sub(bounds.mn, expansion);
    uss.bounds.mx = pt_vector3d_add(bounds.mx, expansion);
    diag = pt_vector3d_sub(uss.bounds.mx, uss.bounds.mn);

    uss.step = (PT_Vector3D){diag.x / nx, diag.y / ny, diag.z / nz};
    uss.inv_step = (PT_Vector3D){1.0 / uss.step.x, 1.0 / uss.step.y, 1.0 / uss.step.z};

    uss.cells = (PT_USSCell*)calloc(cell_count, sizeof(PT_USSCell));
    PT_ASSERT(uss.cells != NULL);
    for (int i = 0; i < cell_count; ++i) {
        uss.cells[i].indices = pt_list_create(0, NULL, (int)sizeof(int));
    }

    for (int i = 0; i < slot_count; ++i) {
        const PT_Shape* shape = slots[i];
        if (shape == NULL) continue;
        PT_AABB b = pt_shape_bounding_box(shape);

        double dx0 = (b.mn.x - uss.bounds.mn.x) * uss.inv_step.x;
        double dx1 = (b.mx.x - uss.bounds.mn.x) * uss.inv_step.x;
        double dy0 = (b.mn.y - uss.bounds.mn.y) * uss.inv_step.y;
        double dy1 = (b.mx.y - uss.bounds.mn.y) * uss.inv_step.y;
        double dz0 = (b.mn.z - uss.bounds.mn.z) * uss.inv_step.z;
        double dz1 = (b.mx.z - uss.bounds.mn.z) * uss.inv_step.z;

        int ix0 = (int)floor(pt_clamp(dx0, 0.0, nx - 1.0)), ix1 = (int)floor(pt_clamp(dx1, 0.0, nx - 1.0));
        int iy0 = (int)floor(pt_clamp(dy0, 0.0, ny - 1.0)), iy1 = (int)floor(pt_clamp(dy1, 0.0, ny - 1.0));
        int iz0 = (int)floor(pt_clamp(dz0, 0.0, nz - 1.0)), iz1 = (int)floor(pt_clamp(dz1, 0.0, nz - 1.0));

        for (int ix = ix0; ix <= ix1; ++ix)
            for (int iy = iy0; iy <= iy1; ++iy)
                for (int iz = iz0; iz <= iz1; ++iz)
                    pt_list_push_back(&uss.cells[ix + nx * (iy + ny * iz)].indices, &i);
    }
    return uss;
}

void pt_uss_destroy(PT_USS* self) {
    PT_ASSERT(self != NULL);
    if (self->cells != NULL) {
        for (int i = 0; i < self->cell_count; ++i) {
            pt_list_destroy(&self->cells[i].indices);
        }
    }
    free(self->cells);
    *self = (PT_USS){0};
}

bool pt_uss_intersect(
    const PT_USS* self,
    PT_Shape* const* slots,
    int slot_count,
    PT_Ray ray,
    double t_mn,
    double t_mx,
    PT_HitRecord* rec) {
    PT_ASSERT(self != NULL && slots != NULL && slot_count >= 0 && rec != NULL);
    if (self->cells == NULL) return false;
    double t_en, t_ex;
    if (!pt_aabb_hit(&self->bounds, ray, t_mn, t_mx, &t_en, &t_ex)) {
        return false;
    }
    PT_Vector3D p = pt_ray_at(ray, t_en);
    PT_Vector3D dp = pt_vector3d_sub(p, self->bounds.mn);
    int ix = (int)floor(pt_clamp(dp.x * self->inv_step.x, 0.0, self->nx - 1.0));
    int iy = (int)floor(pt_clamp(dp.y * self->inv_step.y, 0.0, self->ny - 1.0));
    int iz = (int)floor(pt_clamp(dp.z * self->inv_step.z, 0.0, self->nz - 1.0));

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
        for (int i = 0; i < cell_indices->size; ++i) {
            PT_HitRecord candidate = {0};
            int obj_index = *(const int*)pt_list_get_const(cell_indices, i);
            PT_ASSERT(obj_index >= 0 && obj_index < slot_count);
            if (obj_index < 0 || obj_index >= slot_count) continue;
            const PT_Shape* obj = slots[obj_index];
            if (obj == NULL) continue;
            candidate.object_id = obj_index;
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

bool pt_uss_any_hit(
    const PT_USS* self,
    PT_Shape* const* slots,
    int slot_count,
    PT_Ray ray,
    double t_mn,
    double t_mx) {
    PT_ASSERT(self != NULL && slots != NULL && slot_count >= 0);
    if (self->cells == NULL) return false;
    double t_en, t_ex;
    if (!pt_aabb_hit(&self->bounds, ray, t_mn, t_mx, &t_en, &t_ex)) {
        return false;
    }
    PT_Vector3D p = pt_ray_at(ray, t_en);
    PT_Vector3D dp = pt_vector3d_sub(p, self->bounds.mn);
    int ix = (int)floor(pt_clamp(dp.x * self->inv_step.x, 0.0, self->nx - 1.0));
    int iy = (int)floor(pt_clamp(dp.y * self->inv_step.y, 0.0, self->ny - 1.0));
    int iz = (int)floor(pt_clamp(dp.z * self->inv_step.z, 0.0, self->nz - 1.0));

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
        for (int i = 0; i < cell_indices->size; ++i) {
            int obj_index = *(const int*)pt_list_get_const(cell_indices, i);
            PT_ASSERT(obj_index >= 0 && obj_index < slot_count);
            if (obj_index < 0 || obj_index >= slot_count) continue;
            const PT_Shape* obj = slots[obj_index];
            if (obj == NULL) continue;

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
