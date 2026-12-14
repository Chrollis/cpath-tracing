#ifndef PT_GEOMETRY_H
#define PT_GEOMETRY_H

#include <stdint.h>
#include "pt_color.h"
#include "pt_maths.h"

typedef struct {
    Vector3D mn, mx;
} AABB;

#define RAY_OFFSET 1e-5
typedef struct {
    Vector3D ori, dir, inv_dir;
} Ray;

#define HIT_FLAG_FRONT_FACE 0x00000001u
typedef struct {
    double t, u, v;
    uint32_t material_index;
    uint32_t flags;

    Vector3D point, normal;
    Vector3D tangent, bitangent;
} HitRecord;

typedef struct {
    uint32_t object_id;
    double ior;
    Color transmission_color;
    double absorption_strength;
} Medium;

bool aabb_hit_interval(const AABB* aabb, Ray ray, double t_mn, double t_mx, double* t_en, double* t_ex);
bool aabb_hit(const AABB* aabb, Ray ray, double t_mn, double t_mx);
AABB aabb_merge(const AABB* a, const AABB* b);

Ray ray_create(Vector3D ori, Vector3D dir);
Vector3D ray_at(Ray ray, double t);
Ray ray_offset(Ray ray, double offset);

#endif  // PT_GEOMETRY_H
