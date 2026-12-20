#include "pt_assets.h"
#include "pt_assert.h"
#include <stdlib.h>

PT_AssetLib pt_asset_lib_create(void) {
    return (PT_AssetLib){0};
}

void pt_asset_lib_destroy(PT_AssetLib* self) {
    PT_ASSERT(self != NULL);
    for (int i = 0; i < PT_ASSET_LIB_MATERIAL_MAX_SIZE; ++i) {
        free(self->materials[i]);
    }
    for (int i = 0; i < PT_ASSET_LIB_TEXTURE_MAX_SIZE; ++i) {
        free(self->textures[i]);
    }
    for (int i = 0; i < PT_ASSET_LIB_COLOR_TEXTURE_MAX_SIZE; ++i) {
        free(self->color_textures[i]);
    }
    for (int i = 0; i < PT_ASSET_LIB_NORMAL_TEXTURE_MAX_SIZE; ++i) {
        free(self->normal_textures[i]);
    }
    *self = (PT_AssetLib){0};
}

PT_ObjectId pt_asset_lib_add_material(PT_AssetLib* self, const PT_PBRMaterial* material) {
    PT_ASSERT(self != NULL && material != NULL);
    if (self->material_count >= PT_ASSET_LIB_MATERIAL_MAX_SIZE) return PT_OBJECT_ID_INVALID;

    int slot = self->next_material_slot;
    for (int scanned = 0; scanned < PT_ASSET_LIB_MATERIAL_MAX_SIZE; ++scanned) {
        if (self->materials[slot] == NULL) {
            PT_PBRMaterial* stored = (PT_PBRMaterial*)malloc(sizeof(PT_PBRMaterial));
            PT_ASSERT(stored != NULL);
            *stored = *material;
            self->materials[slot] = stored;
            self->material_count += 1;
            self->next_material_slot = (slot + 1) % PT_ASSET_LIB_MATERIAL_MAX_SIZE;
            return slot;
        }
        slot = (slot + 1) % PT_ASSET_LIB_MATERIAL_MAX_SIZE;
    }
    PT_ASSERT(false);
    return PT_OBJECT_ID_INVALID;
}

const PT_PBRMaterial* pt_asset_lib_get_material(const PT_AssetLib* self, PT_ObjectId id) {
    PT_ASSERT(self != NULL);
    if (id < 0 || id >= PT_ASSET_LIB_MATERIAL_MAX_SIZE) return NULL;
    return self->materials[id];
}

bool pt_asset_lib_remove_material(PT_AssetLib* self, PT_ObjectId id) {
    PT_ASSERT(self != NULL);
    if (id < 0 || id >= PT_ASSET_LIB_MATERIAL_MAX_SIZE) return false;
    int slot = id;
    if (self->materials[slot] == NULL) return false;

    free(self->materials[slot]);
    self->materials[slot] = NULL;
    PT_ASSERT(self->material_count > 0);
    self->material_count -= 1;
    self->next_material_slot = slot;
    return true;
}

PT_ObjectId pt_asset_lib_add_texture(PT_AssetLib* self, const PT_Texture* texture) {
    PT_ASSERT(self != NULL && texture != NULL);
    if (self->texture_count >= PT_ASSET_LIB_TEXTURE_MAX_SIZE) return PT_OBJECT_ID_INVALID;

    int slot = self->next_texture_slot;
    for (int scanned = 0; scanned < PT_ASSET_LIB_TEXTURE_MAX_SIZE; ++scanned) {
        if (self->textures[slot] == NULL) {
            PT_Texture* stored = (PT_Texture*)malloc(sizeof(PT_Texture));
            PT_ASSERT(stored != NULL);
            *stored = *texture;
            self->textures[slot] = stored;
            self->texture_count += 1;
            self->next_texture_slot = (slot + 1) % PT_ASSET_LIB_TEXTURE_MAX_SIZE;
            return slot;
        }
        slot = (slot + 1) % PT_ASSET_LIB_TEXTURE_MAX_SIZE;
    }
    PT_ASSERT(false);
    return PT_OBJECT_ID_INVALID;
}

const PT_Texture* pt_asset_lib_get_texture(const PT_AssetLib* self, PT_ObjectId id) {
    PT_ASSERT(self != NULL);
    if (id < 0 || id >= PT_ASSET_LIB_TEXTURE_MAX_SIZE) return NULL;
    return self->textures[id];
}

bool pt_asset_lib_remove_texture(PT_AssetLib* self, PT_ObjectId id) {
    PT_ASSERT(self != NULL);
    if (id < 0 || id >= PT_ASSET_LIB_TEXTURE_MAX_SIZE) return false;
    int slot = id;
    if (self->textures[slot] == NULL) return false;

    free(self->textures[slot]);
    self->textures[slot] = NULL;
    PT_ASSERT(self->texture_count > 0);
    self->texture_count -= 1;
    self->next_texture_slot = slot;
    return true;
}

PT_ObjectId pt_asset_lib_add_color_texture(PT_AssetLib* self, const PT_ColorTexture* texture) {
    PT_ASSERT(self != NULL && texture != NULL);
    if (self->color_texture_count >= PT_ASSET_LIB_COLOR_TEXTURE_MAX_SIZE) return PT_OBJECT_ID_INVALID;

    int slot = self->next_color_texture_slot;
    for (int scanned = 0; scanned < PT_ASSET_LIB_COLOR_TEXTURE_MAX_SIZE; ++scanned) {
        if (self->color_textures[slot] == NULL) {
            PT_ColorTexture* stored = (PT_ColorTexture*)malloc(sizeof(PT_ColorTexture));
            PT_ASSERT(stored != NULL);
            *stored = *texture;
            self->color_textures[slot] = stored;
            self->color_texture_count += 1;
            self->next_color_texture_slot = (slot + 1) % PT_ASSET_LIB_COLOR_TEXTURE_MAX_SIZE;
            return slot;
        }
        slot = (slot + 1) % PT_ASSET_LIB_COLOR_TEXTURE_MAX_SIZE;
    }
    PT_ASSERT(false);
    return PT_OBJECT_ID_INVALID;
}

const PT_ColorTexture* pt_asset_lib_get_color_texture(const PT_AssetLib* self, PT_ObjectId id) {
    PT_ASSERT(self != NULL);
    if (id < 0 || id >= PT_ASSET_LIB_COLOR_TEXTURE_MAX_SIZE) return NULL;
    return self->color_textures[id];
}

bool pt_asset_lib_remove_color_texture(PT_AssetLib* self, PT_ObjectId id) {
    PT_ASSERT(self != NULL);
    if (id < 0 || id >= PT_ASSET_LIB_COLOR_TEXTURE_MAX_SIZE) return false;
    int slot = id;
    if (self->color_textures[slot] == NULL) return false;

    free(self->color_textures[slot]);
    self->color_textures[slot] = NULL;
    PT_ASSERT(self->color_texture_count > 0);
    self->color_texture_count -= 1;
    self->next_color_texture_slot = slot;
    return true;
}

PT_ObjectId pt_asset_lib_add_normal_texture(PT_AssetLib* self, const PT_NormalTexture* texture) {
    PT_ASSERT(self != NULL && texture != NULL);
    if (self->normal_texture_count >= PT_ASSET_LIB_NORMAL_TEXTURE_MAX_SIZE) return PT_OBJECT_ID_INVALID;

    int slot = self->next_normal_texture_slot;
    for (int scanned = 0; scanned < PT_ASSET_LIB_NORMAL_TEXTURE_MAX_SIZE; ++scanned) {
        if (self->normal_textures[slot] == NULL) {
            PT_NormalTexture* stored = (PT_NormalTexture*)malloc(sizeof(PT_NormalTexture));
            PT_ASSERT(stored != NULL);
            *stored = *texture;
            self->normal_textures[slot] = stored;
            self->normal_texture_count += 1;
            self->next_normal_texture_slot = (slot + 1) % PT_ASSET_LIB_NORMAL_TEXTURE_MAX_SIZE;
            return slot;
        }
        slot = (slot + 1) % PT_ASSET_LIB_NORMAL_TEXTURE_MAX_SIZE;
    }
    PT_ASSERT(false);
    return PT_OBJECT_ID_INVALID;
}

const PT_NormalTexture* pt_asset_lib_get_normal_texture(const PT_AssetLib* self, PT_ObjectId id) {
    PT_ASSERT(self != NULL);
    if (id < 0 || id >= PT_ASSET_LIB_NORMAL_TEXTURE_MAX_SIZE) return NULL;
    return self->normal_textures[id];
}

bool pt_asset_lib_remove_normal_texture(PT_AssetLib* self, PT_ObjectId id) {
    PT_ASSERT(self != NULL);
    if (id < 0 || id >= PT_ASSET_LIB_NORMAL_TEXTURE_MAX_SIZE) return false;
    int slot = id;
    if (self->normal_textures[slot] == NULL) return false;

    free(self->normal_textures[slot]);
    self->normal_textures[slot] = NULL;
    PT_ASSERT(self->normal_texture_count > 0);
    self->normal_texture_count -= 1;
    self->next_normal_texture_slot = slot;
    return true;
}
