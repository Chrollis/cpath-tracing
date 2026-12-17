#ifndef PT_GEOMETRY_H
#define PT_GEOMETRY_H

#include <stdint.h>
#include "pt_color.h"
#include "pt_maths.h"

typedef struct PT_AABB {
    PT_Vector3D mn, mx;
} PT_AABB;

#define PT_RAY_OFFSET 1e-5
typedef struct PT_Ray {
    PT_Vector3D ori, dir, inv_dir;
} PT_Ray;

typedef uint64_t PT_ObjectId;

#define PT_OBJECT_ID_INVALID UINT64_MAX

#define PT_HIT_FLAG_FRONT_FACE 1u
#define PT_HIT_FLAG_SOLID 2u

typedef struct PT_TBN {
    PT_Vector3D normal, tangent, bitangent;
} PT_TBN;

typedef struct PT_HitRecord {
    double t, u, v;
    PT_ObjectId pbr_material_id;
    uint32_t flags;

    PT_Vector3D point;
    PT_TBN tbn;
    PT_ObjectId object_id;
} PT_HitRecord;

bool pt_aabb_hit(const PT_AABB* aabb, PT_Ray ray, double t_mn, double t_mx, double* t_en, double* t_ex);
bool pt_aabb_any_hit(const PT_AABB* aabb, PT_Ray ray, double t_mn, double t_mx);
PT_AABB pt_aabb_merge(const PT_AABB* a, const PT_AABB* b);
PT_AABB pt_aabb_merge_point(const PT_AABB* aabb, PT_Vector3D point);

PT_Ray pt_ray_create(PT_Vector3D ori, PT_Vector3D dir);
PT_Ray pt_ray_offset_create(PT_Vector3D ori, PT_Vector3D dir, double offset);
PT_Vector3D pt_ray_at(PT_Ray ray, double t);

#endif  // PT_GEOMETRY_H
