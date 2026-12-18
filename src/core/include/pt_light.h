#ifndef PT_LIGHT_H
#define PT_LIGHT_H

#include "pt_color.h"
#include "pt_geometry.h"
#include "pt_maths.h"

typedef enum PT_LightKind {
    PT_LIGHT_POINT,
    PT_LIGHT_PARALLEL,
} PT_LightKind;

typedef struct PT_Light {
    PT_LightKind kind;
    PT_Color color;
    double strength;
    union PT_LightUnion {
        struct PT_PointParams {
            PT_Vector3D coor;
            PT_Vector3D attenuation;  // [Kc, Kl, Kq], Kc > 0 and Kl, Kq >= 0
        } point;
        struct PT_ParallelParams {
            PT_Vector3D dir;
        } parallel;
    } as;
} PT_Light;

PT_Light pt_light_point_create(PT_Color color, double strength, PT_Vector3D coor, PT_Vector3D attenuation);
PT_Light pt_light_parallel_create(PT_Color color, double strength, PT_Vector3D dir);

PT_Vector3D pt_light_direction(const PT_Light* self, PT_Vector3D point);
double pt_light_distance(const PT_Light* self, PT_Vector3D point);
PT_Color pt_light_intensity(const PT_Light* self, PT_Vector3D point);
PT_Ray pt_light_shadow_ray(const PT_Light* self, PT_Vector3D point);

typedef struct PT_LightSample {
    PT_Vector3D direction;
    double distance;
    PT_Color intensity;
    PT_Ray shadow_ray;
} PT_LightSample;

PT_LightSample pt_light_sample(const PT_Light* self, PT_Vector3D point);

#endif  // PT_LIGHT_H
