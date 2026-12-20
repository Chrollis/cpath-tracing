#include "demo.h"
#include "pt_assert.h"
#include <math.h>

PT_AssetLib DEMO_ASSETS;
PT_Scene DEMO_SCENE;
PT_Camera DEMO_CAMERA;

static bool demo_initialized = false;

// Custom textures are baked over [0,1]^2 and sampled with repeat, so every frequency is in whole cycles per UV unit.
typedef struct DemoCheckerParams {
    int frequency;  // Even, so checker parity is unchanged after adding 1 to u or v.
    double offset_u, offset_v;
    PT_Color color_a, color_b;
} DemoCheckerParams;

typedef struct DemoStripeParams {
    int frequency_u, frequency_v;
    double offset;
    PT_Color color_a, color_b;
} DemoStripeParams;

typedef struct DemoNormalParams {
    int frequency;
    double phase_u, phase_v;
    double amplitude;
} DemoNormalParams;

typedef struct DemoImrtParams {
    int frequency_u, frequency_v;
    double phase;
    double roughness_min;
} DemoImrtParams;

static DemoCheckerParams demo_checker_params;
static DemoStripeParams demo_stripe_params;
static DemoNormalParams demo_normal_params;
static DemoImrtParams demo_imrt_params;

static PT_Color demo_random_color(PT_XorRng* rng, double mn, double mx) {
    PT_ASSERT(rng != NULL && mn <= mx);
    return (PT_Color){
        pt_xor_rng_rand_range(rng, mn, mx),
        pt_xor_rng_rand_range(rng, mn, mx),
        pt_xor_rng_rand_range(rng, mn, mx),
    };
}

static int demo_random_int(PT_XorRng* rng, int mn, int mx) {
    PT_ASSERT(rng != NULL && mn <= mx);
    return mn + (int)floor(pt_xor_rng_rand(rng) * (double)(mx - mn + 1));
}

static PT_ColorSample demo_checker_sample(const void* params, double u, double v) {
    PT_ASSERT(params != NULL);
    const DemoCheckerParams* p = (const DemoCheckerParams*)params;
    int iu = (int)floor(u * p->frequency + p->offset_u);
    int iv = (int)floor(v * p->frequency + p->offset_v);
    bool odd = ((iu + iv) % 2) != 0;
    return (PT_ColorSample){odd ? p->color_a : p->color_b, 1.0};
}

static PT_ColorSample demo_stripe_sample(const void* params, double u, double v) {
    PT_ASSERT(params != NULL);
    const DemoStripeParams* p = (const DemoStripeParams*)params;
    double phase = (u * p->frequency_u + v * p->frequency_v + p->offset) * 2.0 * PT_PI;
    double t = pt_clamp(0.5 + 0.5 * sin(phase), 0.0, 1.0);
    return (PT_ColorSample){pt_color_lerp(p->color_a, p->color_b, t), 1.0};
}

static PT_ColorSample demo_normal_sample(const void* params, double u, double v) {
    PT_ASSERT(params != NULL);
    const DemoNormalParams* p = (const DemoNormalParams*)params;
    double nx = sin((u * p->frequency + p->phase_u) * 2.0 * PT_PI) * p->amplitude;
    double ny = cos((v * p->frequency + p->phase_v) * 2.0 * PT_PI) * p->amplitude;
    return (PT_ColorSample){
        (PT_Color){
            pt_clamp(0.5 + 0.5 * nx, 0.0, 1.0),
            pt_clamp(0.5 + 0.5 * ny, 0.0, 1.0),
            1.0,
        },
        1.0,
    };
}

static PT_ColorSample demo_imrt_sample(const void* params, double u, double v) {
    PT_ASSERT(params != NULL);
    const DemoImrtParams* p = (const DemoImrtParams*)params;
    double phase = (u * p->frequency_u + v * p->frequency_v + p->phase) * 2.0 * PT_PI;
    double wave = 0.5 + 0.5 * sin(phase);
    double roughness_scale = pt_clamp(p->roughness_min + (1.0 - p->roughness_min) * wave, 0.0, 1.0);
    return (PT_ColorSample){(PT_Color){1.0, 1.0, roughness_scale}, 1.0};
}

static PT_PBRMaterial demo_material_base(void) {
    PT_PBRMaterial material = {0};
    material.opacity = 1.0;
    material.properties.ior = 1.5;
    material.properties.roughness = 0.5;
    material.color_texture_id = PT_OBJECT_ID_INVALID;
    material.normal_texture_id = PT_OBJECT_ID_INVALID;
    material.emission_texture_id = PT_OBJECT_ID_INVALID;
    material.at_texture_id = PT_OBJECT_ID_INVALID;
    material.imrt_texture_id = PT_OBJECT_ID_INVALID;
    return material;
}

static PT_Texture demo_custom_texture(PT_ColorSample (*sample)(const void*, double, double), const void* params) {
    PT_Texture texture = {0};
    texture.kind = PT_TEXTURE_CUSTOM;
    texture.as.custom.sample = sample;
    texture.as.custom.params = params;
    return texture;
}

static PT_ObjectId demo_add_texture(const PT_Texture* texture) {
    PT_ObjectId id = pt_asset_lib_add_texture(&DEMO_ASSETS, texture);
    PT_ASSERT(id != PT_OBJECT_ID_INVALID);
    return id;
}

static PT_ObjectId demo_add_color_texture(const PT_Texture* texture) {
    PT_ColorTexture color_texture = {0};
    color_texture.data = *texture;
    color_texture.color_space = PT_COLOR_SPACE_LINEAR;
    PT_ObjectId id = pt_asset_lib_add_color_texture(&DEMO_ASSETS, &color_texture);
    PT_ASSERT(id != PT_OBJECT_ID_INVALID);
    return id;
}

static PT_ObjectId demo_add_normal_texture(const PT_Texture* texture, double strength) {
    PT_NormalTexture normal_texture = {0};
    normal_texture.data = *texture;
    normal_texture.strength = strength;
    PT_ObjectId id = pt_asset_lib_add_normal_texture(&DEMO_ASSETS, &normal_texture);
    PT_ASSERT(id != PT_OBJECT_ID_INVALID);
    return id;
}

static PT_ObjectId demo_add_material(const PT_PBRMaterial* material) {
    PT_ObjectId id = pt_asset_lib_add_material(&DEMO_ASSETS, material);
    PT_ASSERT(id != PT_OBJECT_ID_INVALID);
    return id;
}

static PT_ObjectId demo_add_shape(const PT_Shape* shape) {
    PT_ObjectId id = pt_scene_add_shape(&DEMO_SCENE, shape);
    PT_ASSERT(id != PT_OBJECT_ID_INVALID);
    return id;
}

static bool demo_sphere_overlaps_existing(PT_Vector3D center, double radius) {
    for (int i = 0; i < PT_SCENE_BOUNDED_SHAPE_MAX_SIZE; ++i) {
        const PT_Shape* existing = pt_scene_get_shape(&DEMO_SCENE, i);
        if (existing == NULL || existing->kind != PT_SHAPE_SPHERE) continue;
        PT_Vector3D delta = pt_vector3d_sub(existing->as.sphere.center, center);
        double radius_sum = existing->as.sphere.radius + radius;
        if (pt_vector3d_dot(delta, delta) <= radius_sum * radius_sum) return true;
    }
    return false;
}

static void demo_add_sphere(PT_Vector3D center, double radius, PT_ObjectId material_id, bool solid) {
    bool overlaps = demo_sphere_overlaps_existing(center, radius);
    PT_ASSERT(!overlaps);
    (void)overlaps;
    PT_Shape shape = pt_shape_sphere_create(pt_sphere_create(center, radius), material_id);
    if (solid) shape.flags |= PT_SHAPE_FLAG_SOLID;
    demo_add_shape(&shape);
}

void demo_destroy_assets_and_scene(void) {
    if (!demo_initialized) return;
    pt_scene_destroy(&DEMO_SCENE);
    pt_asset_lib_destroy(&DEMO_ASSETS);
    DEMO_CAMERA = (PT_Camera){0};
    demo_initialized = false;
}

void demo_create_programmatic_assets_and_scene_randomly(uint32_t seed) {
    demo_destroy_assets_and_scene();

    PT_XorRng rng = pt_xor_rng_from_seed(seed);
    DEMO_ASSETS = pt_asset_lib_create();
    DEMO_SCENE =
        pt_scene_create(PT_SCENE_USS, (PT_SceneAccelParams){.bvh_leaf_size = 2, .uss_nx = 4, .uss_ny = 4, .uss_nz = 4});

    demo_checker_params.frequency = 2 * demo_random_int(&rng, 1, 2);
    demo_checker_params.offset_u = pt_xor_rng_rand_range(&rng, 0.0, 1.0);
    demo_checker_params.offset_v = pt_xor_rng_rand_range(&rng, 0.0, 1.0);
    demo_checker_params.color_a = demo_random_color(&rng, 0.15, 0.45);
    demo_checker_params.color_b = demo_random_color(&rng, 0.60, 0.95);

    demo_stripe_params.frequency_u = demo_random_int(&rng, 2, 5);
    demo_stripe_params.frequency_v = demo_random_int(&rng, 1, 2);
    demo_stripe_params.offset = pt_xor_rng_rand_range(&rng, 0.0, 1.0);
    demo_stripe_params.color_a = demo_random_color(&rng, 0.18, 0.50);
    demo_stripe_params.color_b = demo_random_color(&rng, 0.60, 0.95);

    demo_normal_params.frequency = demo_random_int(&rng, 2, 3);
    demo_normal_params.phase_u = pt_xor_rng_rand_range(&rng, 0.0, 1.0);
    demo_normal_params.phase_v = pt_xor_rng_rand_range(&rng, 0.0, 1.0);
    demo_normal_params.amplitude = pt_xor_rng_rand_range(&rng, 0.25, 0.45);

    demo_imrt_params.frequency_u = demo_random_int(&rng, 1, 3);
    demo_imrt_params.frequency_v = demo_random_int(&rng, 1, 2);
    demo_imrt_params.phase = pt_xor_rng_rand_range(&rng, 0.0, 1.0);
    demo_imrt_params.roughness_min = pt_xor_rng_rand_range(&rng, 0.35, 0.65);

    PT_Texture checker_texture = demo_custom_texture(demo_checker_sample, &demo_checker_params);
    PT_Texture stripe_texture = demo_custom_texture(demo_stripe_sample, &demo_stripe_params);
    PT_Texture normal_texture = demo_custom_texture(demo_normal_sample, &demo_normal_params);
    PT_Texture imrt_texture = demo_custom_texture(demo_imrt_sample, &demo_imrt_params);

    PT_ObjectId checker_texture_id = demo_add_color_texture(&checker_texture);
    PT_ObjectId stripe_texture_id = demo_add_color_texture(&stripe_texture);
    PT_ObjectId normal_texture_id = demo_add_normal_texture(&normal_texture, 0.8);
    PT_ObjectId imrt_texture_id = demo_add_texture(&imrt_texture);

    PT_PBRMaterial floor_material = demo_material_base();
    floor_material.base_color = PT_COLOR_WHITE;
    floor_material.color_texture_id = checker_texture_id;
    floor_material.normal_texture_id = normal_texture_id;
    floor_material.imrt_texture_id = imrt_texture_id;
    floor_material.properties.roughness = pt_xor_rng_rand_range(&rng, 0.55, 0.85);
    PT_ObjectId floor_material_id = demo_add_material(&floor_material);

    PT_PBRMaterial diffuse_material = demo_material_base();
    diffuse_material.base_color = PT_COLOR_WHITE;
    diffuse_material.color_texture_id = stripe_texture_id;
    diffuse_material.imrt_texture_id = imrt_texture_id;
    diffuse_material.properties.roughness = pt_xor_rng_rand_range(&rng, 0.45, 0.75);
    PT_ObjectId diffuse_material_id = demo_add_material(&diffuse_material);

    PT_PBRMaterial metal_material = demo_material_base();
    metal_material.base_color = demo_random_color(&rng, 0.55, 0.95);
    metal_material.imrt_texture_id = imrt_texture_id;
    metal_material.properties.metallic = 1.0;
    metal_material.properties.roughness = pt_xor_rng_rand_range(&rng, 0.10, 0.25);
    PT_ObjectId metal_material_id = demo_add_material(&metal_material);

    PT_PBRMaterial glass_material = demo_material_base();
    glass_material.base_color = (PT_Color){
        pt_xor_rng_rand_range(&rng, 0.82, 0.95),
        pt_xor_rng_rand_range(&rng, 0.88, 0.99),
        pt_xor_rng_rand_range(&rng, 0.96, 1.0),
    };
    glass_material.imrt_texture_id = imrt_texture_id;
    glass_material.properties.transmission = 1.0;
    glass_material.properties.ior = pt_xor_rng_rand_range(&rng, 1.42, 1.65);
    glass_material.properties.roughness = pt_xor_rng_rand_range(&rng, 0.04, 0.15);
    PT_ObjectId glass_material_id = demo_add_material(&glass_material);

    PT_PBRMaterial emission_material = demo_material_base();
    emission_material.base_color = PT_COLOR_BLACK;
    emission_material.emission_color = (PT_Color){
        1.0,
        pt_xor_rng_rand_range(&rng, 0.35, 0.65),
        pt_xor_rng_rand_range(&rng, 0.10, 0.30),
    };
    emission_material.emission_strength = pt_xor_rng_rand_range(&rng, 4.0, 7.0);
    PT_ObjectId emission_material_id = demo_add_material(&emission_material);

    PT_Plane ground = pt_plane_create(
        (PT_Vector3D){0.0, -1.0, 0.0}, (PT_Vector3D){1.0, 0.0, 0.0}, (PT_Vector3D){0.0, 0.0, -1.0}, 1.0, 1.0);
    PT_Shape ground_shape = pt_shape_plane_create(ground, floor_material_id);
    demo_add_shape(&ground_shape);

    demo_add_sphere(
        (PT_Vector3D){
            -1.8 + pt_xor_rng_rand_range(&rng, -0.15, 0.15),
            0.0,
            pt_xor_rng_rand_range(&rng, -0.15, 0.15),
        },
        1.0, diffuse_material_id, false);

    demo_add_sphere(
        (PT_Vector3D){
            0.3 + pt_xor_rng_rand_range(&rng, -0.15, 0.15),
            -0.25,
            0.75 + pt_xor_rng_rand_range(&rng, -0.15, 0.15),
        },
        0.75, metal_material_id, false);

    demo_add_sphere(
        (PT_Vector3D){
            2.4 + pt_xor_rng_rand_range(&rng, -0.15, 0.15),
            -0.05,
            -0.2 + pt_xor_rng_rand_range(&rng, -0.15, 0.15),
        },
        0.95, glass_material_id, true);

    demo_add_sphere(
        (PT_Vector3D){
            -2.4 + pt_xor_rng_rand_range(&rng, -0.2, 0.2),
            2.1 + pt_xor_rng_rand_range(&rng, -0.2, 0.2),
            -1.2 + pt_xor_rng_rand_range(&rng, -0.2, 0.2),
        },
        0.28, emission_material_id, false);

    PT_Triangle triangle = pt_triangle_create(
        (PT_Vector3D){2.45, 0.15, -1.75}, (PT_Vector3D){3.35, 0.45, -2.15}, (PT_Vector3D){2.70, 1.25, -1.95},
        (PT_Vector2D){0.0, 0.0}, (PT_Vector2D){1.0, 0.0}, (PT_Vector2D){0.5, 1.0});
    PT_Shape triangle_shape = pt_shape_triangle_create(triangle, diffuse_material_id);
    demo_add_shape(&triangle_shape);

    PT_Light sun = pt_light_parallel_create(
        (PT_Color){1.0, 0.94, 0.85}, pt_xor_rng_rand_range(&rng, 1.5, 2.5), (PT_Vector3D){-0.4, -1.0, -0.3});
    PT_ASSERT(pt_scene_add_light(&DEMO_SCENE, &sun) != PT_OBJECT_ID_INVALID);

    PT_Light fill = pt_light_point_create(
        (PT_Color){0.55, 0.70, 1.0}, pt_xor_rng_rand_range(&rng, 3.0, 6.0), (PT_Vector3D){2.8, 2.8, 2.2},
        (PT_Vector3D){1.0, 0.05, 0.02});
    PT_ASSERT(pt_scene_add_light(&DEMO_SCENE, &fill) != PT_OBJECT_ID_INVALID);

    pt_scene_rebuild(&DEMO_SCENE);

    DEMO_CAMERA = (PT_Camera){
        .kind = PT_PROJECTION_PERSPECTIVE,
        .ori = {3.4, 2.6, 7.0},
        .look_at = {0.0, 0.45, 0.0},
        .world_up = {0.0, 1.0, 0.0},
        .vfov = 42.0,
        .aspect = 16.0 / 9.0,
        .ortho_h = 4.0,
        .near_plane = 0.1,
        .far_plane = 100.0,
    };
    pt_camera_reset_up(&DEMO_CAMERA);
    demo_initialized = true;
}
