#include "pt_assets.h"
#include <stdio.h>

#define CHECK(condition)                                                       \
    do {                                                                       \
        if (!(condition)) {                                                    \
            fprintf(stderr, "check failed at %s:%d: %s\n", __FILE__, __LINE__, \
                #condition);                                                   \
            return 1;                                                          \
        }                                                                      \
    } while (0)

int main(void) {
    PT_AssetLib lib = pt_asset_lib_create();

    CHECK(lib.material_count == 0 && lib.texture_count == 0);
    CHECK(lib.color_texture_count == 0 && lib.normal_texture_count == 0);
    CHECK(pt_asset_lib_get_material(&lib, 0) == NULL);
    CHECK(pt_asset_lib_get_texture(&lib, 0) == NULL);
    CHECK(pt_asset_lib_get_color_texture(&lib, 0) == NULL);
    CHECK(pt_asset_lib_get_normal_texture(&lib, 0) == NULL);
    CHECK(pt_asset_lib_get_material(&lib, PT_OBJECT_ID_INVALID) == NULL);
    CHECK(pt_asset_lib_get_texture(&lib, PT_OBJECT_ID_INVALID) == NULL);
    CHECK(pt_asset_lib_get_color_texture(&lib, PT_OBJECT_ID_INVALID) == NULL);
    CHECK(pt_asset_lib_get_normal_texture(&lib, PT_OBJECT_ID_INVALID) == NULL);
    CHECK(!pt_asset_lib_remove_material(&lib, PT_OBJECT_ID_INVALID));
    CHECK(!pt_asset_lib_remove_texture(&lib, PT_OBJECT_ID_INVALID));
    CHECK(!pt_asset_lib_remove_color_texture(&lib, PT_OBJECT_ID_INVALID));
    CHECK(!pt_asset_lib_remove_normal_texture(&lib, PT_OBJECT_ID_INVALID));
    CHECK(!pt_asset_lib_remove_texture(&lib, PT_ASSET_LIB_TEXTURE_MAX_SIZE));

    int custom_params = 123;
    PT_PBRMaterial material = {0};
    material.base_color = (PT_Color){0.2, 0.4, 0.6};
    material.color_texture_id = 7;
    material.normal_texture_id = 3;
    material.at_texture_id = PT_OBJECT_ID_INVALID;

    PT_ObjectId material_id = pt_asset_lib_add_material(&lib, &material);
    CHECK(material_id == 0);
    const PT_PBRMaterial* stored_material = pt_asset_lib_get_material(&lib, material_id);
    CHECK(stored_material != NULL);
    CHECK(stored_material->color_texture_id == 7);
    CHECK(stored_material->normal_texture_id == 3);
    CHECK(stored_material->at_texture_id == PT_OBJECT_ID_INVALID);
    material.color_texture_id = 99;
    CHECK(stored_material->color_texture_id == 7);

    PT_Texture texture = {0};
    texture.kind = PT_TEXTURE_CUSTOM;
    texture.as.custom.params = &custom_params;
    PT_ObjectId texture_id = pt_asset_lib_add_texture(&lib, &texture);
    CHECK(texture_id == 0);
    const PT_Texture* stored_texture = pt_asset_lib_get_texture(&lib, texture_id);
    CHECK(stored_texture != NULL && stored_texture->kind == PT_TEXTURE_CUSTOM);
    CHECK(stored_texture->as.custom.params == &custom_params);

    PT_ColorTexture color_texture = {0};
    color_texture.data.kind = PT_TEXTURE_IMAGE;
    color_texture.color_space = PT_COLOR_SPACE_SRGB;
    PT_ObjectId color_texture_id = pt_asset_lib_add_color_texture(&lib, &color_texture);
    CHECK(color_texture_id == 0);
    const PT_ColorTexture* stored_color_texture =
        pt_asset_lib_get_color_texture(&lib, color_texture_id);
    CHECK(stored_color_texture != NULL && stored_color_texture->color_space == PT_COLOR_SPACE_SRGB);

    PT_NormalTexture normal_texture = {0};
    normal_texture.data.kind = PT_TEXTURE_IMAGE;
    normal_texture.flip_y = true;
    normal_texture.strength = 0.75;
    PT_ObjectId normal_texture_id = pt_asset_lib_add_normal_texture(&lib, &normal_texture);
    CHECK(normal_texture_id == 0);
    const PT_NormalTexture* stored_normal_texture =
        pt_asset_lib_get_normal_texture(&lib, normal_texture_id);
    CHECK(stored_normal_texture != NULL);
    CHECK(stored_normal_texture->flip_y && stored_normal_texture->strength == 0.75);

    CHECK(pt_asset_lib_remove_material(&lib, material_id));
    CHECK(pt_asset_lib_get_material(&lib, material_id) == NULL);
    CHECK(lib.material_count == 0 && lib.next_material_slot == 0);
    CHECK(pt_asset_lib_add_material(&lib, &material) == material_id);

    CHECK(pt_asset_lib_remove_texture(&lib, texture_id));
    CHECK(lib.texture_count == 0 && lib.next_texture_slot == 0);
    CHECK(pt_asset_lib_add_texture(&lib, &texture) == texture_id);

    CHECK(pt_asset_lib_remove_color_texture(&lib, color_texture_id));
    CHECK(lib.color_texture_count == 0 && lib.next_color_texture_slot == 0);
    CHECK(pt_asset_lib_add_color_texture(&lib, &color_texture) == color_texture_id);

    CHECK(pt_asset_lib_remove_normal_texture(&lib, normal_texture_id));
    CHECK(lib.normal_texture_count == 0 && lib.next_normal_texture_slot == 0);
    CHECK(pt_asset_lib_add_normal_texture(&lib, &normal_texture) == normal_texture_id);

    for (PT_ObjectId i = 1; i < PT_ASSET_LIB_MATERIAL_MAX_SIZE; ++i) {
        CHECK(pt_asset_lib_add_material(&lib, &material) == i);
    }
    CHECK(lib.material_count == PT_ASSET_LIB_MATERIAL_MAX_SIZE);
    CHECK(pt_asset_lib_add_material(&lib, &material) == PT_OBJECT_ID_INVALID);

    CHECK(pt_asset_lib_remove_material(&lib, 5));
    CHECK(lib.material_count == PT_ASSET_LIB_MATERIAL_MAX_SIZE - 1);
    CHECK(lib.next_material_slot == 5);
    CHECK(pt_asset_lib_add_material(&lib, &material) == 5);
    CHECK(lib.material_count == PT_ASSET_LIB_MATERIAL_MAX_SIZE);

    pt_asset_lib_destroy(&lib);
    CHECK(lib.materials[0] == NULL && lib.textures[0] == NULL);
    CHECK(lib.color_textures[0] == NULL && lib.normal_textures[0] == NULL);
    CHECK(lib.material_count == 0 && lib.texture_count == 0);
    CHECK(lib.color_texture_count == 0 && lib.normal_texture_count == 0);
    return 0;
}
