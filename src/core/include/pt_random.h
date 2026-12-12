#ifndef PT_RANDOM_H
#define PT_RANDOM_H

#include <stdint.h>
#include "pt_maths.h"

typedef struct {
    uint32_t x;
    uint32_t y;
    uint32_t z;
    uint32_t w;
} XorRng;

uint64_t get_steady_time_ns(void);
uint64_t get_thread_id_hash(void);

XorRng xor_rng_from_seed(uint32_t seed);
XorRng xor_rng_from_time_and_thread();

double xor_rng_rand(XorRng* rng);  // [0,1]
double xor_rng_rand_range(XorRng* rng, double mn, double mx);

Vector3D xor_rng_rand_in_unit_sphere(XorRng* rng);
Vector3D xor_rng_rand_on_unit_sphere(XorRng* rng);
Vector3D xor_rng_rand_on_hemisphere(XorRng* rng, Vector3D normal);
Vector3D xor_rng_rand_cosine_direction(XorRng* rng);

#endif  // PT_RANDOM_H