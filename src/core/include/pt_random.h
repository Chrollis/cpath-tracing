#ifndef PT_RANDOM_H
#define PT_RANDOM_H

#include <stdint.h>
#include "pt_maths.h"

typedef struct PT_XorRng {
    uint32_t x;
    uint32_t y;
    uint32_t z;
    uint32_t w;
} PT_XorRng;

uint64_t pt_get_steady_time_ns(void);
uint64_t pt_get_thread_id_hash(void);

PT_XorRng pt_xor_rng_from_seed(uint32_t seed);
PT_XorRng pt_xor_rng_from_time_and_thread();

double pt_xor_rng_rand(PT_XorRng* rng);  // [0,1]
double pt_xor_rng_rand_range(PT_XorRng* rng, double mn, double mx);

PT_Vector3D pt_xor_rng_rand_in_unit_sphere(PT_XorRng* rng);
PT_Vector3D pt_xor_rng_rand_on_unit_sphere(PT_XorRng* rng);
PT_Vector3D pt_xor_rng_rand_on_hemisphere(PT_XorRng* rng, PT_Vector3D normal);
PT_Vector3D pt_xor_rng_rand_cosine_direction(PT_XorRng* rng, PT_Vector3D normal);

#endif  // PT_RANDOM_H
