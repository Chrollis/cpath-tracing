#ifndef PT_GEOMETRY_H
#define PT_GEOMETRY_H

#include <stdint.h>
#include "pt_color.h"
#include "pt_maths.h"

typedef struct {
    PT_Vector3D mn, mx;
} PT_AABB;

#define PT_RAY_OFFSET 1e-5
typedef struct {
    PT_Vector3D ori, dir, inv_dir;
} PT_Ray;

#define PT_HIT_FLAG_FRONT_FACE 0x00000001u
typedef struct {
    double t, u, v;
    uint32_t material_index;
    uint32_t flags;

    PT_Vector3D point, normal;
    PT_Vector3D tangent, bitangent;
} PT_HitRecord;

typedef struct {
    uint32_t object_id;
    double ior;
    PT_Color transmission_color;
    double absorption_strength;
} PT_Medium;

bool pt_aabb_hit_interval(const PT_AABB* aabb, PT_Ray ray, double t_mn, double t_mx, double* t_en, double* t_ex);
bool pt_aabb_hit(const PT_AABB* aabb, PT_Ray ray, double t_mn, double t_mx);
PT_AABB pt_aabb_merge(const PT_AABB* a, const PT_AABB* b);

PT_Ray pt_ray_create(PT_Vector3D ori, PT_Vector3D dir);
PT_Vector3D pt_ray_at(PT_Ray ray, double t);
PT_Ray pt_ray_offset(PT_Ray ray, double offset);

#endif  // PT_GEOMETRY_H
