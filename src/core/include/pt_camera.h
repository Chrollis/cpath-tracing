#ifndef PT_CAMERA_H
#define PT_CAMERA_H

#include "pt_geometry.h"
#include "pt_maths.h"

typedef enum PT_ProjectionKind {
    PT_PROJECTION_PERSPECTIVE,
    PT_PROJECTION_ORTHOGONAL,
} PT_ProjectionKind;

typedef struct PT_Camera {
    PT_ProjectionKind kind;
    uint32_t flags;
    PT_Vector3D ori, look_at;
    PT_Vector3D world_up;
    PT_Vector3D forward, right, up;
    double vfov, aspect, ortho_h;
    double near_plane, far_plane;
} PT_Camera;

PT_Ray pt_camera_get_ray(const PT_Camera* self, double u, double v);
void pt_camera_reset_up(PT_Camera* self);

void pt_camera_move_forward(PT_Camera* self, double distance);
void pt_camera_move_right(PT_Camera* self, double distance);
void pt_camera_move_up(PT_Camera* self, double distance);
void pt_camera_move_vec(PT_Camera* self, PT_Vector3D vec);

void pt_camera_rotate_yaw(PT_Camera* self, double angle);
void pt_camera_rotate_pitch(PT_Camera* self, double angle);
void pt_camera_rotate_roll(PT_Camera* self, double angle);
void pt_camera_rotate_vec(PT_Camera* self, PT_Vector3D vec);

PT_Matrix4D pt_camera_view_matrix(const PT_Camera* self);
PT_Matrix4D pt_camera_projection_matrix(const PT_Camera* self);
#endif  // PT_CAMERA_H
