#include "pt_random.h"
#include "pt_shapes.h"
#include "pt_uss.h"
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

static PT_Vector3D normalize3(PT_Vector3D vector) {
    double length = sqrt(pt_vector3d_dot(vector, vector));
    return pt_vector3d_div(vector, length);
}

static bool linear_intersect(
    PT_List* objects,
    PT_Ray ray,
    double t_min,
    double t_max,
    PT_HitRecord* result
) {
    bool hit = false;
    double closest = t_max;
    for (size_t i = 0; i < objects->size; ++i) {
        PT_HitRecord candidate = {0};
        if (pt_shape_intersect(
                (PT_Shape*)pt_list_get(objects, i),
                ray,
                t_min,
                closest,
                &candidate)) {
            *result = candidate;
            closest = candidate.t;
            hit = true;
        }
    }
    return hit;
}

static bool linear_any_hit(
    PT_List* objects,
    PT_Ray ray,
    double t_min,
    double t_max
) {
    for (size_t i = 0; i < objects->size; ++i) {
        if (pt_shape_any_hit(
                (PT_Shape*)pt_list_get(objects, i),
                ray,
                t_min,
                t_max)) {
            return true;
        }
    }
    return false;
}

int main(void) {
    PT_List objects = pt_list_create(0, NULL, sizeof(PT_Shape));
    PT_XorRng rng = pt_xor_rng_from_seed(77);

    for (uint32_t i = 0; i < 64; ++i) {
        PT_Vector3D center = {
            pt_xor_rng_rand_range(&rng, -10.0, 10.0),
            pt_xor_rng_rand_range(&rng, -8.0, 8.0),
            pt_xor_rng_rand_range(&rng, -10.0, 10.0),
        };
        PT_Shape shape = pt_shape_sphere_create(
            pt_sphere_create(center, 0.7), i);
        pt_list_push_back(&objects, &shape);
    }

    PT_USS uss = pt_uss_create(&objects, 6, 6, 6);
    CHECK(uss.cells != NULL);

    for (int i = 0; i < 1000; ++i) {
        PT_Vector3D direction = normalize3((PT_Vector3D){
            pt_xor_rng_rand_range(&rng, -1.0, 1.0),
            pt_xor_rng_rand_range(&rng, -1.0, 1.0),
            pt_xor_rng_rand_range(&rng, -1.0, 1.0),
        });
        PT_Ray ray = pt_ray_create((PT_Vector3D){0.0, 0.0, 20.0}, direction);

        PT_HitRecord linear = {0};
        PT_HitRecord accelerated = {0};
        bool linear_hit = linear_intersect(
            &objects, ray, PT_EPS, 100.0, &linear);
        bool accelerated_hit = pt_uss_intersect(
            &uss, &objects, ray, PT_EPS, 100.0, &accelerated);

        CHECK(linear_hit == accelerated_hit);
        if (linear_hit) {
            CHECK(fabs(linear.t - accelerated.t) < 1e-9);
        }

        CHECK(linear_any_hit(&objects, ray, PT_EPS, 100.0) ==
              pt_uss_any_hit(&uss, &objects, ray, PT_EPS, 100.0));
    }

    pt_uss_destroy(&uss);
    pt_list_destroy(&objects);
    return 0;
}
