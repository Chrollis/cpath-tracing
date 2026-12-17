#include "pt_light.h"
#include <assert.h>
#include <math.h>

PT_Light pt_light_point_create(PT_Color color, double strength, PT_Vector3D coor, PT_Vector3D attenuation) {
    assert(strength >= 0.0);
    assert(attenuation.x > 0.0 && attenuation.y >= 0.0 && attenuation.z >= 0.0);
    PT_Light light = {0};
    light.color = color;
    light.kind = PT_LIGHT_POINT;
    light.strength = strength;
    light.as.point.coor = coor;
    light.as.point.attenuation = attenuation;
    return light;
}

PT_Light pt_light_parallel_create(PT_Color color, double strength, PT_Vector3D dir) {
    assert(strength >= 0.0);
    assert(pt_vector3d_norm(dir) > PT_EPS);
    PT_Light light = {0};
    light.color = color;
    light.kind = PT_LIGHT_PARALLEL;
    light.strength = strength;
    light.as.parallel.dir = pt_vector3d_unit(dir);
    return light;
}

PT_Vector3D pt_light_direction(const PT_Light* self, PT_Vector3D point) {
    assert(self != NULL);
    switch (self->kind) {
        case PT_LIGHT_POINT: {
            PT_Vector3D dir = pt_vector3d_sub(self->as.point.coor, point);
            if (pt_vector3d_norm(dir) > PT_EPS) return pt_vector3d_unit(dir);
            break;
        }
        case PT_LIGHT_PARALLEL:
            return self->as.parallel.dir;
        default:
            assert(false);
    }
    return (PT_Vector3D){0.0, 0.0, 1.0};
}

double pt_light_distance(const PT_Light* self, PT_Vector3D point) {
    assert(self != NULL);
    switch (self->kind) {
        case PT_LIGHT_POINT:
            return pt_vector3d_norm(pt_vector3d_sub(self->as.point.coor, point));
        case PT_LIGHT_PARALLEL:
            break;
        default:
            assert(false);
    }
    return INFINITY;
}

PT_Color pt_light_intensity(const PT_Light* self, PT_Vector3D point) {
    assert(self != NULL);
    PT_Color res = pt_color_scale(self->color, self->strength);
    if (self->strength == 0.0) return res;
    switch (self->kind) {
        case PT_LIGHT_POINT: {
            double d = pt_light_distance(self, point);
            double att =
                self->as.point.attenuation.x + self->as.point.attenuation.y * d + self->as.point.attenuation.z * d * d;
            res = pt_color_scale(res, 1.0 / att);
            break;
        }
        case PT_LIGHT_PARALLEL:
            break;
        default:
            assert(false);
    }
    return res;
}

PT_Ray pt_light_shadow_ray(const PT_Light* self, PT_Vector3D point) {
    assert(self != NULL);
    PT_Vector3D dir = pt_light_direction(self, point);
    return pt_ray_offset_create(point, dir, PT_RAY_OFFSET);
}
