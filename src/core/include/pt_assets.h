#ifndef PT_ASSETS_H
#define PT_ASSETS_H

#include <stdbool.h>
#include <stddef.h>
#include "pt_pbr.h"

#define PT_ASSET_LIB_MATERIAL_MAX_SIZE 1024
#define PT_ASSET_LIB_TEXTURE_MAX_SIZE 1024
#define PT_ASSET_LIB_COLOR_TEXTURE_MAX_SIZE 1024
#define PT_ASSET_LIB_NORMAL_TEXTURE_MAX_SIZE 1024

typedef struct PT_AssetLib {
    PT_PBRMaterial* materials[PT_ASSET_LIB_MATERIAL_MAX_SIZE];
    PT_Texture* textures[PT_ASSET_LIB_TEXTURE_MAX_SIZE];
    PT_ColorTexture* color_textures[PT_ASSET_LIB_COLOR_TEXTURE_MAX_SIZE];
    PT_NormalTexture* normal_textures[PT_ASSET_LIB_NORMAL_TEXTURE_MAX_SIZE];

    size_t material_count, texture_count, color_texture_count, normal_texture_count;
    size_t next_material_slot, next_texture_slot, next_color_texture_slot, next_normal_texture_slot;
} PT_AssetLib;

PT_AssetLib pt_asset_lib_create(void);
void pt_asset_lib_destroy(PT_AssetLib* self);

PT_ObjectId pt_asset_lib_add_material(PT_AssetLib* self, const PT_PBRMaterial* material);
const PT_PBRMaterial* pt_asset_lib_get_material(const PT_AssetLib* self, PT_ObjectId id);
bool pt_asset_lib_remove_material(PT_AssetLib* self, PT_ObjectId id);

PT_ObjectId pt_asset_lib_add_texture(PT_AssetLib* self, const PT_Texture* texture);
const PT_Texture* pt_asset_lib_get_texture(const PT_AssetLib* self, PT_ObjectId id);
bool pt_asset_lib_remove_texture(PT_AssetLib* self, PT_ObjectId id);

PT_ObjectId pt_asset_lib_add_color_texture(PT_AssetLib* self, const PT_ColorTexture* texture);
const PT_ColorTexture* pt_asset_lib_get_color_texture(const PT_AssetLib* self, PT_ObjectId id);
bool pt_asset_lib_remove_color_texture(PT_AssetLib* self, PT_ObjectId id);

PT_ObjectId pt_asset_lib_add_normal_texture(PT_AssetLib* self, const PT_NormalTexture* texture);
const PT_NormalTexture* pt_asset_lib_get_normal_texture(const PT_AssetLib* self, PT_ObjectId id);
bool pt_asset_lib_remove_normal_texture(PT_AssetLib* self, PT_ObjectId id);

#endif  // PT_ASSETS_H
