#include <math.h>
#include <stdio.h>
#include "pt_raster.h"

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

static bool near_float(double a, double b) {
    return fabs(a - b) < 1e-6;
}

static PT_ColorSample sample_red(const void* params, double u, double v) {
    (void)params;
    (void)u;
    (void)v;
    return (PT_ColorSample){(PT_Color){0.5, 0.0, 0.0}, 1.0};
}

static PT_ColorSample sample_green(const void* params, double u, double v) {
    (void)params;
    (void)u;
    (void)v;
    return (PT_ColorSample){(PT_Color){0.0, 1.0, 0.0}, 0.5};
}

static PT_ColorSample sample_normal(const void* params, double u, double v) {
    (void)params;
    (void)u;
    (void)v;
    return (PT_ColorSample){(PT_Color){0.75, 0.25, 1.0}, 1.0};
}

static PT_Texture custom_texture(PT_ColorSample (*sample)(const void*, double, double)) {
    PT_Texture texture = {0};
    texture.kind = PT_TEXTURE_CUSTOM;
    texture.as.custom.sample = sample;
    return texture;
}

static PT_Shape triangle_shape(PT_ObjectId material_id) {
    PT_Triangle triangle = pt_triangle_create(
        (PT_Vector3D){0.0, 0.0, 0.0},
        (PT_Vector3D){1.0, 0.0, 0.0},
        (PT_Vector3D){0.0, 1.0, 0.0},
        (PT_Vector2D){0.0, 0.0},
        (PT_Vector2D){1.0, 0.0},
        (PT_Vector2D){0.0, 1.0});
    return pt_shape_triangle_create(triangle, material_id);
}

int main(void) {
    PT_AssetLib assets = pt_asset_lib_create();

    PT_ColorTexture color_texture = {
        .data = custom_texture(sample_red),
        .color_space = PT_COLOR_SPACE_SRGB,
    };
    PT_ColorTexture emission_texture = {
        .data = custom_texture(sample_green),
        .color_space = PT_COLOR_SPACE_LINEAR,
    };
    PT_NormalTexture normal_texture = {
        .data = custom_texture(sample_normal),
        .flip_y = true,
        .strength = 0.75,
    };
    CHECK(pt_asset_lib_add_color_texture(&assets, &color_texture) == 0);
    CHECK(pt_asset_lib_add_color_texture(&assets, &emission_texture) == 1);
    CHECK(pt_asset_lib_add_normal_texture(&assets, &normal_texture) == 0);

    PT_PBRMaterial material = {0};
    material.base_color = (PT_Color){0.5, 0.25, 0.75};
    material.emission_color = (PT_Color){0.2, 0.3, 0.4};
    material.emission_strength = 2.0;
    material.opacity = 0.8;
    material.properties.metallic = 0.5;
    material.properties.roughness = 0.5;
    material.properties.transmission = 0.25;
    material.color_texture_id = 0;
    material.normal_texture_id = 0;
    material.emission_texture_id = 1;
    material.at_texture_id = PT_OBJECT_ID_INVALID;
    material.imrt_texture_id = PT_OBJECT_ID_INVALID;
    CHECK(pt_asset_lib_add_material(&assets, &material) == 0);

    PT_PBRMaterial material_without_textures = {0};
    material_without_textures.base_color = (PT_Color){0.1, 0.2, 0.3};
    material_without_textures.opacity = 1.0;
    material_without_textures.color_texture_id = PT_OBJECT_ID_INVALID;
    material_without_textures.normal_texture_id = PT_OBJECT_ID_INVALID;
    material_without_textures.emission_texture_id = PT_OBJECT_ID_INVALID;
    material_without_textures.at_texture_id = PT_OBJECT_ID_INVALID;
    material_without_textures.imrt_texture_id = PT_OBJECT_ID_INVALID;
    CHECK(pt_asset_lib_add_material(&assets, &material_without_textures) == 1);

    PT_Scene scene = pt_scene_create(PT_SCENE_BVH, (PT_SceneAccelParams){2, 0, 0, 0});
    PT_Shape triangle0 = triangle_shape(0);
    CHECK(pt_scene_add_shape(&scene, &triangle0) == 0);

    PT_Shape sphere =
        pt_shape_sphere_create(pt_sphere_create((PT_Vector3D){2.0, 0.0, 0.0}, 1.0), 0);
    sphere.flags |= PT_SHAPE_FLAG_SOLID;
    CHECK(pt_scene_add_shape(&scene, &sphere) == 1);

    PT_Shape triangle1 = triangle_shape(1);
    CHECK(pt_scene_add_shape(&scene, &triangle1) == 2);

    PT_Light light0 = pt_light_parallel_create(
        (PT_Color){1.0, 1.0, 1.0}, 1.0, (PT_Vector3D){0.0, -1.0, 0.0});
    PT_Light light1 = pt_light_point_create(
        (PT_Color){1.0, 0.5, 0.25}, 2.0, (PT_Vector3D){0.0, 2.0, 0.0},
        (PT_Vector3D){1.0, 0.0, 0.0});
    CHECK(pt_scene_add_light(&scene, &light0) == 0);
    CHECK(pt_scene_add_light(&scene, &light1) == 1);
    pt_scene_rebuild(&scene);

    PT_RasterScene raster = pt_raster_scene_create(&scene, &assets);

    int sphere_vertices =
        (PT_SPHERE_TRIANGULATE_STACKS + 1) * (PT_SPHERE_TRIANGULATE_SLICES + 1);
    int sphere_indices =
        3 * (2 * PT_SPHERE_TRIANGULATE_STACKS * PT_SPHERE_TRIANGULATE_SLICES -
             2 * PT_SPHERE_TRIANGULATE_SLICES);
    CHECK(raster.objects.size == 3);
    CHECK(raster.vertices.size == 3 + sphere_vertices + 3);
    CHECK(raster.indices.size == 3 + sphere_indices + 3);
    CHECK(raster.materials.size == 2);
    CHECK(raster.textures.size == 3);
    CHECK(raster.lights.size == 2);

    const PT_RasterObject* object0 = (const PT_RasterObject*)pt_list_get_const(&raster.objects, 0);
    const PT_RasterObject* object1 = (const PT_RasterObject*)pt_list_get_const(&raster.objects, 1);
    const PT_RasterObject* object2 = (const PT_RasterObject*)pt_list_get_const(&raster.objects, 2);
    CHECK(object0->begin == 0 && object0->end == 3 && object0->material_index == 0);
    CHECK(object1->begin == 3 && object1->end == 3 + sphere_indices && object1->material_index == 0);
    CHECK(object2->begin == 3 + sphere_indices && object2->end == raster.indices.size);
    CHECK(object2->material_index == 1);
    CHECK((object0->flags & PT_RASTER_OBJECT_FLAG_DOUBLE_SIDED) != 0u);
    CHECK((object1->flags & PT_RASTER_OBJECT_FLAG_DOUBLE_SIDED) == 0u);
    CHECK((object2->flags & PT_RASTER_OBJECT_FLAG_DOUBLE_SIDED) != 0u);

    for (int i = 0; i < raster.indices.size; ++i) {
        int index = *(const int*)pt_list_get_const(&raster.indices, i);
        CHECK(index >= 0 && index < raster.vertices.size);
    }

    const PT_RasterMaterial* raster_material =
        (const PT_RasterMaterial*)pt_list_get_const(&raster.materials, 0);
    CHECK(raster_material->color_texture == 0);
    CHECK(raster_material->emission_texture == 1);
    CHECK(raster_material->normal_texture == 2);
    CHECK(near(raster_material->diffuse.r, 0.1875));
    CHECK(near(raster_material->diffuse.g, 0.09375));
    CHECK(near(raster_material->diffuse.b, 0.28125));
    CHECK(near(raster_material->specular.r, 0.27));
    CHECK(near(raster_material->shininess, 30.0));
    CHECK(near(raster_material->emission.b, 0.8));
    CHECK(near(raster_material->opacity, 0.8));

    const PT_RasterMaterial* plain_material =
        (const PT_RasterMaterial*)pt_list_get_const(&raster.materials, 1);
    CHECK(plain_material->color_texture == -1);
    CHECK(plain_material->normal_texture == -1);
    CHECK(plain_material->emission_texture == -1);

    const PT_BakedTexture* red = (const PT_BakedTexture*)pt_list_get_const(&raster.textures, 0);
    const PT_BakedTexture* green = (const PT_BakedTexture*)pt_list_get_const(&raster.textures, 1);
    const PT_BakedTexture* normal = (const PT_BakedTexture*)pt_list_get_const(&raster.textures, 2);
    CHECK(red->width == PT_RASTER_TEXTURE_WIDTH && red->height == PT_RASTER_TEXTURE_HEIGHT);
    CHECK(near_float(red->pixels[0], pt_srgb_channel_to_linear(0.5)));
    CHECK(near_float(red->pixels[1], 0.0) && near_float(red->pixels[2], 0.0) && near_float(red->pixels[3], 1.0));
    CHECK(near_float(green->pixels[0], 0.0) && near_float(green->pixels[1], 1.0) && near_float(green->pixels[2], 0.0));
    CHECK(near_float(green->pixels[3], 0.5));
    CHECK(near_float(normal->pixels[0], 0.375) && near_float(normal->pixels[1], 0.375));
    CHECK(near_float(normal->pixels[2], 1.0) && near_float(normal->pixels[3], 1.0));

    pt_raster_scene_destroy(&raster);
    CHECK(raster.vertices.data == NULL && raster.vertices.size == 0);
    CHECK(raster.indices.data == NULL && raster.indices.size == 0);
    CHECK(raster.objects.data == NULL && raster.objects.size == 0);
    CHECK(raster.materials.data == NULL && raster.materials.size == 0);
    CHECK(raster.textures.data == NULL && raster.textures.size == 0);
    CHECK(raster.lights.data == NULL && raster.lights.size == 0);
    pt_raster_scene_destroy(&raster);

    pt_scene_destroy(&scene);
    pt_asset_lib_destroy(&assets);
    return 0;
}
