#include "pt_shapes.h"
#include <assert.h>
#include <math.h>

Triangle triangle_create(Vector3D v0, Vector3D v1, Vector3D v2, Vector2D uv0, Vector2D uv1, Vector2D uv2) {
    Vector3D e1 = vector3d_sub(v1, v0), e2 = vector3d_sub(v2, v0);
    assert(vector3d_dot(e1, e1) > EPS && vector3d_dot(e2, e2) > EPS);

    Vector2D duv1 = vector2d_sub(uv1, uv0), duv2 = vector2d_sub(uv2, uv0);
    assert(vector2d_dot(duv1, duv1) > EPS && vector2d_dot(duv2, duv2) > EPS);

    Vector3D normal = vector3d_unit(vector3d_cross(e1, e2));
    assert(vector3d_dot(normal, normal) > EPS);

    double det_uv = vector2d_cross(duv1, duv2);
    return (Triangle){v0, e1, e2, normal, uv0, duv1, duv2, det_uv};
}

Plane plane_create(Vector3D point, Vector3D u_axis, Vector3D v_axis, double u_scale, double v_scale) {
    assert(fabs(u_scale) > EPS && fabs(v_scale) > EPS);
    u_axis = vector3d_unit(u_axis), v_axis = vector3d_unit(v_axis);
    assert(fabs(vector3d_dot(u_axis, v_axis)) * 0.01 < EPS);
    Vector3D normal = vector3d_unit(vector3d_cross(u_axis, v_axis));
    return (Plane){point, normal, u_axis, v_axis, u_scale, v_scale};
}

static void hit_set_face_normal(HitRecord* rec, Vector3D outward_normal, Ray ray) {
    bool front_face = vector3d_dot(outward_normal, ray.dir) < 0.0;
    rec->normal = front_face ? outward_normal : vector3d_mul(outward_normal, -1.0);

    if (front_face) {
        rec->flags |= HIT_FLAG_FRONT_FACE;
    } else {
        rec->flags &= ~HIT_FLAG_FRONT_FACE;
    }
}

Shape shape_sphere_create(Vector3D center, double radius, uint32_t material_index) {
    assert(radius > EPS);

    Shape shape = {0};
    shape.kind = SHAPE_SPHERE;
    shape.material_index = material_index;
    shape.as.sphere = (Sphere){center, radius};
    shape.bounds = sphere_bounding_box(&shape.as.sphere);
    return shape;
}

Shape shape_triangle_create(Triangle triangle, uint32_t material_index) {
    Shape shape = {0};
    shape.kind = SHAPE_TRIANGLE;
    shape.material_index = material_index;
    shape.as.triangle = triangle;
    shape.bounds = triangle_bounding_box(&shape.as.triangle);
    return shape;
}

Shape shape_plane_create(Plane plane, uint32_t material_index) {
    Shape shape = {0};
    shape.kind = SHAPE_PLANE;
    shape.material_index = material_index;
    shape.as.plane = plane;
    shape.bounds = plane_bounding_box(&shape.as.plane);
    return shape;
}

bool shape_intersect(const Shape* shape, Ray ray, double t_mn, double t_mx, HitRecord* rec) {
    assert(shape != NULL && rec != NULL);
    rec->material_index = shape->material_index;
    switch ((ShapeKind)(shape->kind)) {
        case SHAPE_SPHERE:
            return sphere_intersect(&shape->as.sphere, ray, t_mn, t_mx, rec);
        case SHAPE_TRIANGLE:
            return triangle_intersect(&shape->as.triangle, ray, t_mn, t_mx, rec);
        case SHAPE_PLANE:
            return plane_intersect(&shape->as.plane, ray, t_mn, t_mx, rec);
    }
    return false;
}

bool shape_any_hit(const Shape* shape, Ray ray, double t_mn, double t_mx) {
    assert(shape != NULL);
    switch ((ShapeKind)(shape->kind)) {
        case SHAPE_SPHERE:
            return sphere_any_hit(&shape->as.sphere, ray, t_mn, t_mx);
        case SHAPE_TRIANGLE:
            return triangle_any_hit(&shape->as.triangle, ray, t_mn, t_mx);
        case SHAPE_PLANE:
            return plane_any_hit(&shape->as.plane, ray, t_mn, t_mx);
    }
    return false;
}

AABB shape_bounding_box(Shape* shape) {
    assert(shape != NULL);
    if (shape->flags & SHAPE_FLAG_AABB_DIRTY) {
        switch ((ShapeKind)(shape->kind)) {
            case SHAPE_SPHERE:
                shape->bounds = sphere_bounding_box(&shape->as.sphere);
                break;
            case SHAPE_TRIANGLE:
                shape->bounds = triangle_bounding_box(&shape->as.triangle);
                break;
            case SHAPE_PLANE:
                shape->bounds = plane_bounding_box(&shape->as.plane);
                break;
        }
        shape->flags &= ~SHAPE_FLAG_AABB_DIRTY;
    }
    return shape->bounds;
}

bool sphere_intersect(const Sphere* obj, Ray ray, double t_mn, double t_mx, HitRecord* rec) {
    assert(obj != NULL && rec != NULL);
    Vector3D oc = vector3d_sub(ray.ori, obj->center);
    double a = vector3d_dot(ray.dir, ray.dir);
    double b = 2.0 * vector3d_dot(oc, ray.dir);
    double c = vector3d_dot(oc, oc) - obj->radius * obj->radius;
    double discriminant = b * b - 4.0 * a * c;
    if (discriminant < EPS) return false;

    double sqrt_d = sqrt(discriminant);
    double t = (-b - sqrt_d) / (2.0 * a);
    if (t < t_mn || t > t_mx) {
        t = (-b + sqrt_d) / (2.0 * a);
        if (t < t_mn || t > t_mx) return false;
    }
    rec->t = t;
    rec->point = ray_at(ray, t);
    Vector3D outward_normal = vector3d_div(vector3d_sub(rec->point, obj->center), obj->radius);
    hit_set_face_normal(rec, outward_normal, ray);
    double sin_theta = sqrt(fmax(0.0, 1.0 - rec->normal.y * rec->normal.y));
    if (sin_theta > EPS) {
        rec->tangent = vector3d_unit((Vector3D){rec->normal.z, 0.0, -rec->normal.x});
        rec->bitangent = vector3d_cross(rec->normal, rec->tangent);
    } else {
        rec->tangent = (Vector3D){1.0, 0.0, 0.0};
        rec->bitangent = vector3d_cross(rec->normal, rec->tangent);
    }
    double theta = acos(-rec->normal.y);
    double phi = atan2(-rec->normal.z, rec->normal.x) + PI;
    rec->u = phi / (2 * PI);
    rec->v = theta / PI;
    return true;
}

bool sphere_any_hit(const Sphere* obj, Ray ray, double t_mn, double t_mx) {
    assert(obj != NULL);
    Vector3D oc = vector3d_sub(ray.ori, obj->center);
    double a = vector3d_dot(ray.dir, ray.dir);
    double b = 2.0 * vector3d_dot(oc, ray.dir);
    double c = vector3d_dot(oc, oc) - obj->radius * obj->radius;
    double discriminant = b * b - 4.0 * a * c;
    if (discriminant < 0.0) return false;

    double sqrt_d = sqrt(discriminant);
    double t = (-b - sqrt_d) / (2.0 * a);
    if (t < t_mn || t > t_mx) {
        t = (-b + sqrt_d) / (2.0 * a);
        if (t < t_mn || t > t_mx) return false;
    }
    return true;
}

AABB sphere_bounding_box(const Sphere* obj) {
    assert(obj != NULL);
    Vector3D delta = {obj->radius, obj->radius, obj->radius};
    return (AABB){vector3d_sub(obj->center, delta), vector3d_add(obj->center, delta)};
}

bool triangle_intersect(const Triangle* obj, Ray ray, double t_mn, double t_mx, HitRecord* rec) {
    assert(obj != NULL && rec != NULL);
    Vector3D pvec = vector3d_cross(ray.dir, obj->e2);
    double det = vector3d_dot(pvec, obj->e1);
    if (fabs(det) < EPS) return false;

    double inv_det = 1.0 / det;
    Vector3D tvec = vector3d_sub(ray.ori, obj->v0);
    double bary_u = vector3d_dot(tvec, pvec) * inv_det;
    Vector3D qvec = vector3d_cross(tvec, obj->e1);
    double bary_v = vector3d_dot(ray.dir, qvec) * inv_det;
    if (bary_u < 0.0 || bary_v < 0.0 || bary_u + bary_v > 1.0) return false;
    double t = vector3d_dot(obj->e2, qvec) * inv_det;
    if (t < t_mn || t > t_mx) return false;

    rec->t = t;
    rec->point = ray_at(ray, t);
    hit_set_face_normal(rec, obj->normal, ray);
    rec->u = obj->uv0.x + obj->duv1.x * bary_u + obj->duv2.x * bary_v;
    rec->v = obj->uv0.y + obj->duv1.y * bary_u + obj->duv2.y * bary_v;
    if (fabs(obj->det_uv) < EPS) {
        Vector3D tangent = vector3d_unit(obj->e1);
        tangent = vector3d_sub(tangent, vector3d_mul(rec->normal, vector3d_dot(rec->normal, tangent)));
        rec->tangent = vector3d_unit(tangent);
        rec->bitangent = vector3d_cross(rec->normal, rec->tangent);
        return true;
    }
    Vector3D tangent_raw =
        vector3d_div(vector3d_sub(vector3d_mul(obj->e1, obj->duv2.y), vector3d_mul(obj->e2, obj->duv1.y)), obj->det_uv);
    Vector3D bitangent_raw =
        vector3d_div(vector3d_sub(vector3d_mul(obj->e2, obj->duv1.x), vector3d_mul(obj->e1, obj->duv2.x)), obj->det_uv);
    rec->tangent = vector3d_sub(tangent_raw, vector3d_mul(rec->normal, vector3d_dot(rec->normal, tangent_raw)));
    rec->tangent = vector3d_unit(rec->tangent);
    rec->bitangent = vector3d_cross(rec->normal, rec->tangent);
    if (vector3d_dot(rec->bitangent, bitangent_raw) < 0.0) {
        rec->bitangent = vector3d_mul(rec->bitangent, -1.0);
    }
    return true;
}

bool triangle_any_hit(const Triangle* obj, Ray ray, double t_mn, double t_mx) {
    assert(obj != NULL);
    Vector3D pvec = vector3d_cross(ray.dir, obj->e2);
    double det = vector3d_dot(pvec, obj->e1);
    if (fabs(det) < EPS) return false;

    double inv_det = 1.0 / det;
    Vector3D tvec = vector3d_sub(ray.ori, obj->v0);
    double bary_u = vector3d_dot(tvec, pvec) * inv_det;
    Vector3D qvec = vector3d_cross(tvec, obj->e1);
    double bary_v = vector3d_dot(ray.dir, qvec) * inv_det;
    if (bary_u < 0.0 || bary_v < 0.0 || bary_u + bary_v > 1.0) return false;
    double t = vector3d_dot(obj->e2, qvec) * inv_det;
    if (t < t_mn || t > t_mx) return false;

    return true;
}

AABB triangle_bounding_box(const Triangle* obj) {
    Vector3D mn = {
        fmin(obj->v0.x, fmin(obj->v0.x + obj->e1.x, obj->v0.x + obj->e2.x)),
        fmin(obj->v0.y, fmin(obj->v0.y + obj->e1.y, obj->v0.y + obj->e2.y)),
        fmin(obj->v0.z, fmin(obj->v0.z + obj->e1.z, obj->v0.z + obj->e2.z))};
    Vector3D mx = {
        fmax(obj->v0.x, fmax(obj->v0.x + obj->e1.x, obj->v0.x + obj->e2.x)),
        fmax(obj->v0.y, fmax(obj->v0.y + obj->e1.y, obj->v0.y + obj->e2.y)),
        fmax(obj->v0.z, fmax(obj->v0.z + obj->e1.z, obj->v0.z + obj->e2.z))};
    return (AABB){mn, mx};
}

bool plane_intersect(const Plane* obj, Ray ray, double t_mn, double t_mx, HitRecord* rec) {
    assert(obj != NULL && rec != NULL);
    double denom = vector3d_dot(ray.dir, obj->normal);
    if (fabs(denom) < EPS) return false;
    double t = vector3d_dot(vector3d_sub(obj->point, ray.ori), obj->normal) / denom;
    if (t < t_mn || t > t_mx) return false;

    rec->t = t;
    rec->point = ray_at(ray, t);
    hit_set_face_normal(rec, obj->normal, ray);
    Vector3D d = vector3d_sub(rec->point, obj->point);
    rec->u = vector3d_dot(d, obj->u_axis) / obj->u_scale;
    rec->v = vector3d_dot(d, obj->v_axis) / obj->v_scale;
    rec->tangent = vector3d_unit(obj->u_axis);
    rec->bitangent = vector3d_cross(rec->normal, rec->tangent);
    return true;
}

bool plane_any_hit(const Plane* obj, Ray ray, double t_mn, double t_mx) {
    assert(obj != NULL);
    double denom = vector3d_dot(ray.dir, obj->normal);
    if (fabs(denom) < EPS) return false;
    double t = vector3d_dot(vector3d_sub(obj->point, ray.ori), obj->normal) / denom;
    if (t < t_mn || t > t_mx) return false;
    return true;
}

AABB plane_bounding_box(const Plane* obj) {
    assert(obj != NULL);
    Vector3D delta = {PLANE_BOUNDING_BOX_HALF_SIZE, PLANE_BOUNDING_BOX_HALF_SIZE, PLANE_BOUNDING_BOX_HALF_SIZE};
    return (AABB){vector3d_sub(obj->point, delta), vector3d_add(obj->point, delta)};
}
