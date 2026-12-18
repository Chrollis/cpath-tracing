#include "pt_raster.h"
#include <assert.h>
#include <math.h>

static int pt_raster_color_texture_index(
    const PT_AssetLib* assets,
    PT_ObjectId texture_id,
    int* texture_cache,
    PT_List* textures) {
    assert(assets != NULL && texture_cache != NULL && textures != NULL);
    if (texture_id == PT_OBJECT_ID_INVALID) return -1;
    assert(texture_id >= 0 && texture_id < PT_ASSET_LIB_COLOR_TEXTURE_MAX_SIZE);
    if (texture_id < 0 || texture_id >= PT_ASSET_LIB_COLOR_TEXTURE_MAX_SIZE) return -1;

    int cached = texture_cache[texture_id];
    if (cached >= 0) return cached;

    const PT_ColorTexture* source = pt_asset_lib_get_color_texture(assets, texture_id);
    if (source == NULL) return -1;

    PT_RasterTexture texture = {0};
    texture.image =
        pt_baked_texture_create(&source->data, PT_RASTER_TEXTURE_WIDTH, PT_RASTER_TEXTURE_HEIGHT);
    if (source->color_space == PT_COLOR_SPACE_SRGB) {
        texture.flags |= PT_RASTER_TEXTURE_FLAG_SRGB;
    }

    int index = textures->size;
    pt_list_push_back(textures, &texture);
    texture_cache[texture_id] = index;
    return index;
}

static int pt_raster_normal_texture_index(
    const PT_AssetLib* assets,
    PT_ObjectId texture_id,
    int* texture_cache,
    PT_List* textures) {
    assert(assets != NULL && texture_cache != NULL && textures != NULL);
    if (texture_id == PT_OBJECT_ID_INVALID) return -1;
    assert(texture_id >= 0 && texture_id < PT_ASSET_LIB_NORMAL_TEXTURE_MAX_SIZE);
    if (texture_id < 0 || texture_id >= PT_ASSET_LIB_NORMAL_TEXTURE_MAX_SIZE) return -1;

    int cached = texture_cache[texture_id];
    if (cached >= 0) return cached;

    const PT_NormalTexture* source = pt_asset_lib_get_normal_texture(assets, texture_id);
    if (source == NULL) return -1;

    PT_RasterTexture texture = {0};
    texture.image =
        pt_baked_texture_create(&source->data, PT_RASTER_TEXTURE_WIDTH, PT_RASTER_TEXTURE_HEIGHT);
    if (source->flip_y) {
        texture.flags |= PT_RASTER_TEXTURE_FLAG_FLIP_Y;
    }
    texture.normal_strength = source->strength;

    int index = textures->size;
    pt_list_push_back(textures, &texture);
    texture_cache[texture_id] = index;
    return index;
}

static int pt_raster_material_index(
    const PT_AssetLib* assets,
    PT_ObjectId material_id,
    int* material_cache,
    int* color_texture_cache,
    int* normal_texture_cache,
    PT_List* materials,
    PT_List* textures) {
    assert(
        assets != NULL && material_cache != NULL && color_texture_cache != NULL &&
        normal_texture_cache != NULL && materials != NULL && textures != NULL);
    if (material_id == PT_OBJECT_ID_INVALID) return -1;
    assert(material_id >= 0 && material_id < PT_ASSET_LIB_MATERIAL_MAX_SIZE);
    if (material_id < 0 || material_id >= PT_ASSET_LIB_MATERIAL_MAX_SIZE) return -1;

    int cached = material_cache[material_id];
    if (cached >= 0) return cached;

    const PT_PBRMaterial* source = pt_asset_lib_get_material(assets, material_id);
    assert(source != NULL);
    if (source == NULL) return -1;

    PT_RasterMaterial material = {0};
    double metallic = pt_clamp(source->properties.metallic, 0.0, 1.0);
    double roughness = pt_clamp(source->properties.roughness, 0.0, 1.0);
    double transmission = pt_clamp(source->properties.transmission, 0.0, 1.0);
    double ggx_alpha2 = fmax(roughness * roughness, 1e-4);
    ggx_alpha2 *= ggx_alpha2;
    double diffuse_weight = (1.0 - metallic) * (1.0 - transmission);

    material.ambient = source->base_color;
    material.opacity = source->opacity;
    material.diffuse = pt_color_mul(source->base_color, diffuse_weight);
    material.specular =
        pt_color_lerp((PT_Color){0.04, 0.04, 0.04}, source->base_color, metallic);
    material.shininess = pt_clamp(2.0 / ggx_alpha2 - 2.0, 1.0, 1024.0);
    material.emission = pt_color_mul(source->emission_color, source->emission_strength);
    material.color_texture = pt_raster_color_texture_index(
        assets, source->color_texture_id, color_texture_cache, textures);
    material.emission_texture = pt_raster_color_texture_index(
        assets, source->emission_texture_id, color_texture_cache, textures);
    material.normal_texture = pt_raster_normal_texture_index(
        assets, source->normal_texture_id, normal_texture_cache, textures);

    int index = materials->size;
    pt_list_push_back(materials, &material);
    material_cache[material_id] = index;
    return index;
}

PT_RasterScene pt_raster_scene_create(const PT_Scene* scene, const PT_AssetLib* assets) {
    assert(scene != NULL && assets != NULL);
    PT_RasterScene res = {0};
    res.objects = pt_list_create(0, NULL, (int)sizeof(PT_RasterObject));
    res.vertices = pt_list_create(0, NULL, (int)sizeof(PT_Vertex));
    res.indices = pt_list_create(0, NULL, (int)sizeof(int));
    res.lights = pt_list_create(0, NULL, (int)sizeof(PT_Light));
    res.textures = pt_list_create(0, NULL, (int)sizeof(PT_RasterTexture));
    res.materials = pt_list_create(0, NULL, (int)sizeof(PT_RasterMaterial));

    int material_cache[PT_ASSET_LIB_MATERIAL_MAX_SIZE];
    int color_texture_cache[PT_ASSET_LIB_COLOR_TEXTURE_MAX_SIZE];
    int normal_texture_cache[PT_ASSET_LIB_NORMAL_TEXTURE_MAX_SIZE];
    for (int i = 0; i < PT_ASSET_LIB_MATERIAL_MAX_SIZE; ++i) material_cache[i] = -1;
    for (int i = 0; i < PT_ASSET_LIB_COLOR_TEXTURE_MAX_SIZE; ++i) color_texture_cache[i] = -1;
    for (int i = 0; i < PT_ASSET_LIB_NORMAL_TEXTURE_MAX_SIZE; ++i) normal_texture_cache[i] = -1;

    for (int i = 0; i < PT_SCENE_SHAPE_SLOT_MAX_SIZE; ++i) {
        const PT_Shape* shape = scene->shape_slots[i];
        if (shape == NULL) continue;

        PT_RasterObject object = {0};
        object.begin = res.indices.size;
        pt_shape_triangulate_append(shape, &res.vertices, &res.indices);
        object.end = res.indices.size;
        if (!(shape->flags & PT_SHAPE_FLAG_SOLID)) {
            object.flags |= PT_RASTER_OBJECT_FLAG_DOUBLE_SIDED;
        }
        object.material_index = pt_raster_material_index(
            assets,
            shape->pbr_material_id,
            material_cache,
            color_texture_cache,
            normal_texture_cache,
            &res.materials,
            &res.textures);
        pt_list_push_back(&res.objects, &object);
    }

    for (int i = 0; i < PT_SCENE_LIGHT_SLOT_MAX_SIZE; ++i) {
        const PT_Light* light = scene->light_slots[i];
        if (light == NULL) continue;
        pt_list_push_back(&res.lights, light);
    }
    return res;
}

void pt_raster_scene_destroy(PT_RasterScene* self) {
    assert(self != NULL);
    for (int i = 0; i < self->textures.size; ++i) {
        PT_RasterTexture* texture = (PT_RasterTexture*)pt_list_get(&self->textures, i);
        pt_baked_texture_destroy(&texture->image);
    }
    pt_list_destroy(&self->objects);
    pt_list_destroy(&self->vertices);
    pt_list_destroy(&self->indices);
    pt_list_destroy(&self->materials);
    pt_list_destroy(&self->textures);
    pt_list_destroy(&self->lights);
    *self = (PT_RasterScene){0};
}
