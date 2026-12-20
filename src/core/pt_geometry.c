#include "pt_geometry.h"
#include "pt_assert.h"
#include <math.h>

bool pt_aabb_hit(const PT_AABB* aabb, PT_Ray ray, double t_mn, double t_mx, double* t_en, double* t_ex) {
    PT_ASSERT(aabb != NULL && t_en != NULL && t_ex != NULL);
    double t0 = t_mn, t1 = t_mx;
    {
        double inv_d = ray.inv_dir.x;
        if (fabs(ray.dir.x) < PT_EPS) {
            if (ray.ori.x < aabb->mn.x - PT_EPS || ray.ori.x > aabb->mx.x + PT_EPS) return false;
        } else {
            double t_near = inv_d * (aabb->mn.x - ray.ori.x);
            double t_far = inv_d * (aabb->mx.x - ray.ori.x);
            if (inv_d < -PT_EPS) {
                double tmp = t_far;
                t_far = t_near;
                t_near = tmp;
            }
            if (t_near > t0 + PT_EPS) t0 = t_near;
            if (t_far < t1 - PT_EPS) t1 = t_far;
            if (t0 > t1 + PT_EPS) return false;
        }
    }
    {
        double inv_d = ray.inv_dir.y;
        if (fabs(ray.dir.y) < PT_EPS) {
            if (ray.ori.y < aabb->mn.y - PT_EPS || ray.ori.y > aabb->mx.y + PT_EPS) return false;
        } else {
            double t_near = inv_d * (aabb->mn.y - ray.ori.y);
            double t_far = inv_d * (aabb->mx.y - ray.ori.y);
            if (inv_d < -PT_EPS) {
                double tmp = t_far;
                t_far = t_near;
                t_near = tmp;
            }
            if (t_near > t0 + PT_EPS) t0 = t_near;
            if (t_far < t1 - PT_EPS) t1 = t_far;
            if (t0 > t1 + PT_EPS) return false;
        }
    }
    {
        double inv_d = ray.inv_dir.z;
        if (fabs(ray.dir.z) < PT_EPS) {
            if (ray.ori.z < aabb->mn.z - PT_EPS || ray.ori.z > aabb->mx.z + PT_EPS) return false;
        } else {
            double t_near = inv_d * (aabb->mn.z - ray.ori.z);
            double t_far = inv_d * (aabb->mx.z - ray.ori.z);
            if (inv_d < -PT_EPS) {
                double tmp = t_far;
                t_far = t_near;
                t_near = tmp;
            }
            if (t_near > t0 + PT_EPS) t0 = t_near;
            if (t_far < t1 - PT_EPS) t1 = t_far;
            if (t0 > t1 + PT_EPS) return false;
        }
    }
    *t_en = t0;
    *t_ex = t1;
    return true;
}

bool pt_aabb_any_hit(const PT_AABB* aabb, PT_Ray ray, double t_mn, double t_mx) {
    PT_ASSERT(aabb != NULL);
    double t0 = t_mn, t1 = t_mx;
    {
        double inv_d = ray.inv_dir.x;
        if (fabs(ray.dir.x) < PT_EPS) {
            if (ray.ori.x < aabb->mn.x - PT_EPS || ray.ori.x > aabb->mx.x + PT_EPS) return false;
        } else {
            double t_near = inv_d * (aabb->mn.x - ray.ori.x);
            double t_far = inv_d * (aabb->mx.x - ray.ori.x);
            if (inv_d < -PT_EPS) {
                double tmp = t_far;
                t_far = t_near;
                t_near = tmp;
            }
            if (t_near > t0 + PT_EPS) t0 = t_near;
            if (t_far < t1 - PT_EPS) t1 = t_far;
            if (t0 > t1 + PT_EPS) return false;
        }
    }
    {
        double inv_d = ray.inv_dir.y;
        if (fabs(ray.dir.y) < PT_EPS) {
            if (ray.ori.y < aabb->mn.y - PT_EPS || ray.ori.y > aabb->mx.y + PT_EPS) return false;
        } else {
            double t_near = inv_d * (aabb->mn.y - ray.ori.y);
            double t_far = inv_d * (aabb->mx.y - ray.ori.y);
            if (inv_d < -PT_EPS) {
                double tmp = t_far;
                t_far = t_near;
                t_near = tmp;
            }
            if (t_near > t0 + PT_EPS) t0 = t_near;
            if (t_far < t1 - PT_EPS) t1 = t_far;
            if (t0 > t1 + PT_EPS) return false;
        }
    }
    {
        double inv_d = ray.inv_dir.z;
        if (fabs(ray.dir.z) < PT_EPS) {
            if (ray.ori.z < aabb->mn.z - PT_EPS || ray.ori.z > aabb->mx.z + PT_EPS) return false;
        } else {
            double t_near = inv_d * (aabb->mn.z - ray.ori.z);
            double t_far = inv_d * (aabb->mx.z - ray.ori.z);
            if (inv_d < -PT_EPS) {
                double tmp = t_far;
                t_far = t_near;
                t_near = tmp;
            }
            if (t_near > t0 + PT_EPS) t0 = t_near;
            if (t_far < t1 - PT_EPS) t1 = t_far;
            if (t0 > t1 + PT_EPS) return false;
        }
    }
    return true;
}

PT_AABB pt_aabb_merge(const PT_AABB* a, const PT_AABB* b) {
    PT_ASSERT(a != NULL && b != NULL);
    PT_Vector3D mn = {fmin(a->mn.x, b->mn.x), fmin(a->mn.y, b->mn.y), fmin(a->mn.z, b->mn.z)};
    PT_Vector3D mx = {fmax(a->mx.x, b->mx.x), fmax(a->mx.y, b->mx.y), fmax(a->mx.z, b->mx.z)};
    return (PT_AABB){mn, mx};
}

PT_AABB pt_aabb_merge_point(const PT_AABB* aabb, PT_Vector3D point) {
    PT_ASSERT(aabb != NULL);
    PT_Vector3D mn = {fmin(aabb->mn.x, point.x), fmin(aabb->mn.y, point.y), fmin(aabb->mn.z, point.z)};
    PT_Vector3D mx = {fmax(aabb->mn.x, point.x), fmax(aabb->mn.y, point.y), fmax(aabb->mn.z, point.z)};
    return (PT_AABB){mn, mx};
}

PT_Ray pt_ray_create(PT_Vector3D ori, PT_Vector3D dir) {
    dir = pt_vector3d_unit(dir);
    PT_Vector3D inv_dir = {1.0 / dir.x, 1.0 / dir.y, 1.0 / dir.z};
    return (PT_Ray){ori, dir, inv_dir};
}

PT_Ray pt_ray_offset_create(PT_Vector3D ori, PT_Vector3D dir, double offset) {
    PT_Ray ray = pt_ray_create(ori, dir);
    ray.ori = pt_vector3d_add(ray.ori, pt_vector3d_mul(ray.dir, offset));
    return ray;
}

PT_Vector3D pt_ray_at(PT_Ray ray, double t) {
    return pt_vector3d_add(ray.ori, pt_vector3d_mul(ray.dir, t));
}

PT_Ray pt_ray_offset(PT_Ray ray, double offset) {
    ray.ori = pt_ray_at(ray, offset);
    return ray;
}

PT_Vector3D pt_tbn_apply_normal(const PT_TBN* tbn, PT_Vector3D tangent_normal) {
    PT_ASSERT(tbn != NULL);
    return pt_vector3d_unit(pt_vector3d_add(
        pt_vector3d_mul(tbn->tangent, tangent_normal.x),
        pt_vector3d_add(
            pt_vector3d_mul(tbn->bitangent, tangent_normal.y),
            pt_vector3d_mul(tbn->normal, tangent_normal.z))));
}
