#include "pt_shapes.h"
#include "pt_assert.h"
#include <math.h>

PT_Sphere pt_sphere_create(PT_Vector3D center, double radius) {
    PT_ASSERT(radius > PT_EPS);
    return (PT_Sphere){center, radius};
}

PT_Triangle pt_triangle_create(
    PT_Vector3D v0, PT_Vector3D v1, PT_Vector3D v2, PT_Vector2D uv0, PT_Vector2D uv1, PT_Vector2D uv2) {
    PT_Vector3D e1 = pt_vector3d_sub(v1, v0), e2 = pt_vector3d_sub(v2, v0);
    PT_ASSERT(pt_vector3d_dot(e1, e1) > PT_EPS && pt_vector3d_dot(e2, e2) > PT_EPS);

    PT_Vector2D duv1 = pt_vector2d_sub(uv1, uv0), duv2 = pt_vector2d_sub(uv2, uv0);
    PT_ASSERT(pt_vector2d_dot(duv1, duv1) > PT_EPS && pt_vector2d_dot(duv2, duv2) > PT_EPS);

    PT_Vector3D normal = pt_vector3d_unit(pt_vector3d_cross(e1, e2));
    PT_ASSERT(pt_vector3d_dot(normal, normal) > PT_EPS);

    double det_uv = pt_vector2d_cross(duv1, duv2);
    return (PT_Triangle){v0, e1, e2, normal, uv0, duv1, duv2, det_uv};
}

PT_Plane pt_plane_create(PT_Vector3D point, PT_Vector3D u_axis, PT_Vector3D v_axis, double u_scale, double v_scale) {
    PT_ASSERT(fabs(u_scale) > PT_EPS && fabs(v_scale) > PT_EPS);
    u_axis = pt_vector3d_unit(u_axis), v_axis = pt_vector3d_unit(v_axis);
    PT_ASSERT(fabs(pt_vector3d_dot(u_axis, v_axis)) * 0.01 < PT_EPS);
    PT_Vector3D normal = pt_vector3d_unit(pt_vector3d_cross(u_axis, v_axis));
    return (PT_Plane){point, normal, u_axis, v_axis, u_scale, v_scale};
}

static void hit_set_face_normal(PT_HitRecord* rec, PT_Vector3D outward_normal, PT_Ray ray) {
    outward_normal = pt_vector3d_unit(outward_normal);
    bool front_face = pt_vector3d_dot(outward_normal, ray.dir) < 0.0;
    rec->geometric_normal = outward_normal;
    rec->tbn.normal = front_face ? outward_normal : pt_vector3d_mul(outward_normal, -1.0);

    if (front_face) {
        rec->flags |= PT_HIT_FLAG_FRONT_FACE;
    } else {
        rec->flags &= ~PT_HIT_FLAG_FRONT_FACE;
    }
}

static void pt_uv_frame_build(
    PT_Vector3D outward_normal,
    PT_Vector3D tangent_raw,
    PT_Vector3D bitangent_raw,
    PT_Vector3D* tangent,
    PT_Vector3D* bitangent) {
    PT_ASSERT(tangent != NULL && bitangent != NULL);
    outward_normal = pt_vector3d_unit(outward_normal);

    PT_Vector3D t = pt_vector3d_sub(
        tangent_raw, pt_vector3d_mul(outward_normal, pt_vector3d_dot(outward_normal, tangent_raw)));
    double t_len = pt_vector3d_norm(t);
    if (t_len > PT_EPS) {
        t = pt_vector3d_div(t, t_len);
    } else {
        PT_Vector3D axis =
            fabs(outward_normal.y) < 0.9 ? (PT_Vector3D){0.0, 1.0, 0.0} : (PT_Vector3D){1.0, 0.0, 0.0};
        t = pt_vector3d_unit(pt_vector3d_cross(outward_normal, axis));
    }

    double handedness =
        pt_vector3d_dot(pt_vector3d_cross(outward_normal, t), bitangent_raw) < 0.0 ? -1.0 : 1.0;
    *tangent = t;
    *bitangent = pt_vector3d_mul(pt_vector3d_cross(outward_normal, t), handedness);
}

static void pt_sphere_surface_from_uv(
    double u, double v, PT_Vector3D* outward_normal, PT_Vector3D* tangent, PT_Vector3D* bitangent) {
    PT_ASSERT(outward_normal != NULL && tangent != NULL && bitangent != NULL);
    double wrapped_u = u - floor(u);
    double theta = PT_PI * v;
    double phi = 2.0 * PT_PI * wrapped_u;
    double sin_theta = sin(theta), cos_theta = cos(theta);
    double sin_phi = sin(phi), cos_phi = cos(phi);

    PT_Vector3D n = pt_vector3d_unit(
        (PT_Vector3D){-sin_theta * cos_phi, -cos_theta, sin_theta * sin_phi});
    PT_Vector3D t = (PT_Vector3D){sin_phi, 0.0, cos_phi};
    *outward_normal = n;
    *tangent = t;
    *bitangent = pt_vector3d_cross(n, t);
}

static void pt_sphere_uv_from_outward(PT_Vector3D outward_normal, double* u, double* v) {
    PT_ASSERT(u != NULL && v != NULL);
    outward_normal = pt_vector3d_unit(outward_normal);
    double theta = acos(pt_clamp(-outward_normal.y, -1.0, 1.0));
    *v = theta / PT_PI;

    if (hypot(outward_normal.x, outward_normal.z) <= PT_EPS) {
        *u = 0.5;
        return;
    }

    double phi = atan2(outward_normal.z, -outward_normal.x);
    if (phi < 0.0) phi += 2.0 * PT_PI;
    *u = phi / (2.0 * PT_PI);
    if (*u >= 1.0) *u = 0.0;
}

static void pt_sphere_tangent_basis(
    PT_Vector3D outward_normal, double u, PT_Vector3D* tangent, PT_Vector3D* bitangent) {
    PT_ASSERT(tangent != NULL && bitangent != NULL);
    double wrapped_u = u - floor(u);
    double phi = 2.0 * PT_PI * wrapped_u;
    PT_Vector3D t = (PT_Vector3D){sin(phi), 0.0, cos(phi)};
    *tangent = t;
    *bitangent = pt_vector3d_cross(outward_normal, t);
}

static void pt_triangle_frame(const PT_Triangle* obj, PT_Vector3D* tangent, PT_Vector3D* bitangent) {
    PT_ASSERT(obj != NULL && tangent != NULL && bitangent != NULL);
    PT_Vector3D tangent_raw, bitangent_raw;
    if (fabs(obj->det_uv) < PT_EPS) {
        tangent_raw = obj->e1;
        bitangent_raw = pt_vector3d_cross(obj->normal, tangent_raw);
    } else {
        tangent_raw = pt_vector3d_div(
            pt_vector3d_sub(pt_vector3d_mul(obj->e1, obj->duv2.y), pt_vector3d_mul(obj->e2, obj->duv1.y)),
            obj->det_uv);
        bitangent_raw = pt_vector3d_div(
            pt_vector3d_sub(pt_vector3d_mul(obj->e2, obj->duv1.x), pt_vector3d_mul(obj->e1, obj->duv2.x)),
            obj->det_uv);
    }
    pt_uv_frame_build(obj->normal, tangent_raw, bitangent_raw, tangent, bitangent);
}

static void pt_plane_frame(const PT_Plane* obj, PT_Vector3D* tangent, PT_Vector3D* bitangent) {
    PT_ASSERT(obj != NULL && tangent != NULL && bitangent != NULL);
    double u_sign = obj->u_scale < 0.0 ? -1.0 : 1.0;
    double v_sign = obj->v_scale < 0.0 ? -1.0 : 1.0;
    PT_Vector3D u_axis = pt_vector3d_unit(obj->u_axis);
    PT_Vector3D v_axis = pt_vector3d_unit(obj->v_axis);
    pt_uv_frame_build(
        obj->normal,
        pt_vector3d_mul(u_axis, u_sign),
        pt_vector3d_mul(v_axis, v_sign),
        tangent,
        bitangent);
}

static PT_Vector3D pt_plane_position_from_uv(const PT_Plane* obj, double u, double v) {
    PT_ASSERT(obj != NULL);
    return pt_vector3d_add(
        obj->point,
        pt_vector3d_add(
            pt_vector3d_mul(pt_vector3d_unit(obj->u_axis), u * obj->u_scale),
            pt_vector3d_mul(pt_vector3d_unit(obj->v_axis), v * obj->v_scale)));
}

static void pt_triangulate_assert_lists(const PT_List* vertices, const PT_List* triangle_indices) {
    PT_ASSERT(vertices != NULL && triangle_indices != NULL);
    PT_ASSERT(vertices->elem_size == (int)sizeof(PT_Vertex));
    PT_ASSERT(triangle_indices->elem_size == (int)sizeof(int));
}

static void pt_triangulate_push_triangle(PT_List* triangle_indices, int a, int b, int c) {
    pt_list_push_back(triangle_indices, &a);
    pt_list_push_back(triangle_indices, &b);
    pt_list_push_back(triangle_indices, &c);
}

PT_Shape pt_shape_sphere_create(PT_Sphere sphere, PT_ObjectId pbr_material_id) {
    PT_Shape shape = {0};
    shape.kind = PT_SHAPE_SPHERE;
    shape.pbr_material_id = pbr_material_id;
    shape.as.sphere = sphere;
    return shape;
}

PT_Shape pt_shape_triangle_create(PT_Triangle triangle, PT_ObjectId pbr_material_id) {
    PT_Shape shape = {0};
    shape.kind = PT_SHAPE_TRIANGLE;
    shape.pbr_material_id = pbr_material_id;
    shape.as.triangle = triangle;
    return shape;
}

PT_Shape pt_shape_plane_create(PT_Plane plane, PT_ObjectId pbr_material_id) {
    PT_Shape shape = {0};
    shape.kind = PT_SHAPE_PLANE;
    shape.pbr_material_id = pbr_material_id;
    shape.as.plane = plane;
    return shape;
}

bool pt_shape_intersect(const PT_Shape* shape, PT_Ray ray, double t_mn, double t_mx, PT_HitRecord* rec) {
    PT_ASSERT(shape != NULL && rec != NULL);
    rec->pbr_material_id = shape->pbr_material_id;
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
            PT_ASSERT(false);
    }
    return false;
}

bool pt_shape_any_hit(const PT_Shape* shape, PT_Ray ray, double t_mn, double t_mx) {
    PT_ASSERT(shape != NULL);
    switch ((PT_ShapeKind)(shape->kind)) {
        case PT_SHAPE_SPHERE:
            return pt_sphere_any_hit(&shape->as.sphere, ray, t_mn, t_mx);
        case PT_SHAPE_TRIANGLE:
            return pt_triangle_any_hit(&shape->as.triangle, ray, t_mn, t_mx);
        case PT_SHAPE_PLANE:
            return pt_plane_any_hit(&shape->as.plane, ray, t_mn, t_mx);
        default:
            PT_ASSERT(false);
    }
    return false;
}

PT_AABB pt_shape_bounding_box(const PT_Shape* shape) {
    PT_ASSERT(shape != NULL);
    switch ((PT_ShapeKind)(shape->kind)) {
        case PT_SHAPE_SPHERE:
            return pt_sphere_bounding_box(&shape->as.sphere);
        case PT_SHAPE_TRIANGLE:
            return pt_triangle_bounding_box(&shape->as.triangle);
        case PT_SHAPE_PLANE:
            return pt_plane_bounding_box(&shape->as.plane);
        default:
            PT_ASSERT(false);
    }
    return (PT_AABB){0};
}

void pt_shape_triangulate(const PT_Shape* shape, PT_List* vertices, PT_List* triangle_indices) {
    PT_ASSERT(shape != NULL && vertices != NULL && triangle_indices != NULL);
    pt_triangulate_assert_lists(vertices, triangle_indices);
    pt_list_clear(vertices);
    pt_list_clear(triangle_indices);
    pt_shape_triangulate_append(shape, vertices, triangle_indices);
}

void pt_shape_triangulate_append(const PT_Shape* shape, PT_List* vertices, PT_List* triangle_indices) {
    PT_ASSERT(shape != NULL && vertices != NULL && triangle_indices != NULL);
    pt_triangulate_assert_lists(vertices, triangle_indices);
    switch ((PT_ShapeKind)(shape->kind)) {
        case PT_SHAPE_SPHERE:
            pt_sphere_triangulate_append(&shape->as.sphere, vertices, triangle_indices);
            break;
        case PT_SHAPE_TRIANGLE:
            pt_triangle_triangulate_append(&shape->as.triangle, vertices, triangle_indices);
            break;
        case PT_SHAPE_PLANE:
            pt_plane_triangulate_append(&shape->as.plane, vertices, triangle_indices);
            break;
        default:
            PT_ASSERT(false);
    }
}

bool pt_sphere_intersect(const PT_Sphere* obj, PT_Ray ray, double t_mn, double t_mx, PT_HitRecord* rec) {
    PT_ASSERT(obj != NULL && rec != NULL);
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
    PT_Vector3D outward_normal = pt_vector3d_unit(pt_vector3d_sub(rec->point, obj->center));
    hit_set_face_normal(rec, outward_normal, ray);
    pt_sphere_uv_from_outward(rec->geometric_normal, &rec->u, &rec->v);
    pt_sphere_tangent_basis(rec->geometric_normal, rec->u, &rec->tbn.tangent, &rec->tbn.bitangent);
    return true;
}

bool pt_sphere_any_hit(const PT_Sphere* obj, PT_Ray ray, double t_mn, double t_mx) {
    PT_ASSERT(obj != NULL);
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
    PT_ASSERT(obj != NULL);
    PT_Vector3D delta = {obj->radius, obj->radius, obj->radius};
    return (PT_AABB){pt_vector3d_sub(obj->center, delta), pt_vector3d_add(obj->center, delta)};
}

void pt_sphere_triangulate_append(const PT_Sphere* obj, PT_List* vertices, PT_List* triangle_indices) {
    PT_ASSERT(obj != NULL && vertices != NULL && triangle_indices != NULL);
    PT_ASSERT(PT_SPHERE_TRIANGULATE_STACKS >= 2 && PT_SPHERE_TRIANGULATE_SLICES >= 3);
    pt_triangulate_assert_lists(vertices, triangle_indices);

    int base_vertex = vertices->size;
    int row_count = PT_SPHERE_TRIANGULATE_STACKS + 1;
    int col_count = PT_SPHERE_TRIANGULATE_SLICES + 1;
    int vertex_count = row_count * col_count;
    pt_list_reserve(vertices, base_vertex + vertex_count);

    for (int row = 0; row < row_count; ++row) {
        double v = (double)row / PT_SPHERE_TRIANGULATE_STACKS;
        for (int col = 0; col < col_count; ++col) {
            double u = (double)col / PT_SPHERE_TRIANGULATE_SLICES;
            PT_Vector3D normal, tangent, bitangent;
            pt_sphere_surface_from_uv(u, v, &normal, &tangent, &bitangent);
            PT_Vertex vertex = {
                .pos = pt_vector3d_add(obj->center, pt_vector3d_mul(normal, obj->radius)),
                .tbn = {.normal = normal, .tangent = tangent, .bitangent = bitangent},
                .uv = {u, v},
            };
            pt_list_push_back(vertices, &vertex);
        }
    }

    int triangle_count =
        2 * PT_SPHERE_TRIANGULATE_STACKS * PT_SPHERE_TRIANGULATE_SLICES -
        2 * PT_SPHERE_TRIANGULATE_SLICES;
    pt_list_reserve(triangle_indices, triangle_indices->size + 3 * triangle_count);

    for (int row = 0; row < PT_SPHERE_TRIANGULATE_STACKS; ++row) {
        for (int col = 0; col < PT_SPHERE_TRIANGULATE_SLICES; ++col) {
            int a = base_vertex + row * col_count + col;
            int b = base_vertex + (row + 1) * col_count + col;
            int c = base_vertex + row * col_count + col + 1;
            int d = base_vertex + (row + 1) * col_count + col + 1;
            if (row > 0) pt_triangulate_push_triangle(triangle_indices, a, c, b);
            if (row < PT_SPHERE_TRIANGULATE_STACKS - 1) {
                pt_triangulate_push_triangle(triangle_indices, d, b, c);
            }
        }
    }
}

bool pt_triangle_intersect(const PT_Triangle* obj, PT_Ray ray, double t_mn, double t_mx, PT_HitRecord* rec) {
    PT_ASSERT(obj != NULL && rec != NULL);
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
    pt_triangle_frame(obj, &rec->tbn.tangent, &rec->tbn.bitangent);
    return true;
}

bool pt_triangle_any_hit(const PT_Triangle* obj, PT_Ray ray, double t_mn, double t_mx) {
    PT_ASSERT(obj != NULL);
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

void pt_triangle_triangulate_append(const PT_Triangle* obj, PT_List* vertices, PT_List* triangle_indices) {
    PT_ASSERT(obj != NULL && vertices != NULL && triangle_indices != NULL);
    pt_triangulate_assert_lists(vertices, triangle_indices);

    int base_vertex = vertices->size;
    PT_Vector3D normal = pt_vector3d_unit(obj->normal);
    PT_Vector3D tangent, bitangent;
    pt_triangle_frame(obj, &tangent, &bitangent);
    PT_TBN tbn = {.normal = normal, .tangent = tangent, .bitangent = bitangent};
    PT_Vertex triangle_vertices[3] = {
        {.pos = obj->v0, .tbn = tbn, .uv = obj->uv0},
        {
            .pos = pt_vector3d_add(obj->v0, obj->e1),
            .tbn = tbn,
            .uv = pt_vector2d_add(obj->uv0, obj->duv1),
        },
        {
            .pos = pt_vector3d_add(obj->v0, obj->e2),
            .tbn = tbn,
            .uv = pt_vector2d_add(obj->uv0, obj->duv2),
        },
    };

    pt_list_reserve(vertices, base_vertex + 3);
    for (int i = 0; i < 3; ++i) pt_list_push_back(vertices, &triangle_vertices[i]);

    pt_list_reserve(triangle_indices, triangle_indices->size + 3);
    pt_triangulate_push_triangle(triangle_indices, base_vertex, base_vertex + 1, base_vertex + 2);
}

bool pt_plane_intersect(const PT_Plane* obj, PT_Ray ray, double t_mn, double t_mx, PT_HitRecord* rec) {
    PT_ASSERT(obj != NULL && rec != NULL);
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
    pt_plane_frame(obj, &rec->tbn.tangent, &rec->tbn.bitangent);
    return true;
}

bool pt_plane_any_hit(const PT_Plane* obj, PT_Ray ray, double t_mn, double t_mx) {
    PT_ASSERT(obj != NULL);
    double denom = pt_vector3d_dot(ray.dir, obj->normal);
    if (fabs(denom) < PT_EPS) return false;
    double t = pt_vector3d_dot(pt_vector3d_sub(obj->point, ray.ori), obj->normal) / denom;
    if (t < t_mn || t > t_mx) return false;
    return true;
}

PT_AABB pt_plane_bounding_box(const PT_Plane* obj) {
    PT_ASSERT(obj != NULL);
    PT_Vector3D delta = {
        PT_PLANE_BOUNDING_BOX_HALF_SIZE, PT_PLANE_BOUNDING_BOX_HALF_SIZE, PT_PLANE_BOUNDING_BOX_HALF_SIZE};
    return (PT_AABB){pt_vector3d_sub(obj->point, delta), pt_vector3d_add(obj->point, delta)};
}

void pt_plane_triangulate_append(const PT_Plane* obj, PT_List* vertices, PT_List* triangle_indices) {
    PT_ASSERT(obj != NULL && vertices != NULL && triangle_indices != NULL);
    PT_ASSERT(PT_PLANE_TRIANGULATE_SEG_X > 0 && PT_PLANE_TRIANGULATE_SEG_Y > 0);
    pt_triangulate_assert_lists(vertices, triangle_indices);

    int base_vertex = vertices->size;
    int row_count = PT_PLANE_TRIANGULATE_SEG_Y + 1;
    int col_count = PT_PLANE_TRIANGULATE_SEG_X + 1;
    int vertex_count = row_count * col_count;
    PT_Vector3D normal = pt_vector3d_unit(obj->normal);
    PT_Vector3D tangent, bitangent;
    pt_plane_frame(obj, &tangent, &bitangent);
    PT_TBN tbn = {.normal = normal, .tangent = tangent, .bitangent = bitangent};

    pt_list_reserve(vertices, base_vertex + vertex_count);
    for (int row = 0; row < row_count; ++row) {
        double v = (double)row - 0.5 * PT_PLANE_TRIANGULATE_SEG_Y;
        for (int col = 0; col < col_count; ++col) {
            double u = (double)col - 0.5 * PT_PLANE_TRIANGULATE_SEG_X;
            PT_Vertex vertex = {
                .pos = pt_plane_position_from_uv(obj, u, v),
                .tbn = tbn,
                .uv = {u, v},
            };
            pt_list_push_back(vertices, &vertex);
        }
    }

    int triangle_count = 2 * PT_PLANE_TRIANGULATE_SEG_X * PT_PLANE_TRIANGULATE_SEG_Y;
    pt_list_reserve(triangle_indices, triangle_indices->size + 3 * triangle_count);
    bool flip =
        pt_vector3d_dot(pt_vector3d_cross(tangent, bitangent), normal) < 0.0;
    for (int row = 0; row < PT_PLANE_TRIANGULATE_SEG_Y; ++row) {
        for (int col = 0; col < PT_PLANE_TRIANGULATE_SEG_X; ++col) {
            int a = base_vertex + row * col_count + col;
            int b = base_vertex + (row + 1) * col_count + col;
            int c = base_vertex + row * col_count + col + 1;
            int d = base_vertex + (row + 1) * col_count + col + 1;
            if (flip) {
                pt_triangulate_push_triangle(triangle_indices, a, b, c);
                pt_triangulate_push_triangle(triangle_indices, d, c, b);
            } else {
                pt_triangulate_push_triangle(triangle_indices, a, c, b);
                pt_triangulate_push_triangle(triangle_indices, d, b, c);
            }
        }
    }
}
