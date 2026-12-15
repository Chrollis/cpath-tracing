#include "pt_shapes.h"
#include <assert.h>
#include <math.h>

PT_Sphere pt_sphere_create(PT_Vector3D center, double radius) {
    assert(radius > PT_EPS);
    return (PT_Sphere){center, radius};
}

PT_Triangle pt_triangle_create(
    PT_Vector3D v0, PT_Vector3D v1, PT_Vector3D v2, PT_Vector2D uv0, PT_Vector2D uv1, PT_Vector2D uv2) {
    PT_Vector3D e1 = pt_vector3d_sub(v1, v0), e2 = pt_vector3d_sub(v2, v0);
    assert(pt_vector3d_dot(e1, e1) > PT_EPS && pt_vector3d_dot(e2, e2) > PT_EPS);

    PT_Vector2D duv1 = pt_vector2d_sub(uv1, uv0), duv2 = pt_vector2d_sub(uv2, uv0);
    assert(pt_vector2d_dot(duv1, duv1) > PT_EPS && pt_vector2d_dot(duv2, duv2) > PT_EPS);

    PT_Vector3D normal = pt_vector3d_unit(pt_vector3d_cross(e1, e2));
    assert(pt_vector3d_dot(normal, normal) > PT_EPS);

    double det_uv = pt_vector2d_cross(duv1, duv2);
    return (PT_Triangle){v0, e1, e2, normal, uv0, duv1, duv2, det_uv};
}

PT_Plane pt_plane_create(PT_Vector3D point, PT_Vector3D u_axis, PT_Vector3D v_axis, double u_scale, double v_scale) {
    assert(fabs(u_scale) > PT_EPS && fabs(v_scale) > PT_EPS);
    u_axis = pt_vector3d_unit(u_axis), v_axis = pt_vector3d_unit(v_axis);
    assert(fabs(pt_vector3d_dot(u_axis, v_axis)) * 0.01 < PT_EPS);
    PT_Vector3D normal = pt_vector3d_unit(pt_vector3d_cross(u_axis, v_axis));
    return (PT_Plane){point, normal, u_axis, v_axis, u_scale, v_scale};
}

static void hit_set_face_normal(PT_HitRecord* rec, PT_Vector3D outward_normal, PT_Ray ray) {
    bool front_face = pt_vector3d_dot(outward_normal, ray.dir) < 0.0;
    rec->normal = front_face ? outward_normal : pt_vector3d_mul(outward_normal, -1.0);

    if (front_face) {
        rec->flags |= PT_HIT_FLAG_FRONT_FACE;
    } else {
        rec->flags &= ~PT_HIT_FLAG_FRONT_FACE;
    }
}

PT_Shape pt_shape_sphere_create(PT_Sphere sphere, uint32_t material_index) {
    PT_Shape shape = {0};
    shape.kind = PT_SHAPE_SPHERE;
    shape.material_index = material_index;
    shape.as.sphere = sphere;
    shape.bounds = pt_sphere_bounding_box(&shape.as.sphere);
    return shape;
}

PT_Shape pt_shape_triangle_create(PT_Triangle triangle, uint32_t material_index) {
    PT_Shape shape = {0};
    shape.kind = PT_SHAPE_TRIANGLE;
    shape.material_index = material_index;
    shape.as.triangle = triangle;
    shape.bounds = pt_triangle_bounding_box(&shape.as.triangle);
    return shape;
}

PT_Shape pt_shape_plane_create(PT_Plane plane, uint32_t material_index) {
    PT_Shape shape = {0};
    shape.kind = PT_SHAPE_PLANE;
    shape.material_index = material_index;
    shape.as.plane = plane;
    shape.bounds = pt_plane_bounding_box(&shape.as.plane);
    return shape;
}

bool pt_shape_intersect(const PT_Shape* shape, PT_Ray ray, double t_mn, double t_mx, PT_HitRecord* rec) {
    assert(shape != NULL && rec != NULL);
    rec->material_index = shape->material_index;
    if (shape->flags & PT_SHAPE_FLAG_SOLID) {
        rec->flags |= PT_HIT_FLAG_SOLID;
    } else {
        rec->flags &= ~PT_HIT_FLAG_SOLID;
    }
    switch ((PT_ShapeKind)(shape->kind)) {
        case PT_SHAPE_SPHERE:
            return pt_sphere_intersect(&shape->as.sphere, ray, t_mn, t_mx, rec);
        case PT_SHAPE_TRIANGLE:
            return pt_triangle_intersect(&shape->as.triangle, ray, t_mn, t_mx, rec);
        case PT_SHAPE_PLANE:
            return pt_plane_intersect(&shape->as.plane, ray, t_mn, t_mx, rec);
        default:
            assert(false);
    }
    return false;
}

bool pt_shape_any_hit(const PT_Shape* shape, PT_Ray ray, double t_mn, double t_mx) {
    assert(shape != NULL);
    switch ((PT_ShapeKind)(shape->kind)) {
        case PT_SHAPE_SPHERE:
            return pt_sphere_any_hit(&shape->as.sphere, ray, t_mn, t_mx);
        case PT_SHAPE_TRIANGLE:
            return pt_triangle_any_hit(&shape->as.triangle, ray, t_mn, t_mx);
        case PT_SHAPE_PLANE:
            return pt_plane_any_hit(&shape->as.plane, ray, t_mn, t_mx);
        default:
            assert(false);
    }
    return false;
}

PT_AABB pt_shape_bounding_box(PT_Shape* shape) {
    assert(shape != NULL);
    if (shape->flags & PT_SHAPE_FLAG_AABB_DIRTY) {
        switch ((PT_ShapeKind)(shape->kind)) {
            case PT_SHAPE_SPHERE:
                shape->bounds = pt_sphere_bounding_box(&shape->as.sphere);
                break;
            case PT_SHAPE_TRIANGLE:
                shape->bounds = pt_triangle_bounding_box(&shape->as.triangle);
                break;
            case PT_SHAPE_PLANE:
                shape->bounds = pt_plane_bounding_box(&shape->as.plane);
                break;
            default:
                assert(false);
        }
        shape->flags &= ~PT_SHAPE_FLAG_AABB_DIRTY;
    }
    return shape->bounds;
}

bool pt_sphere_intersect(const PT_Sphere* obj, PT_Ray ray, double t_mn, double t_mx, PT_HitRecord* rec) {
    assert(obj != NULL && rec != NULL);
    PT_Vector3D oc = pt_vector3d_sub(ray.ori, obj->center);
    double a = pt_vector3d_dot(ray.dir, ray.dir);
    double b = 2.0 * pt_vector3d_dot(oc, ray.dir);
    double c = pt_vector3d_dot(oc, oc) - obj->radius * obj->radius;
    double discriminant = b * b - 4.0 * a * c;
    if (discriminant < PT_EPS) return false;

    double sqrt_d = sqrt(discriminant);
    double t = (-b - sqrt_d) / (2.0 * a);
    if (t < t_mn || t > t_mx) {
        t = (-b + sqrt_d) / (2.0 * a);
        if (t < t_mn || t > t_mx) return false;
    }
    rec->t = t;
    rec->point = pt_ray_at(ray, t);
    PT_Vector3D outward_normal = pt_vector3d_div(pt_vector3d_sub(rec->point, obj->center), obj->radius);
    hit_set_face_normal(rec, outward_normal, ray);
    double sin_theta = sqrt(fmax(0.0, 1.0 - rec->normal.y * rec->normal.y));
    if (sin_theta > PT_EPS) {
        rec->tangent = pt_vector3d_unit((PT_Vector3D){rec->normal.z, 0.0, -rec->normal.x});
        rec->bitangent = pt_vector3d_cross(rec->normal, rec->tangent);
    } else {
        rec->tangent = (PT_Vector3D){1.0, 0.0, 0.0};
        rec->bitangent = pt_vector3d_cross(rec->normal, rec->tangent);
    }
    double theta = acos(-rec->normal.y);
    double phi = atan2(-rec->normal.z, rec->normal.x) + PT_PI;
    rec->u = phi / (2 * PT_PI);
    rec->v = theta / PT_PI;
    return true;
}

bool pt_sphere_any_hit(const PT_Sphere* obj, PT_Ray ray, double t_mn, double t_mx) {
    assert(obj != NULL);
    PT_Vector3D oc = pt_vector3d_sub(ray.ori, obj->center);
    double a = pt_vector3d_dot(ray.dir, ray.dir);
    double b = 2.0 * pt_vector3d_dot(oc, ray.dir);
    double c = pt_vector3d_dot(oc, oc) - obj->radius * obj->radius;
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

PT_AABB pt_sphere_bounding_box(const PT_Sphere* obj) {
    assert(obj != NULL);
    PT_Vector3D delta = {obj->radius, obj->radius, obj->radius};
    return (PT_AABB){pt_vector3d_sub(obj->center, delta), pt_vector3d_add(obj->center, delta)};
}

bool pt_triangle_intersect(const PT_Triangle* obj, PT_Ray ray, double t_mn, double t_mx, PT_HitRecord* rec) {
    assert(obj != NULL && rec != NULL);
    PT_Vector3D pvec = pt_vector3d_cross(ray.dir, obj->e2);
    double det = pt_vector3d_dot(pvec, obj->e1);
    if (fabs(det) < PT_EPS) return false;

    double inv_det = 1.0 / det;
    PT_Vector3D tvec = pt_vector3d_sub(ray.ori, obj->v0);
    double bary_u = pt_vector3d_dot(tvec, pvec) * inv_det;
    PT_Vector3D qvec = pt_vector3d_cross(tvec, obj->e1);
    double bary_v = pt_vector3d_dot(ray.dir, qvec) * inv_det;
    if (bary_u < 0.0 || bary_v < 0.0 || bary_u + bary_v > 1.0) return false;
    double t = pt_vector3d_dot(obj->e2, qvec) * inv_det;
    if (t < t_mn || t > t_mx) return false;

    rec->t = t;
    rec->point = pt_ray_at(ray, t);
    hit_set_face_normal(rec, obj->normal, ray);
    rec->u = obj->uv0.x + obj->duv1.x * bary_u + obj->duv2.x * bary_v;
    rec->v = obj->uv0.y + obj->duv1.y * bary_u + obj->duv2.y * bary_v;
    if (fabs(obj->det_uv) < PT_EPS) {
        PT_Vector3D tangent = pt_vector3d_unit(obj->e1);
        tangent = pt_vector3d_sub(tangent, pt_vector3d_mul(rec->normal, pt_vector3d_dot(rec->normal, tangent)));
        rec->tangent = pt_vector3d_unit(tangent);
        rec->bitangent = pt_vector3d_cross(rec->normal, rec->tangent);
        return true;
    }
    PT_Vector3D tangent_raw = pt_vector3d_div(
        pt_vector3d_sub(pt_vector3d_mul(obj->e1, obj->duv2.y), pt_vector3d_mul(obj->e2, obj->duv1.y)), obj->det_uv);
    PT_Vector3D bitangent_raw = pt_vector3d_div(
        pt_vector3d_sub(pt_vector3d_mul(obj->e2, obj->duv1.x), pt_vector3d_mul(obj->e1, obj->duv2.x)), obj->det_uv);
    rec->tangent =
        pt_vector3d_sub(tangent_raw, pt_vector3d_mul(rec->normal, pt_vector3d_dot(rec->normal, tangent_raw)));
    rec->tangent = pt_vector3d_unit(rec->tangent);
    rec->bitangent = pt_vector3d_cross(rec->normal, rec->tangent);
    if (pt_vector3d_dot(rec->bitangent, bitangent_raw) < 0.0) {
        rec->bitangent = pt_vector3d_mul(rec->bitangent, -1.0);
    }
    return true;
}

bool pt_triangle_any_hit(const PT_Triangle* obj, PT_Ray ray, double t_mn, double t_mx) {
    assert(obj != NULL);
    PT_Vector3D pvec = pt_vector3d_cross(ray.dir, obj->e2);
    double det = pt_vector3d_dot(pvec, obj->e1);
    if (fabs(det) < PT_EPS) return false;

    double inv_det = 1.0 / det;
    PT_Vector3D tvec = pt_vector3d_sub(ray.ori, obj->v0);
    double bary_u = pt_vector3d_dot(tvec, pvec) * inv_det;
    PT_Vector3D qvec = pt_vector3d_cross(tvec, obj->e1);
    double bary_v = pt_vector3d_dot(ray.dir, qvec) * inv_det;
    if (bary_u < 0.0 || bary_v < 0.0 || bary_u + bary_v > 1.0) return false;
    double t = pt_vector3d_dot(obj->e2, qvec) * inv_det;
    if (t < t_mn || t > t_mx) return false;

    return true;
}

PT_AABB pt_triangle_bounding_box(const PT_Triangle* obj) {
    PT_Vector3D mn = {
        fmin(obj->v0.x, fmin(obj->v0.x + obj->e1.x, obj->v0.x + obj->e2.x)),
        fmin(obj->v0.y, fmin(obj->v0.y + obj->e1.y, obj->v0.y + obj->e2.y)),
        fmin(obj->v0.z, fmin(obj->v0.z + obj->e1.z, obj->v0.z + obj->e2.z))};
    PT_Vector3D mx = {
        fmax(obj->v0.x, fmax(obj->v0.x + obj->e1.x, obj->v0.x + obj->e2.x)),
        fmax(obj->v0.y, fmax(obj->v0.y + obj->e1.y, obj->v0.y + obj->e2.y)),
        fmax(obj->v0.z, fmax(obj->v0.z + obj->e1.z, obj->v0.z + obj->e2.z))};
    return (PT_AABB){mn, mx};
}

bool pt_plane_intersect(const PT_Plane* obj, PT_Ray ray, double t_mn, double t_mx, PT_HitRecord* rec) {
    assert(obj != NULL && rec != NULL);
    double denom = pt_vector3d_dot(ray.dir, obj->normal);
    if (fabs(denom) < PT_EPS) return false;
    double t = pt_vector3d_dot(pt_vector3d_sub(obj->point, ray.ori), obj->normal) / denom;
    if (t < t_mn || t > t_mx) return false;

    rec->t = t;
    rec->point = pt_ray_at(ray, t);
    hit_set_face_normal(rec, obj->normal, ray);
    PT_Vector3D d = pt_vector3d_sub(rec->point, obj->point);
    rec->u = pt_vector3d_dot(d, obj->u_axis) / obj->u_scale;
    rec->v = pt_vector3d_dot(d, obj->v_axis) / obj->v_scale;
    rec->tangent = pt_vector3d_unit(obj->u_axis);
    rec->bitangent = pt_vector3d_cross(rec->normal, rec->tangent);
    return true;
}

bool pt_plane_any_hit(const PT_Plane* obj, PT_Ray ray, double t_mn, double t_mx) {
    assert(obj != NULL);
    double denom = pt_vector3d_dot(ray.dir, obj->normal);
    if (fabs(denom) < PT_EPS) return false;
    double t = pt_vector3d_dot(pt_vector3d_sub(obj->point, ray.ori), obj->normal) / denom;
    if (t < t_mn || t > t_mx) return false;
    return true;
}

PT_AABB pt_plane_bounding_box(const PT_Plane* obj) {
    assert(obj != NULL);
    PT_Vector3D delta = {
        PT_PLANE_BOUNDING_BOX_HALF_SIZE, PT_PLANE_BOUNDING_BOX_HALF_SIZE, PT_PLANE_BOUNDING_BOX_HALF_SIZE};
    return (PT_AABB){pt_vector3d_sub(obj->point, delta), pt_vector3d_add(obj->point, delta)};
}
