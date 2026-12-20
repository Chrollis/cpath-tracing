#include "pt_camera.h"
#include "pt_assert.h"
#include <math.h>

PT_Ray pt_camera_get_ray(const PT_Camera* self, double u, double v) {
    PT_ASSERT(self != NULL);
    switch (self->kind) {
        case PT_PROJECTION_PERSPECTIVE: {
            double half_height = self->near_plane * tan(self->vfov * 0.5 * PT_PI / 180.0);
            double viewport_height = 2.0 * half_height;
            double viewport_width = self->aspect * viewport_height;
            double offset_x = (u - 0.5) * viewport_width;
            double offset_y = (0.5 - v) * viewport_height;
            PT_Vector3D dir = pt_vector3d_add(
                pt_vector3d_mul(self->forward, self->near_plane),
                pt_vector3d_add(pt_vector3d_mul(self->right, offset_x), pt_vector3d_mul(self->up, offset_y)));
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
                    pt_vector3d_mul(self->forward, self->near_plane),
                    pt_vector3d_add(pt_vector3d_mul(self->right, offset_x), pt_vector3d_mul(self->up, offset_y))));
            return pt_ray_create(origin, self->forward);
        }
        default:
            PT_ASSERT(false);
    }
    return (PT_Ray){0};
}

void pt_camera_reset_up(PT_Camera* self) {
    PT_ASSERT(self != NULL);
    self->forward = pt_vector3d_unit(pt_vector3d_sub(self->look_at, self->ori));
    self->right = pt_vector3d_unit(pt_vector3d_cross(self->forward, self->world_up));
    self->up = pt_vector3d_unit(pt_vector3d_cross(self->right, self->forward));
}

void pt_camera_move_forward(PT_Camera* self, double distance) {
    PT_ASSERT(self != NULL);
    PT_Vector3D delta = pt_vector3d_mul(self->forward, distance);
    self->ori = pt_vector3d_add(self->ori, delta);
    self->look_at = pt_vector3d_add(self->look_at, delta);
}

void pt_camera_move_right(PT_Camera* self, double distance) {
    PT_ASSERT(self != NULL);
    PT_Vector3D delta = pt_vector3d_mul(self->right, distance);
    self->ori = pt_vector3d_add(self->ori, delta);
    self->look_at = pt_vector3d_add(self->look_at, delta);
}

void pt_camera_move_up(PT_Camera* self, double distance) {
    PT_ASSERT(self != NULL);
    PT_Vector3D delta = pt_vector3d_mul(self->up, distance);
    self->ori = pt_vector3d_add(self->ori, delta);
    self->look_at = pt_vector3d_add(self->look_at, delta);
}

void pt_camera_move_vec(PT_Camera* self, PT_Vector3D vec) {
    PT_ASSERT(self != NULL);
    pt_camera_move_forward(self, vec.x);
    pt_camera_move_right(self, vec.y);
    pt_camera_move_up(self, vec.z);
}

void pt_camera_rotate_yaw(PT_Camera* self, double angle) {
    PT_ASSERT(self != NULL);
    double rad = angle * PT_PI / 180.0;
    PT_Vector4D q = pt_vector4d_quaternion_from_axis_and_angle(self->up, rad);
    self->forward = pt_vector3d_unit(pt_vector4d_quaternion_rotate(q, self->forward));
    self->right = pt_vector3d_unit(pt_vector4d_quaternion_rotate(q, self->right));
    double len = pt_vector3d_norm(pt_vector3d_sub(self->look_at, self->ori));
    self->look_at = pt_vector3d_add(self->ori, pt_vector3d_mul(self->forward, len));
}

void pt_camera_rotate_pitch(PT_Camera* self, double angle) {
    PT_ASSERT(self != NULL);
    double rad = angle * PT_PI / 180.0;
    PT_Vector4D q = pt_vector4d_quaternion_from_axis_and_angle(self->right, rad);
    self->forward = pt_vector3d_unit(pt_vector4d_quaternion_rotate(q, self->forward));
    self->up = pt_vector3d_unit(pt_vector4d_quaternion_rotate(q, self->up));
    double len = pt_vector3d_norm(pt_vector3d_sub(self->look_at, self->ori));
    self->look_at = pt_vector3d_add(self->ori, pt_vector3d_mul(self->forward, len));
}

void pt_camera_rotate_roll(PT_Camera* self, double angle) {
    PT_ASSERT(self != NULL);
    double rad = angle * PT_PI / 180.0;
    PT_Vector4D q = pt_vector4d_quaternion_from_axis_and_angle(self->forward, rad);
    self->right = pt_vector3d_unit(pt_vector4d_quaternion_rotate(q, self->right));
    self->up = pt_vector3d_unit(pt_vector4d_quaternion_rotate(q, self->up));
}

void pt_camera_rotate_vec(PT_Camera* self, PT_Vector3D vec) {
    PT_ASSERT(self != NULL);
    pt_camera_rotate_yaw(self, vec.x);
    pt_camera_rotate_pitch(self, vec.y);
    pt_camera_rotate_roll(self, vec.z);
}

PT_Matrix4D pt_camera_view_matrix(const PT_Camera* self) {
    PT_ASSERT(self != NULL);
    double tx = -pt_vector3d_dot(self->right, self->ori);
    double ty = -pt_vector3d_dot(self->up, self->ori);
    double tz = pt_vector3d_dot(self->forward, self->ori);
    double data[16] = {
        self->right.x,    self->right.y,    self->right.z,    tx, self->up.x, self->up.y, self->up.z, ty,
        -self->forward.x, -self->forward.y, -self->forward.z, tz, 0.0,      0.0,      0.0,      1.0};
    return pt_matrix4d_from_array(data);
}

PT_Matrix4D pt_camera_projection_matrix(const PT_Camera* self) {
    PT_ASSERT(self != NULL);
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
            PT_ASSERT(false);
    }
    return (PT_Matrix4D){0};
}
