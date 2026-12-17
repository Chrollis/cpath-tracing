#ifndef PT_SHAPES_H
#define PT_SHAPES_H

#include <stdbool.h>
#include <stdint.h>
#include "pt_geometry.h"
#include "pt_maths.h"

#define PT_SHAPE_KIND_UNBOUNDED_BIT (1u << 4)

typedef enum {
    PT_SHAPE_SPHERE = 0,
    PT_SHAPE_TRIANGLE,
    PT_SHAPE_PLANE = PT_SHAPE_KIND_UNBOUNDED_BIT,
} PT_ShapeKind;

static inline bool pt_shape_kind_is_unbounded(PT_ShapeKind kind) {
    return ((unsigned)kind & PT_SHAPE_KIND_UNBOUNDED_BIT) != 0u;
}

typedef struct PT_Sphere {
    PT_Vector3D center;
    double radius;
} PT_Sphere;

PT_Sphere pt_sphere_create(PT_Vector3D center, double radius);

typedef struct PT_Triangle {
    PT_Vector3D v0, e1, e2;
    PT_Vector3D normal;
    PT_Vector2D uv0, duv1, duv2;
    double det_uv;
} PT_Triangle;

PT_Triangle pt_triangle_create(
    PT_Vector3D v0, PT_Vector3D v1, PT_Vector3D v2, PT_Vector2D uv0, PT_Vector2D uv1, PT_Vector2D uv2);

#define PT_PLANE_BOUNDING_BOX_HALF_SIZE 1e4

typedef struct PT_Plane {
    PT_Vector3D point, normal;
    PT_Vector3D u_axis, v_axis;
    double u_scale, v_scale;
} PT_Plane;

PT_Plane pt_plane_create(PT_Vector3D point, PT_Vector3D u_axis, PT_Vector3D v_axis, double u_scale, double v_scale);

#define PT_SHAPE_FLAG_SOLID 1u

typedef struct PT_Shape {
    PT_ShapeKind kind;
    uint32_t flags;
    PT_ObjectId pbr_material_id;
    union PT_ShapeUnion {
        PT_Sphere sphere;
        PT_Triangle triangle;
        PT_Plane plane;
    } as;
} PT_Shape;

PT_Shape pt_shape_sphere_create(PT_Sphere sphere, PT_ObjectId pbr_material_id);
PT_Shape pt_shape_triangle_create(PT_Triangle triangle, PT_ObjectId pbr_material_id);
PT_Shape pt_shape_plane_create(PT_Plane plane, PT_ObjectId pbr_material_id);

bool pt_shape_intersect(const PT_Shape* shape, PT_Ray ray, double t_mn, double t_mx, PT_HitRecord* rec);
bool pt_shape_any_hit(const PT_Shape* shape, PT_Ray ray, double t_mn, double t_mx);
PT_AABB pt_shape_bounding_box(const PT_Shape* shape);

bool pt_sphere_intersect(const PT_Sphere* obj, PT_Ray ray, double t_mn, double t_mx, PT_HitRecord* rec);
bool pt_sphere_any_hit(const PT_Sphere* obj, PT_Ray ray, double t_mn, double t_mx);
PT_AABB pt_sphere_bounding_box(const PT_Sphere* obj);

bool pt_triangle_intersect(const PT_Triangle* obj, PT_Ray ray, double t_mn, double t_mx, PT_HitRecord* rec);
bool pt_triangle_any_hit(const PT_Triangle* obj, PT_Ray ray, double t_mn, double t_mx);
PT_AABB pt_triangle_bounding_box(const PT_Triangle* obj);

bool pt_plane_intersect(const PT_Plane* obj, PT_Ray ray, double t_mn, double t_mx, PT_HitRecord* rec);
bool pt_plane_any_hit(const PT_Plane* obj, PT_Ray ray, double t_mn, double t_mx);
PT_AABB pt_plane_bounding_box(const PT_Plane* obj);

#endif  // PT_SHAPES_H
