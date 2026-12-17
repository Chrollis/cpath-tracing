#include "pt_random.h"
#include "pt_shapes.h"
#include "pt_uss.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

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
    PT_Shape* const* slots,
    size_t slot_count,
    PT_Ray ray,
    double t_min,
    double t_max,
    PT_HitRecord* result
) {
    bool hit = false;
    double closest = t_max;
    for (size_t i = 0; i < slot_count; ++i) {
        const PT_Shape* shape = slots[i];
        if (shape == NULL) continue;
        PT_HitRecord candidate = {0};
        candidate.object_id = (PT_ObjectId)i;
        if (pt_shape_intersect(shape, ray, t_min, closest, &candidate)) {
            *result = candidate;
            closest = candidate.t;
            hit = true;
        }
    }
    return hit;
}

static bool linear_any_hit(
    PT_Shape* const* slots,
    size_t slot_count,
    PT_Ray ray,
    double t_min,
    double t_max
) {
    for (size_t i = 0; i < slot_count; ++i) {
        const PT_Shape* shape = slots[i];
        if (shape == NULL) continue;
        if (pt_shape_any_hit(shape, ray, t_min, t_max)) {
            return true;
        }
    }
    return false;
}

#define SLOT_COUNT 80

int main(void) {
    PT_Shape* slots[SLOT_COUNT] = {0};
    PT_XorRng rng = pt_xor_rng_from_seed(77);

    size_t filled = 0;
    for (size_t i = 0; i < SLOT_COUNT; ++i) {
        if (i % 5 == 2) continue;

        PT_Vector3D center = {
            pt_xor_rng_rand_range(&rng, -10.0, 10.0),
            pt_xor_rng_rand_range(&rng, -8.0, 8.0),
            pt_xor_rng_rand_range(&rng, -10.0, 10.0),
        };
        PT_Shape shape = pt_shape_sphere_create(
            pt_sphere_create(center, 0.7), (uint32_t)filled);
        PT_Shape* stored = (PT_Shape*)malloc(sizeof(PT_Shape));
        CHECK(stored != NULL);
        *stored = shape;
        slots[i] = stored;
        ++filled;
    }
    CHECK(filled == 64);

    PT_USS uss = pt_uss_create(slots, SLOT_COUNT, 6, 6, 6);
    CHECK(uss.cells != NULL);

    size_t hit_count = 0;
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
            slots, SLOT_COUNT, ray, PT_EPS, 100.0, &linear);
        bool accelerated_hit = pt_uss_intersect(
            &uss, slots, SLOT_COUNT, ray, PT_EPS, 100.0, &accelerated);

        CHECK(linear_hit == accelerated_hit);
        if (linear_hit) {
            ++hit_count;
            CHECK(fabs(linear.t - accelerated.t) < 1e-9);
            CHECK(linear.pbr_material_id == accelerated.pbr_material_id);
            CHECK(linear.object_id == accelerated.object_id);
        }

        CHECK(linear_any_hit(slots, SLOT_COUNT, ray, PT_EPS, 100.0) ==
              pt_uss_any_hit(&uss, slots, SLOT_COUNT, ray, PT_EPS, 100.0));
    }
    CHECK(hit_count > 0);

    pt_uss_destroy(&uss);
    for (size_t i = 0; i < SLOT_COUNT; ++i) {
        free(slots[i]);
    }
    return 0;
}
