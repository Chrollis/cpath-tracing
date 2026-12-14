#include "pt_random.h"
#include <math.h>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#else
#include <pthread.h>
#include <time.h>
#endif

uint64_t get_steady_time_ns(void) {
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

uint64_t get_thread_id_hash(void) {
#ifdef _WIN32
    return (uint64_t)GetCurrentThreadId();
#else
    pthread_t tid = pthread_self();
    return (uint64_t)(uintptr_t)tid;
#endif
}

XorRng xor_rng_from_seed(uint32_t seed) {
    XorRng rng = {seed, 362436069u, 521288629u, 88675123u};
    return rng;
}

XorRng xor_rng_from_time_and_thread() {
    uint64_t t = get_steady_time_ns() ^ get_thread_id_hash();
    XorRng rng = {(uint32_t)((t >> 32) ^ t), 362436069u, 521288629u, 88675123u};
    return rng;
}

static uint32_t xor_rng_shift(XorRng* rng) {
    uint32_t t = rng->x ^ (rng->x << 11);
    rng->x = rng->y;
    rng->y = rng->z;
    rng->z = rng->w;
    rng->w = rng->w ^ (rng->w >> 19) ^ t ^ (t >> 8);
    return rng->w;
}

double xor_rng_rand(XorRng* rng) {
    static double ratio = 1.0 / 4294967296;
    return xor_rng_shift(rng) * ratio;
}

double xor_rng_rand_range(XorRng* rng, double mn, double mx) {
    return mn + (mx - mn) * xor_rng_rand(rng);
}

Vector3D xor_rng_rand_in_unit_sphere(XorRng* rng) {
    while (true) {
        Vector3D p = {
            xor_rng_rand_range(rng, -1.0, 1.0), xor_rng_rand_range(rng, -1.0, 1.0), xor_rng_rand_range(rng, -1.0, 1.0)};
        if (vector3d_dot(p, p) < 1.0 - EPS) {
            return p;
        }
    }
}

Vector3D xor_rng_rand_on_unit_sphere(XorRng* rng) {
    return vector3d_unit(xor_rng_rand_in_unit_sphere(rng));
}

Vector3D xor_rng_rand_on_hemisphere(XorRng* rng, Vector3D normal) {
    Vector3D p = xor_rng_rand_on_unit_sphere(rng);
    return vector3d_dot(p, normal) > EPS ? p : vector3d_mul(p, -1.0);
}

Vector3D xor_rng_rand_cosine_direction(XorRng* rng) {
    double r1 = xor_rng_rand(rng), r2 = xor_rng_rand(rng);
    double phi = 2.0 * PI * r1;
    double cos_theta = sqrt(r2), sin_theta = sqrt(1.0 - r2);
    return (Vector3D){
        sin_theta * cos(phi),
        sin_theta * sin(phi),
        cos_theta,
    };
}