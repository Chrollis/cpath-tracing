#ifndef PT_SHAPES_H
#define PT_SHAPES_H

#include <stdint.h>
#include "pt_geometry.h"
#include "pt_maths.h"

typedef enum {
    SHAPE_SPHERE = 0,
    SHAPE_TRIANGLE = 1,
    SHAPE_PLANE = 2,
} ShapeKind;

typedef struct {
    Vector3D center;
    double radius;
} Sphere;

typedef struct {
    Vector3D v0, e1, e2;
    Vector3D normal;
    Vector2D uv0, duv1, duv2;
    double det_uv;
} Triangle;

Triangle triangle_create(Vector3D v0, Vector3D v1, Vector3D v2, Vector2D uv0, Vector2D uv1, Vector2D uv2);

#define PLANE_BOUNDING_BOX_HALF_SIZE 1e4

typedef struct {
    Vector3D point, normal;
    Vector3D u_axis, v_axis;
    double u_scale, v_scale;
} Plane;

Plane plane_create(Vector3D point, Vector3D u_axis, Vector3D v_axis, double u_scale, double v_scale);

#define SHAPE_FLAG_AABB_DIRTY 0x00000001u

typedef struct {
    ShapeKind kind;
    uint32_t flags;
    uint32_t material_index;
    AABB bounds;
    union {
        Sphere sphere;
        Triangle triangle;
        Plane plane;
    } as;
} Shape;

Shape shape_sphere_create(Vector3D center, double radius, uint32_t material_index);
Shape shape_triangle_create(Triangle triangle, uint32_t material_index);
Shape shape_plane_create(Plane plane, uint32_t material_index);

bool shape_intersect(const Shape* shape, Ray ray, double t_mn, double t_mx, HitRecord* rec);
bool shape_any_hit(const Shape* shape, Ray ray, double t_mn, double t_mx);
AABB shape_bounding_box(Shape* shape);

bool sphere_intersect(const Sphere* obj, Ray ray, double t_mn, double t_mx, HitRecord* rec);
bool sphere_any_hit(const Sphere* obj, Ray ray, double t_mn, double t_mx);
AABB sphere_bounding_box(const Sphere* obj);

bool triangle_intersect(const Triangle* obj, Ray ray, double t_mn, double t_mx, HitRecord* rec);
bool triangle_any_hit(const Triangle* obj, Ray ray, double t_mn, double t_mx);
AABB triangle_bounding_box(const Triangle* obj);

bool plane_intersect(const Plane* obj, Ray ray, double t_mn, double t_mx, HitRecord* rec);
bool plane_any_hit(const Plane* obj, Ray ray, double t_mn, double t_mx);
AABB plane_bounding_box(const Plane* obj);

#endif  // PT_SHAPES_H
