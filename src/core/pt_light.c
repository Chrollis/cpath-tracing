#include "pt_light.h"
#include "pt_assert.h"
#include <math.h>

PT_Light pt_light_point_create(PT_Color color, double strength, PT_Vector3D coor, PT_Vector3D attenuation) {
    PT_ASSERT(strength >= 0.0);
    PT_ASSERT(attenuation.x > 0.0 && attenuation.y >= 0.0 && attenuation.z >= 0.0);
    PT_Light light = {0};
    light.color = color;
    light.kind = PT_LIGHT_POINT;
    light.strength = strength;
    light.as.point.coor = coor;
    light.as.point.attenuation = attenuation;
    return light;
}

PT_Light pt_light_parallel_create(PT_Color color, double strength, PT_Vector3D dir) {
    PT_ASSERT(strength >= 0.0);
    PT_ASSERT(pt_vector3d_norm(dir) > PT_EPS);
    PT_Light light = {0};
    light.color = color;
    light.kind = PT_LIGHT_PARALLEL;
    light.strength = strength;
    light.as.parallel.dir = pt_vector3d_unit(dir);
    return light;
}

static void pt_light_point_geometry(const PT_Light* self, PT_Vector3D point, PT_Vector3D* direction, double* distance) {
    PT_ASSERT(self != NULL && self->kind == PT_LIGHT_POINT);
    PT_Vector3D offset = pt_vector3d_sub(self->as.point.coor, point);
    double d = pt_vector3d_norm(offset);
    if (direction != NULL) {
        *direction = (d > PT_EPS) ? pt_vector3d_div(offset, d) : (PT_Vector3D){0.0, 0.0, 1.0};
    }
    if (distance != NULL) *distance = d;
}

static PT_Color pt_light_point_intensity_at_distance(const PT_Light* self, double d) {
    PT_ASSERT(self != NULL && self->kind == PT_LIGHT_POINT);
    PT_Color res = pt_color_mul(self->color, self->strength);
    if (self->strength == 0.0) return res;
    double att = self->as.point.attenuation.x + self->as.point.attenuation.y * d + self->as.point.attenuation.z * d * d;
    return pt_color_mul(res, 1.0 / att);
}

static PT_Ray pt_light_ray_toward(PT_Vector3D point, PT_Vector3D direction) {
    PT_Vector3D origin = pt_vector3d_add(point, pt_vector3d_mul(direction, PT_RAY_OFFSET));
    PT_Vector3D inv_dir = {1.0 / direction.x, 1.0 / direction.y, 1.0 / direction.z};
    return (PT_Ray){origin, direction, inv_dir};
}

PT_Vector3D pt_light_direction(const PT_Light* self, PT_Vector3D point) {
    PT_ASSERT(self != NULL);
    switch (self->kind) {
        case PT_LIGHT_POINT: {
            PT_Vector3D direction = {0};
            pt_light_point_geometry(self, point, &direction, NULL);
            return direction;
        }
        case PT_LIGHT_PARALLEL:
            return pt_vector3d_mul(self->as.parallel.dir, -1);
        default:
            PT_ASSERT(false);
    }
    return (PT_Vector3D){0.0, 0.0, 1.0};
}

double pt_light_distance(const PT_Light* self, PT_Vector3D point) {
    PT_ASSERT(self != NULL);
    switch (self->kind) {
        case PT_LIGHT_POINT: {
            double d = 0.0;
            pt_light_point_geometry(self, point, NULL, &d);
            return d;
        }
        case PT_LIGHT_PARALLEL:
            break;
        default:
            PT_ASSERT(false);
    }
    return INFINITY;
}

PT_Color pt_light_intensity(const PT_Light* self, PT_Vector3D point) {
    PT_ASSERT(self != NULL);
    PT_Color res = pt_color_mul(self->color, self->strength);
    if (self->strength == 0.0) return res;
    switch (self->kind) {
        case PT_LIGHT_POINT: {
            double d = 0.0;
            pt_light_point_geometry(self, point, NULL, &d);
            return pt_light_point_intensity_at_distance(self, d);
        }
        case PT_LIGHT_PARALLEL:
            break;
        default:
            PT_ASSERT(false);
    }
    return res;
}

PT_Ray pt_light_shadow_ray(const PT_Light* self, PT_Vector3D point) {
    PT_ASSERT(self != NULL);
    PT_Vector3D dir = pt_light_direction(self, point);
    return pt_light_ray_toward(point, dir);
}

PT_LightSample pt_light_sample(const PT_Light* self, PT_Vector3D point) {
    PT_ASSERT(self != NULL);
    PT_LightSample sample = {0};
    switch (self->kind) {
        case PT_LIGHT_POINT:
            pt_light_point_geometry(self, point, &sample.direction, &sample.distance);
            sample.intensity = pt_light_point_intensity_at_distance(self, sample.distance);
            break;
        case PT_LIGHT_PARALLEL:
            sample.direction = pt_vector3d_mul(self->as.parallel.dir, -1);
            sample.distance = INFINITY;
            sample.intensity = pt_color_mul(self->color, self->strength);
            break;
        default:
            PT_ASSERT(false);
    }
    sample.shadow_ray = pt_light_ray_toward(point, sample.direction);
    return sample;
}
