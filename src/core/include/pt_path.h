#ifndef PT_PATH_H
#define PT_PATH_H

#include "pt_assets.h"
#include "pt_geometry.h"
#include "pt_random.h"
#include "pt_scene.h"

// Clamp discrete-light direct highlights before accumulation to suppress GGX fireflies.
#define PT_PATH_DIRECT_CLAMP 4.0

PT_Color pt_environment_sample(PT_Vector3D dir);

void pt_path_init_medium(
    const PT_Scene* scene, const PT_AssetLib* assets, PT_Ray ray, PT_MediumStack* medium);

PT_Color pt_path_trace_ray(
    const PT_Scene* scene,
    const PT_AssetLib* assets,
    PT_Ray ray,
    PT_XorRng* rng,
    PT_MediumStack* medium,
    int min_depth,
    int max_depth,
    bool enable_shadows);

#endif  // PT_PATH_H
