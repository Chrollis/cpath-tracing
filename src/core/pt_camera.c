#include "pt_camera.h"
#include <assert.h>
#include <math.h>

PT_CameraBasis pt_camera_get_basis(const PT_Camera* self) {
    assert(self != NULL);
    PT_CameraBasis res = {0};
    res.forward = pt_vector3d_unit(pt_vector3d_sub(self->look_at, self->ori));
    res.right = pt_vector3d_unit(pt_vector3d_cross(res.forward, self->world_up));
    res.up = pt_vector3d_unit(pt_vector3d_cross(res.right, res.forward));
    return res;
}

PT_Ray pt_camera_get_ray(const PT_Camera* self, const PT_CameraBasis* basis, double u, double v) {
    assert(self != NULL && basis != NULL);
    switch (self->kind) {
        case PT_PROJECTION_PERSPECTIVE: {
            double half_height = self->near_plane * tan(self->vfov * 0.5 * PT_PI / 180.0);
            double viewport_height = 2.0 * half_height;
            double viewport_width = self->aspect * viewport_height;
            double offset_x = (u - 0.5) * viewport_width;
            double offset_y = (0.5 - v) * viewport_height;
            PT_Vector3D dir = pt_vector3d_add(
                pt_vector3d_mul(basis->forward, self->near_plane),
                pt_vector3d_add(pt_vector3d_mul(basis->right, offset_x), pt_vector3d_mul(basis->up, offset_y)));
            return pt_ray_create(self->ori, dir);
        }
        case PT_PROJECTION_ORTHOGONAL: {
            double viewport_height = self->ortho_h;
            double viewport_width = self->aspect * viewport_height;
            double offset_x = (u - 0.5) * viewport_width;
            double offset_y = (0.5 - v) * viewport_height;
            PT_Vector3D origin = pt_vector3d_add(
                self->ori,
                pt_vector3d_add(
                    pt_vector3d_mul(basis->forward, self->near_plane),
                    pt_vector3d_add(pt_vector3d_mul(basis->right, offset_x), pt_vector3d_mul(basis->up, offset_y))));
            return pt_ray_create(origin, basis->forward);
        }
        default:
            assert(false);
    }
    return (PT_Ray){0};
}

void pt_camera_reset_up(const PT_Camera* self, PT_CameraBasis* basis) {
    assert(self != NULL && basis != NULL);
    basis->right = pt_vector3d_unit(pt_vector3d_cross(basis->forward, self->world_up));
    basis->up = pt_vector3d_unit(pt_vector3d_cross(basis->right, basis->forward));
}

void pt_camera_move_forward(PT_Camera* self, const PT_CameraBasis* basis, double distance) {
    assert(self != NULL && basis != NULL);
    PT_Vector3D delta = pt_vector3d_mul(basis->forward, distance);
    self->ori = pt_vector3d_add(self->ori, delta);
    self->look_at = pt_vector3d_add(self->look_at, delta);
}

void pt_camera_move_right(PT_Camera* self, const PT_CameraBasis* basis, double distance) {
    assert(self != NULL && basis != NULL);
    PT_Vector3D delta = pt_vector3d_mul(basis->right, distance);
    self->ori = pt_vector3d_add(self->ori, delta);
    self->look_at = pt_vector3d_add(self->look_at, delta);
}

void pt_camera_move_up(PT_Camera* self, const PT_CameraBasis* basis, double distance) {
    assert(self != NULL && basis != NULL);
    PT_Vector3D delta = pt_vector3d_mul(basis->up, distance);
    self->ori = pt_vector3d_add(self->ori, delta);
    self->look_at = pt_vector3d_add(self->look_at, delta);
}

void pt_camera_rotate_yaw(PT_Camera* self, PT_CameraBasis* basis, double angle) {
    assert(self != NULL && basis != NULL);
    double rad = angle * PT_PI / 180.0;
    PT_Vector4D q = pt_vector4d_quaternion_from_axis_and_angle(self->world_up, rad);
    basis->forward = pt_vector3d_unit(pt_vector4d_quaternion_rotate(q, basis->forward));
    basis->right = pt_vector3d_unit(pt_vector3d_cross(basis->forward, basis->up));
    basis->up = pt_vector3d_unit(pt_vector3d_cross(basis->right, basis->forward));
    double len = pt_vector3d_norm(pt_vector3d_sub(self->ori, self->look_at));
    self->look_at = pt_vector3d_add(self->ori, pt_vector3d_mul(basis->forward, len));
}

void pt_camera_rotate_pitch(PT_Camera* self, PT_CameraBasis* basis, double angle) {
    assert(self != NULL && basis != NULL);
    double rad = angle * PT_PI / 180.0;
    PT_Vector4D q = pt_vector4d_quaternion_from_axis_and_angle(basis->right, rad);
    basis->forward = pt_vector3d_unit(pt_vector4d_quaternion_rotate(q, basis->forward));
    basis->up = pt_vector3d_unit(pt_vector4d_quaternion_rotate(q, basis->up));
    double len = pt_vector3d_norm(pt_vector3d_sub(self->ori, self->look_at));
    self->look_at = pt_vector3d_add(self->ori, pt_vector3d_mul(basis->forward, len));
}

void pt_camera_rotate_roll(PT_Camera* self, PT_CameraBasis* basis, double angle) {
    assert(self != NULL && basis != NULL);
    double rad = angle * PT_PI / 180.0;
    PT_Vector4D q = pt_vector4d_quaternion_from_axis_and_angle(basis->forward, rad);
    basis->right = pt_vector3d_unit(pt_vector4d_quaternion_rotate(q, basis->right));
    basis->up = pt_vector3d_unit(pt_vector4d_quaternion_rotate(q, basis->up));
    // double len = pt_vector3d_norm(pt_vector3d_sub(self->ori, self->look_at));
    // self->look_at = pt_vector3d_add(self->ori, pt_vector3d_mul(basis->forward, len));
}

PT_Matrix4D pt_camera_view_matrix(const PT_Camera* self, const PT_CameraBasis* basis) {
    assert(self != NULL && basis != NULL);
    double tx = -pt_vector3d_dot(basis->right, self->ori);
    double ty = -pt_vector3d_dot(basis->up, self->ori);
    double tz = pt_vector3d_dot(basis->forward, self->ori);
    double data[16] = {
        basis->right.x,    basis->right.y,    basis->right.z,    tx, basis->up.x, basis->up.y, basis->up.z, ty,
        -basis->forward.x, -basis->forward.y, -basis->forward.z, tz, 0.0,         0.0,         0.0,         1.0};
    return pt_matrix4d_from_array(data);
}

PT_Matrix4D pt_camera_projection_matrix(const PT_Camera* self) {
    assert(self != NULL);
    switch (self->kind) {
        case PT_PROJECTION_PERSPECTIVE: {
            double b = 1.0 / tan(self->vfov * 0.5 * PT_PI / 180.0);
            double a = b / self->aspect;
            double c = -(self->far_plane + self->near_plane) / (self->far_plane - self->near_plane);
            double d = -(2.0 * self->far_plane * self->near_plane) / (self->far_plane - self->near_plane);
            double data[16] = {a, 0.0, 0.0, 0.0, 0.0, b, 0.0, 0.0, 0.0, 0.0, c, d, 0.0, 0.0, -1.0, 0.0};
            return pt_matrix4d_from_array(data);
        }
        case PT_PROJECTION_ORTHOGONAL: {
            double b = 2.0 / self->ortho_h;
            double a = b / self->aspect;
            double c = -2.0 / (self->far_plane - self->near_plane);
            double d = -(self->far_plane + self->near_plane) / (self->far_plane - self->near_plane);
            double data[16] = {a, 0.0, 0.0, 0.0, 0.0, b, 0.0, 0.0, 0.0, 0.0, c, d, 0.0, 0.0, 0.0, 1.0};
            return pt_matrix4d_from_array(data);
        }
        default:
            assert(false);
    }
    return (PT_Matrix4D){0};
}
