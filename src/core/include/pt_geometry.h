#ifndef PT_GEOMETRY_H
#define PT_GEOMETRY_H

#include <stdint.h>
#include "pt_maths.h"

typedef struct {
    Vector3D mn, mx;
} AABB;

typedef struct {
    Vector3D ori, dir, inv_dir;
} Ray;

typedef struct {
    double t, u, v;
    uint32_t material_index;
    uint32_t flags;

    Vector3D point, normal;
    Vector3D tangent, bitangent;
} HitRecord;

bool aabb_hit_interval(const AABB* aabb, Ray ray, double t_mn, double t_mx, double* t_en, double* t_ex);
bool aabb_hit(const AABB* aabb, Ray ray, double t_mn, double t_mx);
AABB aabb_merge(const AABB* a, const AABB* b);

Ray ray_create(Vector3D ori, Vector3D dir);
Vector3D ray_at(Ray ray, double t);

#endif  // PT_GEOMETRY_H