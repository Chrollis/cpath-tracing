#ifndef PT_SHAPES_H
#define PT_SHAPES_H

#include <stdbool.h>
#include <stdint.h>
#include "pt_geometry.h"
#include "pt_list.h"
#include "pt_maths.h"

#define PT_SHAPE_KIND_UNBOUNDED_BIT (1u << 4)

typedef enum PT_ShapeKind {
    PT_SHAPE_SPHERE = 0,
    PT_SHAPE_TRIANGLE,
    PT_SHAPE_PLANE = PT_SHAPE_KIND_UNBOUNDED_BIT,
} PT_ShapeKind;

static inline bool pt_shape_kind_is_unbounded(PT_ShapeKind kind) {
    return ((unsigned)kind & PT_SHAPE_KIND_UNBOUNDED_BIT) != 0u;
}

#define PT_SPHERE_TRIANGULATE_STACKS 16
#define PT_SPHERE_TRIANGULATE_SLICES 32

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

// Covers [-SEG_X / 2, SEG_X / 2] x [-SEG_Y / 2, SEG_Y / 2] in plane UV units.
#define PT_PLANE_TRIANGULATE_SEG_X 100
#define PT_PLANE_TRIANGULATE_SEG_Y 100
#define PT_PLANE_BOUNDING_BOX_HALF_SIZE 10000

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
// Replaces the output lists with the triangulated shape.
void pt_shape_triangulate(const PT_Shape* shape, PT_List* vertices, PT_List* triangle_indices);
// Appends to the output lists without clearing existing contents.
void pt_shape_triangulate_append(const PT_Shape* shape, PT_List* vertices, PT_List* triangle_indices);

bool pt_sphere_intersect(const PT_Sphere* obj, PT_Ray ray, double t_mn, double t_mx, PT_HitRecord* rec);
bool pt_sphere_any_hit(const PT_Sphere* obj, PT_Ray ray, double t_mn, double t_mx);
PT_AABB pt_sphere_bounding_box(const PT_Sphere* obj);
void pt_sphere_triangulate_append(const PT_Sphere* obj, PT_List* vertices, PT_List* triangle_indices);

bool pt_triangle_intersect(const PT_Triangle* obj, PT_Ray ray, double t_mn, double t_mx, PT_HitRecord* rec);
bool pt_triangle_any_hit(const PT_Triangle* obj, PT_Ray ray, double t_mn, double t_mx);
PT_AABB pt_triangle_bounding_box(const PT_Triangle* obj);
void pt_triangle_triangulate_append(const PT_Triangle* obj, PT_List* vertices, PT_List* triangle_indices);

bool pt_plane_intersect(const PT_Plane* obj, PT_Ray ray, double t_mn, double t_mx, PT_HitRecord* rec);
bool pt_plane_any_hit(const PT_Plane* obj, PT_Ray ray, double t_mn, double t_mx);
PT_AABB pt_plane_bounding_box(const PT_Plane* obj);
void pt_plane_triangulate_append(const PT_Plane* obj, PT_List* vertices, PT_List* triangle_indices);

#endif  // PT_SHAPES_H
