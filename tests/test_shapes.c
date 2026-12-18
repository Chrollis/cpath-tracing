#include <math.h>
#include <stdio.h>
#include "pt_shapes.h"

#define CHECK(condition)                                                       \
    do {                                                                       \
        if (!(condition)) {                                                    \
            fprintf(stderr, "check failed at %s:%d: %s\n", __FILE__, __LINE__, \
                #condition);                                                   \
            return 1;                                                          \
        }                                                                      \
    } while (0)

static bool near(double a, double b) {
    return fabs(a - b) < 1e-9;
}

static bool vector_near(PT_Vector3D a, PT_Vector3D b) {
    return near(a.x, b.x) && near(a.y, b.y) && near(a.z, b.z);
}

static bool frame_valid(const PT_TBN* frame) {
    return near(pt_vector3d_norm(frame->normal), 1.0) &&
           near(pt_vector3d_norm(frame->tangent), 1.0) &&
           near(pt_vector3d_norm(frame->bitangent), 1.0) &&
           near(pt_vector3d_dot(frame->normal, frame->tangent), 0.0) &&
           near(pt_vector3d_dot(frame->normal, frame->bitangent), 0.0) &&
           near(pt_vector3d_dot(frame->tangent, frame->bitangent), 0.0);
}

static double frame_handedness(const PT_TBN* frame) {
    return pt_vector3d_dot(
        pt_vector3d_cross(frame->normal, frame->tangent), frame->bitangent);
}

static void expected_sphere_frame(double u, double v, PT_TBN* frame) {
    double wrapped_u = u - floor(u);
    double theta = PT_PI * v;
    double phi = 2.0 * PT_PI * wrapped_u;
    double sin_theta = sin(theta), cos_theta = cos(theta);
    double sin_phi = sin(phi), cos_phi = cos(phi);
    frame->normal = pt_vector3d_unit(
        (PT_Vector3D){-sin_theta * cos_phi, -cos_theta, sin_theta * sin_phi});
    frame->tangent = (PT_Vector3D){sin_phi, 0.0, cos_phi};
    frame->bitangent = pt_vector3d_cross(frame->normal, frame->tangent);
}

static int test_sphere_hit_front_and_back(void) {
    PT_Sphere sphere = pt_sphere_create((PT_Vector3D){1.0, -2.0, 0.5}, 2.0);
    double u = 0.23, v = 0.37;
    PT_TBN expected;
    expected_sphere_frame(u, v, &expected);
    PT_Vector3D point =
        pt_vector3d_add(sphere.center, pt_vector3d_mul(expected.normal, sphere.radius));

    PT_Ray front_ray = pt_ray_create(
        pt_vector3d_add(point, pt_vector3d_mul(expected.normal, 3.0)),
        pt_vector3d_mul(expected.normal, -1.0));
    PT_HitRecord front = {0};
    CHECK(pt_sphere_intersect(&sphere, front_ray, PT_EPS, INFINITY, &front));
    CHECK(near(front.t, 3.0));
    CHECK(vector_near(front.point, point));
    CHECK(vector_near(front.geometric_normal, expected.normal));
    CHECK(vector_near(front.tbn.normal, expected.normal));
    CHECK(vector_near(front.tbn.tangent, expected.tangent));
    CHECK(vector_near(front.tbn.bitangent, expected.bitangent));
    CHECK(frame_valid(&front.tbn));
    CHECK(near(frame_handedness(&front.tbn), 1.0));
    CHECK(near(front.u, u) && near(front.v, v));
    CHECK((front.flags & PT_HIT_FLAG_FRONT_FACE) != 0u);

    PT_Ray back_ray = pt_ray_create(
        pt_vector3d_sub(point, pt_vector3d_mul(expected.normal, 0.5)),
        expected.normal);
    PT_HitRecord back = {0};
    CHECK(pt_sphere_intersect(&sphere, back_ray, PT_EPS, INFINITY, &back));
    CHECK(near(back.t, 0.5));
    CHECK(vector_near(back.point, point));
    CHECK(vector_near(back.geometric_normal, expected.normal));
    CHECK(vector_near(back.tbn.normal, pt_vector3d_mul(expected.normal, -1.0)));
    CHECK(vector_near(back.tbn.tangent, expected.tangent));
    CHECK(vector_near(back.tbn.bitangent, expected.bitangent));
    CHECK(frame_valid(&back.tbn));
    CHECK(near(frame_handedness(&back.tbn), -1.0));
    CHECK(near(back.u, u) && near(back.v, v));
    CHECK((back.flags & PT_HIT_FLAG_FRONT_FACE) == 0u);
    return 0;
}

static int test_sphere_poles(void) {
    PT_Sphere sphere = pt_sphere_create((PT_Vector3D){-1.0, 2.0, 3.0}, 1.5);
    for (int i = 0; i < 2; ++i) {
        double v = (double)i;
        PT_Vector3D normal = {0.0, i == 0 ? -1.0 : 1.0, 0.0};
        PT_Vector3D point =
            pt_vector3d_add(sphere.center, pt_vector3d_mul(normal, sphere.radius));
        PT_Ray ray = pt_ray_create(
            pt_vector3d_add(point, pt_vector3d_mul(normal, 2.0)),
            pt_vector3d_mul(normal, -1.0));
        PT_HitRecord hit = {0};
        CHECK(pt_sphere_intersect(&sphere, ray, PT_EPS, INFINITY, &hit));
        CHECK(near(hit.u, 0.5) && near(hit.v, v));
        CHECK(vector_near(hit.geometric_normal, normal));
        CHECK(vector_near(hit.tbn.normal, normal));
        CHECK(vector_near(hit.tbn.tangent, (PT_Vector3D){0.0, 0.0, -1.0}));
        CHECK(vector_near(hit.tbn.bitangent, pt_vector3d_cross(normal, (PT_Vector3D){0.0, 0.0, -1.0})));
        CHECK(frame_valid(&hit.tbn));
        CHECK(near(frame_handedness(&hit.tbn), 1.0));
    }
    return 0;
}

static int test_sphere_triangulate(void) {
    PT_Sphere sphere = pt_sphere_create((PT_Vector3D){1.0, -2.0, 0.5}, 1.5);
    PT_Shape shape = pt_shape_sphere_create(sphere, 0);
    PT_List vertices = pt_list_create(0, NULL, (int)sizeof(PT_Vertex));
    PT_List indices = pt_list_create(0, NULL, (int)sizeof(int));
    pt_shape_triangulate(&shape, &vertices, &indices);

    int row_count = PT_SPHERE_TRIANGULATE_STACKS + 1;
    int col_count = PT_SPHERE_TRIANGULATE_SLICES + 1;
    int expected_vertex_count = row_count * col_count;
    int expected_triangle_count =
        2 * PT_SPHERE_TRIANGULATE_STACKS * PT_SPHERE_TRIANGULATE_SLICES -
        2 * PT_SPHERE_TRIANGULATE_SLICES;
    CHECK(vertices.size == expected_vertex_count);
    CHECK(indices.size == 3 * expected_triangle_count);

    for (int i = 0; i < vertices.size; ++i) {
        const PT_Vertex* vertex = (const PT_Vertex*)pt_list_get_const(&vertices, i);
        PT_Vector3D offset = pt_vector3d_sub(vertex->pos, sphere.center);
        CHECK(near(pt_vector3d_norm(offset), sphere.radius));
        CHECK(frame_valid(&vertex->tbn));
        CHECK(near(frame_handedness(&vertex->tbn), 1.0));

        PT_TBN expected;
        expected_sphere_frame(vertex->uv.x, vertex->uv.y, &expected);
        CHECK(vector_near(vertex->tbn.normal, expected.normal));
        CHECK(vector_near(vertex->tbn.tangent, expected.tangent));
        CHECK(vector_near(vertex->tbn.bitangent, expected.bitangent));
        CHECK(vector_near(vertex->tbn.normal, pt_vector3d_unit(offset)));
    }

    int equator_row = PT_SPHERE_TRIANGULATE_STACKS / 2;
    const PT_Vertex* seam_left =
        (const PT_Vertex*)pt_list_get_const(&vertices, equator_row * col_count);
    const PT_Vertex* seam_right =
        (const PT_Vertex*)pt_list_get_const(&vertices, equator_row * col_count + PT_SPHERE_TRIANGULATE_SLICES);
    CHECK(near(seam_left->uv.x, 0.0) && near(seam_right->uv.x, 1.0));
    CHECK(near(seam_left->uv.y, seam_right->uv.y));
    CHECK(vector_near(seam_left->pos, seam_right->pos));
    CHECK(vector_near(seam_left->tbn.normal, seam_right->tbn.normal));
    CHECK(vector_near(seam_left->tbn.tangent, seam_right->tbn.tangent));
    CHECK(vector_near(seam_left->tbn.bitangent, seam_right->tbn.bitangent));

    const PT_Vertex* bottom_a = (const PT_Vertex*)pt_list_get_const(&vertices, 0);
    const PT_Vertex* bottom_b = (const PT_Vertex*)pt_list_get_const(&vertices, 1);
    CHECK(vector_near(bottom_a->pos, bottom_b->pos));
    CHECK(near(bottom_a->uv.x, 0.0) && bottom_a->uv.x < bottom_b->uv.x);
    CHECK(near(bottom_a->tbn.normal.y, -1.0) && near(bottom_b->tbn.normal.y, -1.0));
    CHECK(!vector_near(bottom_a->tbn.tangent, bottom_b->tbn.tangent));

    for (int i = 0; i < indices.size; i += 3) {
        int i0 = *(const int*)pt_list_get_const(&indices, i);
        int i1 = *(const int*)pt_list_get_const(&indices, i + 1);
        int i2 = *(const int*)pt_list_get_const(&indices, i + 2);
        CHECK(i0 >= 0 && i0 < vertices.size);
        CHECK(i1 >= 0 && i1 < vertices.size);
        CHECK(i2 >= 0 && i2 < vertices.size);
        const PT_Vertex* v0 = (const PT_Vertex*)pt_list_get_const(&vertices, i0);
        const PT_Vertex* v1 = (const PT_Vertex*)pt_list_get_const(&vertices, i1);
        const PT_Vertex* v2 = (const PT_Vertex*)pt_list_get_const(&vertices, i2);
        PT_Vector3D triangle_normal = pt_vector3d_cross(
            pt_vector3d_sub(v1->pos, v0->pos), pt_vector3d_sub(v2->pos, v0->pos));
        CHECK(pt_vector3d_norm(triangle_normal) > 1e-10);
        CHECK(pt_vector3d_dot(triangle_normal, v0->tbn.normal) > 0.0);
    }

    int sample_col = 3;
    const PT_Vertex* sample =
        (const PT_Vertex*)pt_list_get_const(&vertices, col_count + sample_col);
    PT_Ray ray = pt_ray_create(
        pt_vector3d_add(sample->pos, pt_vector3d_mul(sample->tbn.normal, 2.0)),
        pt_vector3d_mul(sample->tbn.normal, -1.0));
    PT_HitRecord hit = {0};
    CHECK(pt_sphere_intersect(&sphere, ray, PT_EPS, INFINITY, &hit));
    CHECK(near(hit.u, sample->uv.x) && near(hit.v, sample->uv.y));
    CHECK(vector_near(hit.tbn.normal, sample->tbn.normal));
    CHECK(vector_near(hit.tbn.tangent, sample->tbn.tangent));
    CHECK(vector_near(hit.tbn.bitangent, sample->tbn.bitangent));

    pt_list_destroy(&vertices);
    pt_list_destroy(&indices);
    return 0;
}

static int run_triangle_case(bool mirrored_uv) {
    PT_Vector3D v0 = {0.0, 0.0, 1.0};
    PT_Vector3D v1 = {1.0, 0.0, 1.0};
    PT_Vector3D v2 = {0.0, 1.0, 1.0};
    PT_Vector2D uv0 = {0.25, -0.5};
    PT_Vector2D uv1 = mirrored_uv ? (PT_Vector2D){0.25, 0.5} : (PT_Vector2D){1.25, -0.5};
    PT_Vector2D uv2 = mirrored_uv ? (PT_Vector2D){1.25, -0.5} : (PT_Vector2D){0.25, 0.5};
    PT_Triangle triangle = pt_triangle_create(v0, v1, v2, uv0, uv1, uv2);
    PT_Shape shape = pt_shape_triangle_create(triangle, 0);

    PT_Vector3D tangent_expected = mirrored_uv ? (PT_Vector3D){0.0, 1.0, 0.0} : (PT_Vector3D){1.0, 0.0, 0.0};
    PT_Vector3D bitangent_expected = mirrored_uv ? (PT_Vector3D){1.0, 0.0, 0.0} : (PT_Vector3D){0.0, 1.0, 0.0};
    double expected_handedness = mirrored_uv ? -1.0 : 1.0;

    PT_Vector3D point = {0.25, 0.25, 1.0};
    PT_Ray front_ray =
        pt_ray_create(pt_vector3d_add(point, (PT_Vector3D){0.0, 0.0, 2.0}), (PT_Vector3D){0.0, 0.0, -1.0});
    PT_HitRecord front = {0};
    CHECK(pt_triangle_intersect(&triangle, front_ray, PT_EPS, INFINITY, &front));
    CHECK(near(front.t, 2.0));
    CHECK(near(front.u, 0.5) && near(front.v, -0.25));
    CHECK(vector_near(front.geometric_normal, (PT_Vector3D){0.0, 0.0, 1.0}));
    CHECK(vector_near(front.tbn.normal, (PT_Vector3D){0.0, 0.0, 1.0}));
    CHECK(vector_near(front.tbn.tangent, tangent_expected));
    CHECK(vector_near(front.tbn.bitangent, bitangent_expected));
    CHECK(near(frame_handedness(&front.tbn), expected_handedness));
    CHECK((front.flags & PT_HIT_FLAG_FRONT_FACE) != 0u);

    PT_Ray back_ray =
        pt_ray_create(pt_vector3d_sub(point, (PT_Vector3D){0.0, 0.0, 2.0}), (PT_Vector3D){0.0, 0.0, 1.0});
    PT_HitRecord back = {0};
    CHECK(pt_triangle_intersect(&triangle, back_ray, PT_EPS, INFINITY, &back));
    CHECK(vector_near(back.geometric_normal, (PT_Vector3D){0.0, 0.0, 1.0}));
    CHECK(vector_near(back.tbn.normal, (PT_Vector3D){0.0, 0.0, -1.0}));
    CHECK(vector_near(back.tbn.tangent, tangent_expected));
    CHECK(vector_near(back.tbn.bitangent, bitangent_expected));
    CHECK(near(frame_handedness(&back.tbn), -expected_handedness));
    CHECK((back.flags & PT_HIT_FLAG_FRONT_FACE) == 0u);

    PT_List vertices = pt_list_create(0, NULL, (int)sizeof(PT_Vertex));
    PT_List indices = pt_list_create(0, NULL, (int)sizeof(int));
    pt_shape_triangulate(&shape, &vertices, &indices);
    CHECK(vertices.size == 3 && indices.size == 3);
    CHECK(*(const int*)pt_list_get_const(&indices, 0) == 0);
    CHECK(*(const int*)pt_list_get_const(&indices, 1) == 1);
    CHECK(*(const int*)pt_list_get_const(&indices, 2) == 2);

    PT_Vector3D expected_positions[3] = {v0, v1, v2};
    PT_Vector2D expected_uvs[3] = {uv0, uv1, uv2};
    for (int i = 0; i < 3; ++i) {
        const PT_Vertex* vertex = (const PT_Vertex*)pt_list_get_const(&vertices, i);
        CHECK(vector_near(vertex->pos, expected_positions[i]));
        CHECK(near(vertex->uv.x, expected_uvs[i].x) && near(vertex->uv.y, expected_uvs[i].y));
        CHECK(vector_near(vertex->tbn.normal, triangle.normal));
        CHECK(vector_near(vertex->tbn.tangent, tangent_expected));
        CHECK(vector_near(vertex->tbn.bitangent, bitangent_expected));
        CHECK(frame_valid(&vertex->tbn));
    }

    pt_list_destroy(&vertices);
    pt_list_destroy(&indices);
    return 0;
}

static int test_triangle_triangulate_and_hits(void) {
    CHECK(run_triangle_case(false) == 0);
    CHECK(run_triangle_case(true) == 0);
    return 0;
}

static int test_plane_triangulate_and_hits(void) {
    PT_Plane plane = pt_plane_create(
        (PT_Vector3D){1.0, 2.0, 3.0},
        (PT_Vector3D){1.0, 0.0, 0.0},
        (PT_Vector3D){0.0, 1.0, 0.0},
        2.0,
        -3.0);
    PT_Shape shape = pt_shape_plane_create(plane, 0);
    PT_Vector3D point = {1.6, 1.1, 3.0};
    PT_Ray front_ray =
        pt_ray_create(pt_vector3d_add(point, (PT_Vector3D){0.0, 0.0, 4.0}), (PT_Vector3D){0.0, 0.0, -1.0});
    PT_HitRecord front = {0};
    CHECK(pt_plane_intersect(&plane, front_ray, PT_EPS, INFINITY, &front));
    CHECK(near(front.t, 4.0));
    CHECK(near(front.u, 0.3) && near(front.v, 0.3));
    CHECK(vector_near(front.geometric_normal, (PT_Vector3D){0.0, 0.0, 1.0}));
    CHECK(vector_near(front.tbn.normal, (PT_Vector3D){0.0, 0.0, 1.0}));
    CHECK(vector_near(front.tbn.tangent, (PT_Vector3D){1.0, 0.0, 0.0}));
    CHECK(vector_near(front.tbn.bitangent, (PT_Vector3D){0.0, -1.0, 0.0}));
    CHECK(near(frame_handedness(&front.tbn), -1.0));

    PT_Ray back_ray =
        pt_ray_create(pt_vector3d_sub(point, (PT_Vector3D){0.0, 0.0, 4.0}), (PT_Vector3D){0.0, 0.0, 1.0});
    PT_HitRecord back = {0};
    CHECK(pt_plane_intersect(&plane, back_ray, PT_EPS, INFINITY, &back));
    CHECK(vector_near(back.geometric_normal, (PT_Vector3D){0.0, 0.0, 1.0}));
    CHECK(vector_near(back.tbn.normal, (PT_Vector3D){0.0, 0.0, -1.0}));
    CHECK(vector_near(back.tbn.tangent, front.tbn.tangent));
    CHECK(vector_near(back.tbn.bitangent, front.tbn.bitangent));
    CHECK(near(frame_handedness(&back.tbn), 1.0));
    CHECK(near(back.u, front.u) && near(back.v, front.v));

    PT_List vertices = pt_list_create(0, NULL, (int)sizeof(PT_Vertex));
    PT_List indices = pt_list_create(0, NULL, (int)sizeof(int));
    pt_shape_triangulate(&shape, &vertices, &indices);
    int row_count = PT_PLANE_TRIANGULATE_SEG_Y + 1;
    int col_count = PT_PLANE_TRIANGULATE_SEG_X + 1;
    CHECK(vertices.size == row_count * col_count);
    CHECK(indices.size ==
          3 * 2 * PT_PLANE_TRIANGULATE_SEG_X * PT_PLANE_TRIANGULATE_SEG_Y);

    for (int i = 0; i < vertices.size; ++i) {
        const PT_Vertex* vertex = (const PT_Vertex*)pt_list_get_const(&vertices, i);
        CHECK(frame_valid(&vertex->tbn));
        CHECK(vector_near(vertex->tbn.normal, plane.normal));
        CHECK(vector_near(vertex->tbn.tangent, front.tbn.tangent));
        CHECK(vector_near(vertex->tbn.bitangent, front.tbn.bitangent));
        CHECK(vector_near(vertex->pos, pt_vector3d_add(
            plane.point,
            pt_vector3d_add(
                pt_vector3d_mul(plane.u_axis, vertex->uv.x * plane.u_scale),
                pt_vector3d_mul(plane.v_axis, vertex->uv.y * plane.v_scale)))));
    }

    for (int i = 0; i < indices.size; i += 3) {
        int i0 = *(const int*)pt_list_get_const(&indices, i);
        int i1 = *(const int*)pt_list_get_const(&indices, i + 1);
        int i2 = *(const int*)pt_list_get_const(&indices, i + 2);
        CHECK(i0 >= 0 && i0 < vertices.size);
        CHECK(i1 >= 0 && i1 < vertices.size);
        CHECK(i2 >= 0 && i2 < vertices.size);
        const PT_Vertex* v0 = (const PT_Vertex*)pt_list_get_const(&vertices, i0);
        const PT_Vertex* v1 = (const PT_Vertex*)pt_list_get_const(&vertices, i1);
        const PT_Vertex* v2 = (const PT_Vertex*)pt_list_get_const(&vertices, i2);
        PT_Vector3D triangle_normal = pt_vector3d_cross(
            pt_vector3d_sub(v1->pos, v0->pos), pt_vector3d_sub(v2->pos, v0->pos));
        CHECK(pt_vector3d_norm(triangle_normal) > 1e-10);
        CHECK(pt_vector3d_dot(triangle_normal, plane.normal) > 0.0);
    }

    int center_row = PT_PLANE_TRIANGULATE_SEG_Y / 2;
    int center_col = PT_PLANE_TRIANGULATE_SEG_X / 2;
    const PT_Vertex* center =
        (const PT_Vertex*)pt_list_get_const(&vertices, center_row * col_count + center_col);
    CHECK(near(center->uv.x, 0.0) && near(center->uv.y, 0.0));
    CHECK(vector_near(center->pos, plane.point));
    const PT_Vertex* next_u = (const PT_Vertex*)pt_list_get_const(
        &vertices, center_row * col_count + center_col + 1);
    CHECK(near(next_u->uv.x, 1.0) && near(next_u->uv.y, 0.0));

    PT_Ray vertex_ray = pt_ray_create(
        pt_vector3d_add(next_u->pos, pt_vector3d_mul(plane.normal, 2.0)),
        pt_vector3d_mul(plane.normal, -1.0));
    PT_HitRecord vertex_hit = {0};
    CHECK(pt_plane_intersect(&plane, vertex_ray, PT_EPS, INFINITY, &vertex_hit));
    CHECK(near(vertex_hit.u, next_u->uv.x) && near(vertex_hit.v, next_u->uv.y));
    CHECK(vector_near(vertex_hit.tbn.tangent, next_u->tbn.tangent));
    CHECK(vector_near(vertex_hit.tbn.bitangent, next_u->tbn.bitangent));

    pt_list_destroy(&vertices);
    pt_list_destroy(&indices);
    return 0;
}

static int test_triangulate_replace_and_append(void) {
    PT_Shape triangle = pt_shape_triangle_create(
        pt_triangle_create(
            (PT_Vector3D){0.0, 0.0, 0.0},
            (PT_Vector3D){1.0, 0.0, 0.0},
            (PT_Vector3D){0.0, 1.0, 0.0},
            (PT_Vector2D){0.0, 0.0},
            (PT_Vector2D){1.0, 0.0},
            (PT_Vector2D){0.0, 1.0}),
        0);
    PT_List vertices = pt_list_create(0, NULL, (int)sizeof(PT_Vertex));
    PT_List indices = pt_list_create(0, NULL, (int)sizeof(int));

    pt_shape_triangulate(&triangle, &vertices, &indices);
    CHECK(vertices.size == 3 && indices.size == 3);

    pt_shape_triangulate_append(&triangle, &vertices, &indices);
    CHECK(vertices.size == 6 && indices.size == 6);
    CHECK(*(const int*)pt_list_get_const(&indices, 3) == 3);
    CHECK(*(const int*)pt_list_get_const(&indices, 4) == 4);
    CHECK(*(const int*)pt_list_get_const(&indices, 5) == 5);

    pt_shape_triangulate(&triangle, &vertices, &indices);
    CHECK(vertices.size == 3 && indices.size == 3);
    CHECK(*(const int*)pt_list_get_const(&indices, 0) == 0);

    pt_list_destroy(&vertices);
    pt_list_destroy(&indices);
    return 0;
}

int main(void) {
    CHECK(test_sphere_hit_front_and_back() == 0);
    CHECK(test_sphere_poles() == 0);
    CHECK(test_sphere_triangulate() == 0);
    CHECK(test_triangle_triangulate_and_hits() == 0);
    CHECK(test_plane_triangulate_and_hits() == 0);
    CHECK(test_triangulate_replace_and_append() == 0);
    return 0;
}
