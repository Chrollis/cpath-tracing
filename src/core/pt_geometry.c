#include "pt_geometry.h"
#include <assert.h>
#include <math.h>

bool aabb_hit_interval(const AABB* aabb, Ray ray, double t_mn, double t_mx, double* t_en, double* t_ex) {
    assert(aabb != NULL && t_en != NULL && t_ex != NULL);
    double t0 = t_mn, t1 = t_mx;
    {
        double inv_d = ray.inv_dir.x;
        if (fabs(ray.dir.x) < EPS) {
            if (ray.ori.x < aabb->mn.x - EPS || ray.ori.x > aabb->mx.x + EPS) return false;
        } else {
            double t_near = inv_d * (aabb->mn.x - ray.ori.x);
            double t_far = inv_d * (aabb->mx.x - ray.ori.x);
            if (inv_d < -EPS) {
                double tmp = t_far;
                t_far = t_near;
                t_near = tmp;
            }
            if (t_near > t0 + EPS) t0 = t_near;
            if (t_far < t1 - EPS) t1 = t_far;
            if (t0 > t1 + EPS) return false;
        }
    }
    {
        double inv_d = ray.inv_dir.y;
        if (fabs(ray.dir.y) < EPS) {
            if (ray.ori.y < aabb->mn.y - EPS || ray.ori.y > aabb->mx.y + EPS) return false;
        } else {
            double t_near = inv_d * (aabb->mn.y - ray.ori.y);
            double t_far = inv_d * (aabb->mx.y - ray.ori.y);
            if (inv_d < -EPS) {
                double tmp = t_far;
                t_far = t_near;
                t_near = tmp;
            }
            if (t_near > t0 + EPS) t0 = t_near;
            if (t_far < t1 - EPS) t1 = t_far;
            if (t0 > t1 + EPS) return false;
        }
    }
    {
        double inv_d = ray.inv_dir.z;
        if (fabs(ray.dir.z) < EPS) {
            if (ray.ori.z < aabb->mn.z - EPS || ray.ori.z > aabb->mx.z + EPS) return false;
        } else {
            double t_near = inv_d * (aabb->mn.z - ray.ori.z);
            double t_far = inv_d * (aabb->mx.z - ray.ori.z);
            if (inv_d < -EPS) {
                double tmp = t_far;
                t_far = t_near;
                t_near = tmp;
            }
            if (t_near > t0 + EPS) t0 = t_near;
            if (t_far < t1 - EPS) t1 = t_far;
            if (t0 > t1 + EPS) return false;
        }
    }
    *t_en = t0;
    *t_ex = t1;
    return true;
}

bool aabb_hit(const AABB* aabb, Ray ray, double t_mn, double t_mx) {
    assert(aabb != NULL);
    double t0 = t_mn, t1 = t_mx;
    {
        double inv_d = ray.inv_dir.x;
        if (fabs(ray.dir.x) < EPS) {
            if (ray.ori.x < aabb->mn.x - EPS || ray.ori.x > aabb->mx.x + EPS) return false;
        } else {
            double t_near = inv_d * (aabb->mn.x - ray.ori.x);
            double t_far = inv_d * (aabb->mx.x - ray.ori.x);
            if (inv_d < -EPS) {
                double tmp = t_far;
                t_far = t_near;
                t_near = tmp;
            }
            if (t_near > t0 + EPS) t0 = t_near;
            if (t_far < t1 - EPS) t1 = t_far;
            if (t0 > t1 + EPS) return false;
        }
    }
    {
        double inv_d = ray.inv_dir.y;
        if (fabs(ray.dir.y) < EPS) {
            if (ray.ori.y < aabb->mn.y - EPS || ray.ori.y > aabb->mx.y + EPS) return false;
        } else {
            double t_near = inv_d * (aabb->mn.y - ray.ori.y);
            double t_far = inv_d * (aabb->mx.y - ray.ori.y);
            if (inv_d < -EPS) {
                double tmp = t_far;
                t_far = t_near;
                t_near = tmp;
            }
            if (t_near > t0 + EPS) t0 = t_near;
            if (t_far < t1 - EPS) t1 = t_far;
            if (t0 > t1 + EPS) return false;
        }
    }
    {
        double inv_d = ray.inv_dir.z;
        if (fabs(ray.dir.z) < EPS) {
            if (ray.ori.z < aabb->mn.z - EPS || ray.ori.z > aabb->mx.z + EPS) return false;
        } else {
            double t_near = inv_d * (aabb->mn.z - ray.ori.z);
            double t_far = inv_d * (aabb->mx.z - ray.ori.z);
            if (inv_d < -EPS) {
                double tmp = t_far;
                t_far = t_near;
                t_near = tmp;
            }
            if (t_near > t0 + EPS) t0 = t_near;
            if (t_far < t1 - EPS) t1 = t_far;
            if (t0 > t1 + EPS) return false;
        }
    }
    return true;
}

AABB aabb_merge(const AABB* a, const AABB* b) {
    assert(a != NULL && b != NULL);
    Vector3D mn = {fmin(a->mn.x, b->mn.x), fmin(a->mn.y, b->mn.y), fmin(a->mn.z, b->mn.z)};
    Vector3D mx = {fmax(a->mx.x, b->mx.x), fmax(a->mx.y, b->mx.y), fmax(a->mx.z, b->mx.z)};
    return (AABB){mn, mx};
}

Ray ray_create(Vector3D ori, Vector3D dir) {
    dir = vector3d_unit(dir);
    Vector3D inv_dir = {1.0 / dir.x, 1.0 / dir.y, 1.0 / dir.z};
    return (Ray){ori, dir, inv_dir};
}

Vector3D ray_at(Ray ray, double t) {
    return vector3d_add(ray.ori, vector3d_mul(ray.dir, t));
}

Ray ray_offset(Ray ray, double offset) {
    ray.ori = ray_at(ray, offset);
    return ray;
}