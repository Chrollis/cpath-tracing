#include "pt_camera.h"
#include <math.h>
#include <stdio.h>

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

static bool vec_near(PT_Vector3D a, PT_Vector3D b) {
    return near(a.x, b.x) && near(a.y, b.y) && near(a.z, b.z);
}

static PT_Camera make_camera(PT_ProjectionKind kind) {
    PT_Camera c = {0};
    c.kind = kind;
    c.ori = (PT_Vector3D){0.0, 0.0, 5.0};
    c.look_at = (PT_Vector3D){0.0, 0.0, 0.0};
    c.world_up = (PT_Vector3D){0.0, 1.0, 0.0};
    c.vfov = 90.0;
    c.aspect = 2.0;
    c.ortho_h = 2.0;
    c.near_plane = 1.0;
    c.far_plane = 101.0;
    return c;
}

static int test_basis_and_rays(void) {
    PT_Camera cam = make_camera(PT_PROJECTION_PERSPECTIVE);
    PT_CameraBasis basis = pt_camera_get_basis(&cam);
    CHECK(vec_near(basis.forward, (PT_Vector3D){0.0, 0.0, -1.0}));
    CHECK(vec_near(basis.right, (PT_Vector3D){1.0, 0.0, 0.0}));
    CHECK(vec_near(basis.up, (PT_Vector3D){0.0, 1.0, 0.0}));

    PT_Ray center = pt_camera_get_ray(&cam, &basis, 0.5, 0.5);
    CHECK(vec_near(center.ori, cam.ori));
    CHECK(vec_near(center.dir, basis.forward));

    PT_Ray right_edge = pt_camera_get_ray(&cam, &basis, 1.0, 0.5);
    CHECK(near(pt_vector3d_norm(right_edge.dir), 1.0));
    CHECK(near(right_edge.dir.x, 2.0 / sqrt(5.0)));
    CHECK(near(right_edge.dir.z, -1.0 / sqrt(5.0)));

    cam.kind = PT_PROJECTION_ORTHOGONAL;
    basis = pt_camera_get_basis(&cam);
    PT_Ray ortho_center = pt_camera_get_ray(&cam, &basis, 0.5, 0.5);
    CHECK(vec_near(ortho_center.ori, (PT_Vector3D){0.0, 0.0, 4.0}));
    CHECK(vec_near(ortho_center.dir, (PT_Vector3D){0.0, 0.0, -1.0}));

    PT_Ray ortho_corner = pt_camera_get_ray(&cam, &basis, 0.0, 0.0);
    CHECK(vec_near(ortho_corner.ori, (PT_Vector3D){-2.0, 1.0, 4.0}));
    CHECK(vec_near(ortho_corner.dir, (PT_Vector3D){0.0, 0.0, -1.0}));
    return 0;
}

static int test_moves_and_rotations(void) {
    PT_Camera cam = make_camera(PT_PROJECTION_PERSPECTIVE);
    PT_CameraBasis basis = pt_camera_get_basis(&cam);

    pt_camera_move_forward(&cam, &basis, 2.0);
    CHECK(vec_near(cam.ori, (PT_Vector3D){0.0, 0.0, 3.0}));
    CHECK(vec_near(cam.look_at, (PT_Vector3D){0.0, 0.0, -2.0}));
    pt_camera_move_right(&cam, &basis, 1.0);
    CHECK(vec_near(cam.ori, (PT_Vector3D){1.0, 0.0, 3.0}));
    pt_camera_move_up(&cam, &basis, 2.0);
    CHECK(vec_near(cam.ori, (PT_Vector3D){1.0, 2.0, 3.0}));

    cam = make_camera(PT_PROJECTION_PERSPECTIVE);
    basis = pt_camera_get_basis(&cam);
    pt_camera_rotate_yaw(&cam, &basis, 90.0);
    CHECK(vec_near(basis.forward, (PT_Vector3D){-1.0, 0.0, 0.0}));
    CHECK(vec_near(cam.look_at, (PT_Vector3D){-5.0, 0.0, 5.0}));

    cam = make_camera(PT_PROJECTION_PERSPECTIVE);
    basis = pt_camera_get_basis(&cam);
    pt_camera_rotate_pitch(&cam, &basis, 90.0);
    CHECK(vec_near(basis.forward, (PT_Vector3D){0.0, 1.0, 0.0}));
    CHECK(vec_near(basis.up, (PT_Vector3D){0.0, 0.0, 1.0}));

    cam = make_camera(PT_PROJECTION_PERSPECTIVE);
    basis = pt_camera_get_basis(&cam);
    pt_camera_rotate_roll(&cam, &basis, 90.0);
    CHECK(vec_near(basis.forward, (PT_Vector3D){0.0, 0.0, -1.0}));
    CHECK(vec_near(basis.right, (PT_Vector3D){0.0, -1.0, 0.0}));
    CHECK(vec_near(basis.up, (PT_Vector3D){1.0, 0.0, 0.0}));
    pt_camera_reset_up(&cam, &basis);
    CHECK(vec_near(basis.right, (PT_Vector3D){1.0, 0.0, 0.0}));
    CHECK(vec_near(basis.up, (PT_Vector3D){0.0, 1.0, 0.0}));
    return 0;
}

static int test_matrices(void) {
    PT_Camera cam = make_camera(PT_PROJECTION_PERSPECTIVE);
    PT_CameraBasis basis = pt_camera_get_basis(&cam);

    PT_Matrix4D view = pt_camera_view_matrix(&cam, &basis);
    PT_Vector4D origin_view = pt_matrix4d_transform_vec(&view, (PT_Vector4D){0.0, 0.0, 5.0, 1.0});
    PT_Vector4D look_view = pt_matrix4d_transform_vec(&view, (PT_Vector4D){0.0, 0.0, 0.0, 1.0});
    CHECK(near(origin_view.x, 0.0) && near(origin_view.y, 0.0) && near(origin_view.z, 0.0));
    CHECK(near(look_view.x, 0.0) && near(look_view.y, 0.0) && near(look_view.z, -5.0));

    PT_Matrix4D proj = pt_camera_projection_matrix(&cam, &basis);
    PT_Vector4D near_clip = pt_matrix4d_transform_vec(&proj, (PT_Vector4D){0.0, 0.0, -1.0, 1.0});
    PT_Vector4D far_clip = pt_matrix4d_transform_vec(&proj, (PT_Vector4D){0.0, 0.0, -101.0, 1.0});
    CHECK(near(near_clip.z, -near_clip.w));
    CHECK(near(far_clip.z, far_clip.w));

    cam.kind = PT_PROJECTION_ORTHOGONAL;
    proj = pt_camera_projection_matrix(&cam, &basis);
    PT_Vector4D ortho_near = pt_matrix4d_transform_vec(&proj, (PT_Vector4D){1.0, 1.0, -1.0, 1.0});
    PT_Vector4D ortho_far = pt_matrix4d_transform_vec(&proj, (PT_Vector4D){1.0, 1.0, -101.0, 1.0});
    CHECK(near(ortho_near.x, 0.5) && near(ortho_near.y, 1.0) && near(ortho_near.z, -1.0));
    CHECK(near(ortho_far.z, 1.0));
    CHECK(near(ortho_far.w, 1.0));
    return 0;
}

int main(void) {
    CHECK(test_basis_and_rays() == 0);
    CHECK(test_moves_and_rotations() == 0);
    CHECK(test_matrices() == 0);
    return 0;
}
