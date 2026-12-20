#include "pt_medium.h"
#include "pt_assets.h"
#include "pt_path.h"
#include "pt_scene.h"
#include "pt_shapes.h"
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

static bool near(double a, double b) {
    return fabs(a - b) < 1e-9;
}

static bool color_near(PT_Color a, PT_Color b) {
    return near(a.r, b.r) && near(a.g, b.g) && near(a.b, b.b);
}

static bool color_finite(PT_Color c) {
    return isfinite(c.r) && isfinite(c.g) && isfinite(c.b);
}

static PT_PBRMaterial medium_material(double ior) {
    PT_PBRMaterial material = {0};
    material.base_color = PT_COLOR_WHITE;
    material.opacity = 1.0;
    material.properties.ior = ior;
    material.properties.roughness = 0.5;
    material.color_texture_id = PT_OBJECT_ID_INVALID;
    material.normal_texture_id = PT_OBJECT_ID_INVALID;
    material.emission_texture_id = PT_OBJECT_ID_INVALID;
    material.at_texture_id = PT_OBJECT_ID_INVALID;
    material.imrt_texture_id = PT_OBJECT_ID_INVALID;
    return material;
}

static int test_medium_initialization(void) {
    PT_AssetLib assets = pt_asset_lib_create();
    PT_Scene scene = pt_scene_create(PT_SCENE_BVH, (PT_SceneAccelParams){1, 0, 0, 0});

    PT_PBRMaterial outer_material = medium_material(1.5);
    PT_ObjectId outer_material_id = pt_asset_lib_add_material(&assets, &outer_material);
    CHECK(outer_material_id == 0);

    PT_Shape outer = pt_shape_sphere_create(
        pt_sphere_create((PT_Vector3D){0.0, 0.0, 0.0}, 1.0), outer_material_id);
    outer.flags |= PT_SHAPE_FLAG_SOLID;
    PT_ObjectId outer_shape_id = pt_scene_add_shape(&scene, &outer);
    CHECK(outer_shape_id == 0);
    pt_scene_rebuild(&scene);

    PT_MediumStack stack = pt_medium_stack_create(4);
    PT_Ray inside_ray =
        pt_ray_create((PT_Vector3D){0.0, 0.0, 0.0}, (PT_Vector3D){0.0, 0.0, -1.0});
    pt_path_init_medium(&scene, &assets, inside_ray, &stack);
    CHECK(pt_medium_stack_size(&stack) == 1);
    PT_MediumEntry top = pt_medium_stack_top(&stack);
    CHECK(top.object_id == outer_shape_id && near(top.ior, 1.5));
    PT_XorRng rng = pt_xor_rng_from_seed(12345u);
    PT_Color traced =
        pt_path_trace_ray(&scene, &assets, inside_ray, &rng, &stack, 0, 8, true);
    CHECK(color_finite(traced));

    PT_Ray outside_ray =
        pt_ray_create((PT_Vector3D){0.0, 0.0, 2.0}, (PT_Vector3D){0.0, 0.0, -1.0});
    pt_path_init_medium(&scene, &assets, outside_ray, &stack);
    CHECK(pt_medium_stack_empty(&stack));

    PT_PBRMaterial inner_material = medium_material(1.7);
    PT_ObjectId inner_material_id = pt_asset_lib_add_material(&assets, &inner_material);
    CHECK(inner_material_id == 1);
    PT_Shape inner = pt_shape_sphere_create(
        pt_sphere_create((PT_Vector3D){0.0, 0.0, 0.0}, 0.5), inner_material_id);
    inner.flags |= PT_SHAPE_FLAG_SOLID;
    PT_ObjectId inner_shape_id = pt_scene_add_shape(&scene, &inner);
    CHECK(inner_shape_id == 1);
    pt_scene_rebuild(&scene);

    pt_path_init_medium(&scene, &assets, inside_ray, &stack);
    CHECK(pt_medium_stack_size(&stack) == 2);
    top = pt_medium_stack_top(&stack);
    CHECK(top.object_id == inner_shape_id && near(top.ior, 1.7));
    PT_MediumEntry below = pt_medium_stack_below_top(&stack);
    CHECK(below.object_id == outer_shape_id && near(below.ior, 1.5));

    pt_path_init_medium(&scene, &assets, outside_ray, &stack);
    CHECK(pt_medium_stack_empty(&stack));

    pt_medium_stack_destroy(&stack);
    pt_scene_destroy(&scene);
    pt_asset_lib_destroy(&assets);
    return 0;
}

int main(void) {
    PT_Color white_absorption =
        pt_medium_absorption_from_base_color((PT_Color){1.0, 1.0, 1.0});
    CHECK(color_near(white_absorption, PT_COLOR_BLACK));

    PT_Color base = {0.5, 0.25, 0.1};
    PT_Color absorption = pt_medium_absorption_from_base_color(base);
    CHECK(near(absorption.r, -log(0.5)));
    CHECK(near(absorption.g, -log(0.25)));
    CHECK(near(absorption.b, -log(0.1)));
    CHECK(color_finite(absorption));

    PT_Color unit_transmittance = pt_medium_transmittance(absorption, 1.0);
    CHECK(color_near(unit_transmittance, base));
    CHECK(color_near(pt_medium_transmittance(absorption, 0.0), PT_COLOR_WHITE));

    PT_Color double_transmittance = pt_medium_transmittance(absorption, 2.0);
    CHECK(near(double_transmittance.r, base.r * base.r));
    CHECK(near(double_transmittance.g, base.g * base.g));
    CHECK(near(double_transmittance.b, base.b * base.b));

    PT_Color black_absorption =
        pt_medium_absorption_from_base_color((PT_COLOR_BLACK));
    CHECK(color_finite(black_absorption));
    CHECK(black_absorption.r > 0.0 && black_absorption.g > 0.0 && black_absorption.b > 0.0);

    PT_Color clamped_absorption =
        pt_medium_absorption_from_base_color((PT_Color){2.0, -1.0, 0.5});
    CHECK(near(clamped_absorption.r, 0.0));
    CHECK(near(clamped_absorption.b, -log(0.5)));
    CHECK(clamped_absorption.g > 0.0 && isfinite(clamped_absorption.g));
    CHECK(test_medium_initialization() == 0);
    return 0;
}
