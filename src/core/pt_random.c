#include "pt_random.h"
#include "pt_assert.h"
#include <math.h>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#else
#include <pthread.h>
#include <time.h>
#endif

uint64_t pt_get_steady_time_ns(void) {
#ifdef _WIN32
    static LARGE_INTEGER freq;
    static int initialized = 0;
    if (!initialized) {
        QueryPerformanceFrequency(&freq);
        initialized = 1;
    }
    LARGE_INTEGER now;
    QueryPerformanceCounter(&now);
    return (uint64_t)((now.QuadPart * 1000000000ULL) / freq.QuadPart);
#else
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint64_t)ts.tv_sec * 1000000000ULL + (uint64_t)ts.tv_nsec;
#endif
}

uint64_t pt_get_thread_id_hash(void) {
#ifdef _WIN32
    return (uint64_t)GetCurrentThreadId();
#else
    pthread_t tid = pthread_self();
    return (uint64_t)(uintptr_t)tid;
#endif
}

PT_XorRng pt_xor_rng_from_seed(uint32_t seed) {
    PT_XorRng rng = {seed, 362436069u, 521288629u, 88675123u};
    return rng;
}

PT_XorRng pt_xor_rng_from_time_and_thread() {
    uint64_t t = pt_get_steady_time_ns() ^ pt_get_thread_id_hash();
    PT_XorRng rng = {(uint32_t)((t >> 32) ^ t), 362436069u, 521288629u, 88675123u};
    return rng;
}

static uint32_t pt_xor_rng_shift(PT_XorRng* rng) {
    PT_ASSERT(rng != NULL);
    uint32_t t = rng->x ^ (rng->x << 11);
    rng->x = rng->y;
    rng->y = rng->z;
    rng->z = rng->w;
    rng->w = rng->w ^ (rng->w >> 19) ^ t ^ (t >> 8);
    return rng->w;
}

double pt_xor_rng_rand(PT_XorRng* rng) {
    static double ratio = 1.0 / 4294967296;
    PT_ASSERT(rng != NULL);
    return pt_xor_rng_shift(rng) * ratio;
}

double pt_xor_rng_rand_range(PT_XorRng* rng, double mn, double mx) {
    PT_ASSERT(rng != NULL);
    return mn + (mx - mn) * pt_xor_rng_rand(rng);
}

PT_Vector3D pt_xor_rng_rand_in_unit_sphere(PT_XorRng* rng) {
    PT_ASSERT(rng != NULL);
    while (true) {
        PT_Vector3D p = {
            pt_xor_rng_rand_range(rng, -1.0, 1.0), pt_xor_rng_rand_range(rng, -1.0, 1.0),
            pt_xor_rng_rand_range(rng, -1.0, 1.0)};
        if (pt_vector3d_dot(p, p) < 1.0 - PT_EPS) {
            return p;
        }
    }
}

PT_Vector3D pt_xor_rng_rand_on_unit_sphere(PT_XorRng* rng) {
    PT_ASSERT(rng != NULL);
    return pt_vector3d_unit(pt_xor_rng_rand_in_unit_sphere(rng));
}

PT_Vector3D pt_xor_rng_rand_on_hemisphere(PT_XorRng* rng, PT_Vector3D normal) {
    PT_ASSERT(rng != NULL);
    PT_Vector3D p = pt_xor_rng_rand_on_unit_sphere(rng);
    return pt_vector3d_dot(p, normal) > PT_EPS ? p : pt_vector3d_mul(p, -1.0);
}

PT_Vector3D pt_xor_rng_rand_cosine_direction(PT_XorRng* rng, PT_Vector3D normal) {
    PT_ASSERT(rng != NULL);
    double r1 = pt_xor_rng_rand(rng);
    double r2 = pt_xor_rng_rand(rng);

    double phi = 2.0 * PT_PI * r1;
    double cos_theta = sqrt(r2);
    double sin_theta = sqrt(1.0 - r2);

    PT_Vector3D local = {
        sin_theta * cos(phi),
        sin_theta * sin(phi),
        cos_theta,
    };

    PT_Vector3D helper = fabs(normal.x) > 0.9 ? (PT_Vector3D){0.0, 1.0, 0.0} : (PT_Vector3D){1.0, 0.0, 0.0};
    PT_Vector3D tangent = pt_vector3d_unit(pt_vector3d_cross(helper, normal));
    PT_Vector3D bitangent = pt_vector3d_cross(normal, tangent);

    return pt_vector3d_unit(pt_vector3d_add(
        pt_vector3d_mul(tangent, local.x),
        pt_vector3d_add(pt_vector3d_mul(bitangent, local.y), pt_vector3d_mul(normal, local.z))));
}