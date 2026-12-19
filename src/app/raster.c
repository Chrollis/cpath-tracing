#include "raster.h"
#include <assert.h>
#include <math.h>
#include <memory.h>
#include <rlgl.h>
#include <stdlib.h>
#include "mesh_frag.h"
#include "mesh_vert.h"
#include "shadow_frag.h"
#include "shadow_vert.h"
#include "sky_frag.h"
#include "sky_vert.h"

static void raster_uniform_location_assert(const RasterUniformLocation* loc) {
    assert(loc != NULL);
    assert(loc->model_mat != -1 && loc->view_mat != -1 && loc->proj_mat != -1);
    assert(loc->view_mode != -1 && loc->near_plane != -1 && loc->far_plane != -1);
    assert(loc->camera_position != -1 && loc->light_count != -1);
    assert(loc->light_kind != -1 && loc->light_pos_dir != -1);
    assert(loc->light_color != -1 && loc->light_attenuation != -1);
    assert(loc->ambient != -1 && loc->diffuse != -1 && loc->specular != -1);
    assert(loc->shininess != -1 && loc->emission != -1);
    assert(loc->color_texture != -1 && loc->has_color_texture != -1);
    assert(loc->normal_texture != -1 && loc->has_normal_texture != -1);
    assert(loc->emission_texture != -1 && loc->has_emission_texture != -1);
    assert(loc->shadow_atlas != -1 && loc->shadow_tiles != -1);
    assert(loc->shadow_matrices != -1 && loc->shadow_atlas_size != -1);
    assert(loc->shadow_tile_size != -1 && loc->shadow_tile_columns != -1);
}

static void raster_sky_uniform_location_assert(const RasterSkyUniformLocation* loc) {
    assert(loc != NULL);
    assert(loc->forward != -1 && loc->right != -1 && loc->up != -1);
    assert(loc->tan_half_fov != -1 && loc->aspect != -1 && loc->projection_kind != -1);
}

static void raster_renderer_draw_shadow_atlas(RasterRenderer* self);

static void raster_renderer_upload_lights(const RasterRenderer* self) {
    assert(self != NULL);
    int light_count = self->scene.lights.size;
    assert(light_count >= 0 && light_count <= RASTER_MAX_LIGHTS);

    int kinds[RASTER_MAX_LIGHTS] = {0};
    float pos_dir[RASTER_MAX_LIGHTS * 3] = {0};
    float color[RASTER_MAX_LIGHTS * 3] = {0};
    float attenuation[RASTER_MAX_LIGHTS * 3] = {0};

    for (int i = 0; i < light_count; ++i) {
        const PT_Light* light = (const PT_Light*)pt_list_get_const(&self->scene.lights, i);
        assert(light != NULL);

        kinds[i] = (int)light->kind;
        color[i * 3 + 0] = (float)(light->color.r * light->strength);
        color[i * 3 + 1] = (float)(light->color.g * light->strength);
        color[i * 3 + 2] = (float)(light->color.b * light->strength);

        switch (light->kind) {
            case PT_LIGHT_POINT:
                pos_dir[i * 3 + 0] = (float)light->as.point.coor.x;
                pos_dir[i * 3 + 1] = (float)light->as.point.coor.y;
                pos_dir[i * 3 + 2] = (float)light->as.point.coor.z;
                attenuation[i * 3 + 0] = (float)light->as.point.attenuation.x;
                attenuation[i * 3 + 1] = (float)light->as.point.attenuation.y;
                attenuation[i * 3 + 2] = (float)light->as.point.attenuation.z;
                break;
            case PT_LIGHT_PARALLEL:
                pos_dir[i * 3 + 0] = (float)light->as.parallel.dir.x;
                pos_dir[i * 3 + 1] = (float)light->as.parallel.dir.y;
                pos_dir[i * 3 + 2] = (float)light->as.parallel.dir.z;
                break;
            default:
                assert(false);
        }
    }

    rlSetUniform(self->locations.light_count, &light_count, RL_SHADER_UNIFORM_INT, 1);
    rlSetUniform(self->locations.light_kind, kinds, RL_SHADER_UNIFORM_INT, RASTER_MAX_LIGHTS);
    rlSetUniform(self->locations.light_pos_dir, pos_dir, RL_SHADER_UNIFORM_VEC3, RASTER_MAX_LIGHTS);
    rlSetUniform(self->locations.light_color, color, RL_SHADER_UNIFORM_VEC3, RASTER_MAX_LIGHTS);
    rlSetUniform(self->locations.light_attenuation, attenuation, RL_SHADER_UNIFORM_VEC3, RASTER_MAX_LIGHTS);
}

static unsigned int raster_renderer_upload_texture(const PT_BakedTexture* image) {
    assert(image != NULL && image->pixels != NULL);
    assert(image->width > 0 && image->height > 0);

    int format = RL_PIXELFORMAT_UNCOMPRESSED_R32G32B32A32;
    unsigned int id = rlLoadTexture(image->pixels, image->width, image->height, format, 1);
    assert(id != 0);

    int mipmaps = 1;
    rlGenTextureMipmaps(id, image->width, image->height, format, &mipmaps);
    rlTextureParameters(id, RL_TEXTURE_MAG_FILTER, RL_TEXTURE_FILTER_LINEAR);
    rlTextureParameters(id, RL_TEXTURE_MIN_FILTER, RL_TEXTURE_FILTER_MIP_LINEAR);
    return id;
}

static Matrix raster_matrix_from_pt(const PT_Matrix4D* matrix) {
    const double* d = matrix->data;
    Matrix result = {
        (float)d[0], (float)d[1], (float)d[2],  (float)d[3],  (float)d[4],  (float)d[5],  (float)d[6],  (float)d[7],
        (float)d[8], (float)d[9], (float)d[10], (float)d[11], (float)d[12], (float)d[13], (float)d[14], (float)d[15],
    };
    return result;
}

static void raster_shadow_include_point(PT_Vector3D point, bool* found, PT_Vector3D* mn, PT_Vector3D* mx) {
    assert(found != NULL && mn != NULL && mx != NULL);
    if (!*found) {
        *mn = point;
        *mx = point;
        *found = true;
        return;
    }
    mn->x = fmin(mn->x, point.x);
    mn->y = fmin(mn->y, point.y);
    mn->z = fmin(mn->z, point.z);
    mx->x = fmax(mx->x, point.x);
    mx->y = fmax(mx->y, point.y);
    mx->z = fmax(mx->z, point.z);
}

static bool raster_shadow_scene_bounds(const PT_Scene* scene, PT_Vector3D* center, double* radius) {
    assert(scene != NULL && center != NULL && radius != NULL);

    bool found = false;
    PT_Vector3D mn = {0}, mx = {0};
    for (int i = 0; i < PT_SCENE_SHAPE_SLOT_MAX_SIZE; ++i) {
        const PT_Shape* shape = scene->shape_slots[i];
        if (shape == NULL || pt_shape_kind_is_unbounded(shape->kind)) continue;

        switch (shape->kind) {
            case PT_SHAPE_SPHERE: {
                PT_Vector3D extent = {shape->as.sphere.radius, shape->as.sphere.radius, shape->as.sphere.radius};
                raster_shadow_include_point(pt_vector3d_sub(shape->as.sphere.center, extent), &found, &mn, &mx);
                raster_shadow_include_point(pt_vector3d_add(shape->as.sphere.center, extent), &found, &mn, &mx);
                break;
            }
            case PT_SHAPE_TRIANGLE:
                raster_shadow_include_point(shape->as.triangle.v0, &found, &mn, &mx);
                raster_shadow_include_point(
                    pt_vector3d_add(shape->as.triangle.v0, shape->as.triangle.e1), &found, &mn, &mx);
                raster_shadow_include_point(
                    pt_vector3d_add(shape->as.triangle.v0, shape->as.triangle.e2), &found, &mn, &mx);
                break;
            default:
                break;
        }
    }
    if (!found) return false;

    *center = pt_vector3d_mul(pt_vector3d_add(mn, mx), 0.5);
    PT_Vector3D half = pt_vector3d_mul(pt_vector3d_sub(mx, mn), 0.5);
    *radius = pt_vector3d_norm(half) * 1.25 + 0.25;
    return true;
}

static bool raster_shadow_build_view_proj(const PT_Light* light, const PT_Scene* scene, PT_Matrix4D* view_proj) {
    assert(light != NULL && scene != NULL && view_proj != NULL);
    if (light->kind != PT_LIGHT_PARALLEL) return false;

    PT_Vector3D center = {0};
    double radius = 0.0;
    if (!raster_shadow_scene_bounds(scene, &center, &radius)) return false;

    PT_Vector3D forward = pt_vector3d_unit(light->as.parallel.dir);
    PT_Vector3D world_up = {0.0, 1.0, 0.0};
    if (fabs(pt_vector3d_dot(forward, world_up)) > 0.95) {
        world_up = (PT_Vector3D){0.0, 0.0, 1.0};
    }

    PT_Vector3D right = pt_vector3d_unit(pt_vector3d_cross(forward, world_up));
    PT_Vector3D up = pt_vector3d_unit(pt_vector3d_cross(right, forward));
    double distance = radius * 4.0 + 2.0;
    PT_Vector3D eye = pt_vector3d_sub(center, pt_vector3d_mul(forward, distance));

    double tx = -pt_vector3d_dot(right, eye);
    double ty = -pt_vector3d_dot(up, eye);
    double tz = pt_vector3d_dot(forward, eye);
    double view_data[16] = {
        right.x, right.y, right.z, tx, up.x, up.y, up.z, ty, -forward.x, -forward.y, -forward.z, tz, 0.0, 0.0, 0.0, 1.0,
    };
    PT_Matrix4D view = pt_matrix4d_from_array(view_data);

    double near_plane = fmax(0.1, distance - radius * 2.0);
    double far_plane = distance + radius * 2.0;
    double half_extent = radius * 1.15;
    double a = 1.0 / half_extent;
    double b = 1.0 / half_extent;
    double c = -2.0 / (far_plane - near_plane);
    double d = -(far_plane + near_plane) / (far_plane - near_plane);
    double proj_data[16] = {
        a, 0.0, 0.0, 0.0, 0.0, b, 0.0, 0.0, 0.0, 0.0, c, d, 0.0, 0.0, 0.0, 1.0,
    };
    PT_Matrix4D proj = pt_matrix4d_from_array(proj_data);
    *view_proj = pt_matrix4d_transform_mat(&proj, &view);
    return true;
}

static void raster_shadow_atlas_init(RasterRenderer* self, const PT_Scene* scene) {
    assert(self != NULL && scene != NULL);
    assert(self->scene.lights.size <= RASTER_MAX_LIGHTS);
    self->shadow.shadow_count = 0;
    for (int i = 0; i < RASTER_MAX_LIGHTS; ++i) {
        self->shadow.light_tile[i] = -1;
        self->shadow.light_view_proj[i] = PT_MATRIX4D_IDENTITY;
    }

    for (int i = 0; i < self->scene.lights.size; ++i) {
        const PT_Light* light = (const PT_Light*)pt_list_get_const(&self->scene.lights, i);
        assert(light != NULL);
        if (light->kind != PT_LIGHT_PARALLEL) continue;
        PT_Matrix4D view_proj = {0};
        if (raster_shadow_build_view_proj(light, scene, &view_proj)) {
            self->shadow.light_tile[i] = self->shadow.shadow_count;
            self->shadow.light_view_proj[i] = view_proj;
            self->shadow.shadow_count += 1;
        }
    }
    if (self->shadow.shadow_count == 0) return;

    self->shadow.tile_columns = self->shadow.shadow_count < RASTER_SHADOW_ATLAS_COLUMNS ? self->shadow.shadow_count
                                                                                        : RASTER_SHADOW_ATLAS_COLUMNS;
    int rows = (self->shadow.shadow_count + self->shadow.tile_columns - 1) / self->shadow.tile_columns;
    self->shadow.width = self->shadow.tile_columns * RASTER_SHADOW_TILE_SIZE;
    self->shadow.height = rows * RASTER_SHADOW_TILE_SIZE;

    self->shadow.target_texture_id =
        rlLoadTexture(NULL, self->shadow.width, self->shadow.height, RL_PIXELFORMAT_UNCOMPRESSED_R32, 1);
    assert(self->shadow.target_texture_id != 0);
    rlTextureParameters(self->shadow.target_texture_id, RL_TEXTURE_MIN_FILTER, RL_TEXTURE_FILTER_NEAREST);
    rlTextureParameters(self->shadow.target_texture_id, RL_TEXTURE_MAG_FILTER, RL_TEXTURE_FILTER_NEAREST);
    rlTextureParameters(self->shadow.target_texture_id, RL_TEXTURE_WRAP_S, RL_TEXTURE_WRAP_CLAMP);
    rlTextureParameters(self->shadow.target_texture_id, RL_TEXTURE_WRAP_T, RL_TEXTURE_WRAP_CLAMP);

    unsigned int depth_target = rlLoadTextureDepth(self->shadow.width, self->shadow.height, true);
    assert(depth_target != 0);

    self->shadow.fbo_id = rlLoadFramebuffer();
    assert(self->shadow.fbo_id != 0);
    rlFramebufferAttach(
        self->shadow.fbo_id, self->shadow.target_texture_id, RL_ATTACHMENT_COLOR_CHANNEL0, RL_ATTACHMENT_TEXTURE2D, 0);
    rlFramebufferAttach(self->shadow.fbo_id, depth_target, RL_ATTACHMENT_DEPTH, RL_ATTACHMENT_RENDERBUFFER, 0);
    assert(rlFramebufferComplete(self->shadow.fbo_id));
}

typedef struct RasterGpuVertex {
    float position[3];
    float normal[3];
    float tangent[3];
    float bitangent[3];
    float uv[2];
} RasterGpuVertex;

RasterRenderer raster_renderer_create(const PT_Scene* scene, const PT_AssetLib* assets) {
    assert(scene != NULL && assets != NULL);
    RasterRenderer res = {0};
    res.view_mode = RASTER_VIEW_NORMAL;

    res.scene = pt_raster_scene_create(scene, assets);
    assert(res.scene.lights.size <= RASTER_MAX_LIGHTS);
    int v_size = res.scene.vertices.size;
    assert(v_size < UINT16_MAX);
    int i_size = res.scene.indices.size;

    res.shader_program = rlLoadShaderProgram(mesh_vert, mesh_frag);
    assert(res.shader_program != 0);

    res.locations.view_mat = rlGetLocationUniform(res.shader_program, "uViewMat");
    res.locations.model_mat = rlGetLocationUniform(res.shader_program, "uModelMat");
    res.locations.proj_mat = rlGetLocationUniform(res.shader_program, "uProjMat");

    res.locations.view_mode = rlGetLocationUniform(res.shader_program, "uViewMode");
    res.locations.near_plane = rlGetLocationUniform(res.shader_program, "uNearPlane");
    res.locations.far_plane = rlGetLocationUniform(res.shader_program, "uFarPlane");

    res.locations.camera_position = rlGetLocationUniform(res.shader_program, "uCameraPosition");
    res.locations.light_count = rlGetLocationUniform(res.shader_program, "uLightCount");
    res.locations.light_kind = rlGetLocationUniform(res.shader_program, "uLightKind[0]");
    res.locations.light_pos_dir = rlGetLocationUniform(res.shader_program, "uLightPosDir[0]");
    res.locations.light_color = rlGetLocationUniform(res.shader_program, "uLightColor[0]");
    res.locations.light_attenuation = rlGetLocationUniform(res.shader_program, "uLightAttenuation[0]");

    res.locations.ambient = rlGetLocationUniform(res.shader_program, "uAmbient");
    res.locations.diffuse = rlGetLocationUniform(res.shader_program, "uDiffuse");
    res.locations.specular = rlGetLocationUniform(res.shader_program, "uSpecular");
    res.locations.shininess = rlGetLocationUniform(res.shader_program, "uShininess");
    res.locations.emission = rlGetLocationUniform(res.shader_program, "uEmission");

    res.locations.color_texture = rlGetLocationUniform(res.shader_program, "uColorTexture");
    res.locations.has_color_texture = rlGetLocationUniform(res.shader_program, "uHasColorTexture");
    res.locations.normal_texture = rlGetLocationUniform(res.shader_program, "uNormalTexture");
    res.locations.has_normal_texture = rlGetLocationUniform(res.shader_program, "uHasNormalTexture");
    res.locations.emission_texture = rlGetLocationUniform(res.shader_program, "uEmissionTexture");
    res.locations.has_emission_texture = rlGetLocationUniform(res.shader_program, "uHasEmissionTexture");
    res.locations.shadow_atlas = rlGetLocationUniform(res.shader_program, "uShadowAtlas");
    res.locations.shadow_tiles = rlGetLocationUniform(res.shader_program, "uShadowTile[0]");
    res.locations.shadow_matrices = rlGetLocationUniform(res.shader_program, "uShadowMatrices[0]");
    res.locations.shadow_atlas_size = rlGetLocationUniform(res.shader_program, "uShadowAtlasSize");
    res.locations.shadow_tile_size = rlGetLocationUniform(res.shader_program, "uShadowTileSize");
    res.locations.shadow_tile_columns = rlGetLocationUniform(res.shader_program, "uShadowTileColumns");

    raster_uniform_location_assert(&res.locations);

    res.sky_shader_program = rlLoadShaderProgram(sky_vert, sky_frag);
    assert(res.sky_shader_program != 0);
    res.sky_locations.forward = rlGetLocationUniform(res.sky_shader_program, "uCameraForward");
    res.sky_locations.right = rlGetLocationUniform(res.sky_shader_program, "uCameraRight");
    res.sky_locations.up = rlGetLocationUniform(res.sky_shader_program, "uCameraUp");
    res.sky_locations.tan_half_fov = rlGetLocationUniform(res.sky_shader_program, "uTanHalfFov");
    res.sky_locations.aspect = rlGetLocationUniform(res.sky_shader_program, "uAspect");
    res.sky_locations.projection_kind = rlGetLocationUniform(res.sky_shader_program, "uProjectionKind");
    raster_sky_uniform_location_assert(&res.sky_locations);
    res.sky_vao_id = rlLoadVertexArray();
    assert(res.sky_vao_id != 0);

    res.shadow_shader_program = rlLoadShaderProgram(shadow_vert, shadow_frag);
    assert(res.shadow_shader_program != 0);
    res.shadow_light_view_proj_location = rlGetLocationUniform(res.shadow_shader_program, "uLightViewProj");
    assert(res.shadow_light_view_proj_location != -1);
    raster_shadow_atlas_init(&res, scene);

    int vertices_size = v_size * sizeof(RasterGpuVertex);
    RasterGpuVertex* vertices = (RasterGpuVertex*)malloc(vertices_size);
    assert(vertices != NULL);
    for (int i = 0; i < v_size; ++i) {
        const PT_Vertex* v = (const PT_Vertex*)pt_list_get_const(&res.scene.vertices, i);
        RasterGpuVertex rv = {
            {(float)v->pos.x, (float)v->pos.y, (float)v->pos.z},
            {(float)v->tbn.normal.x, (float)v->tbn.normal.y, (float)v->tbn.normal.z},
            {(float)v->tbn.tangent.x, (float)v->tbn.tangent.y, (float)v->tbn.tangent.z},
            {(float)v->tbn.bitangent.x, (float)v->tbn.bitangent.y, (float)v->tbn.bitangent.z},
            {(float)v->uv.x, (float)v->uv.y}};
        vertices[i] = rv;
    }

    int indices_size = i_size * sizeof(unsigned short);
    unsigned short* indices = (unsigned short*)malloc(indices_size);
    assert(indices != NULL);
    for (int i = 0; i < i_size; ++i) {
        int source_index = *(const int*)pt_list_get_const(&res.scene.indices, i);
        assert(source_index >= 0 && source_index <= UINT16_MAX);
        indices[i] = (unsigned short)source_index;
    }

    res.mesh.vertex_count = v_size;
    res.mesh.index_count = i_size;
    res.mesh.vao_id = rlLoadVertexArray();
    rlEnableVertexArray(res.mesh.vao_id);
    res.mesh.vbo_id = rlLoadVertexBuffer(vertices, vertices_size, false);
    res.mesh.ebo_id = rlLoadVertexBufferElement(indices, indices_size, false);

    rlSetVertexAttribute(0, 3, RL_FLOAT, false, sizeof(RasterGpuVertex), offsetof(RasterGpuVertex, position));
    rlEnableVertexAttribute(0);
    rlSetVertexAttribute(1, 3, RL_FLOAT, false, sizeof(RasterGpuVertex), offsetof(RasterGpuVertex, normal));
    rlEnableVertexAttribute(1);
    rlSetVertexAttribute(2, 3, RL_FLOAT, false, sizeof(RasterGpuVertex), offsetof(RasterGpuVertex, tangent));
    rlEnableVertexAttribute(2);
    rlSetVertexAttribute(3, 3, RL_FLOAT, false, sizeof(RasterGpuVertex), offsetof(RasterGpuVertex, bitangent));
    rlEnableVertexAttribute(3);
    rlSetVertexAttribute(4, 2, RL_FLOAT, false, sizeof(RasterGpuVertex), offsetof(RasterGpuVertex, uv));
    rlEnableVertexAttribute(4);

    rlDisableVertexArray();
    free(vertices);
    free(indices);

    int texture_cnt = res.scene.textures.size;
    if (texture_cnt > 0) {
        res.texture_ids = (unsigned int*)malloc(texture_cnt * sizeof(unsigned int));
        assert(res.texture_ids != NULL);
        for (int i = 0; i < texture_cnt; ++i) {
            const PT_BakedTexture* tex = (const PT_BakedTexture*)pt_list_get_const(&res.scene.textures, i);
            assert(tex != NULL);
            res.texture_ids[i] = raster_renderer_upload_texture(tex);
        }
    }

    int color_texture_slot = 0;
    int normal_texture_slot = 1;
    int emission_texture_slot = 2;
    int shadow_atlas_slot = 3;
    float shadow_atlas_size[2] = {
        (float)(res.shadow.width > 0 ? res.shadow.width : 1),
        (float)(res.shadow.height > 0 ? res.shadow.height : 1),
    };
    float shadow_tile_size = (float)RASTER_SHADOW_TILE_SIZE;
    int shadow_tile_columns = res.shadow.tile_columns > 0 ? res.shadow.tile_columns : 1;
    int shadow_tiles[RASTER_MAX_LIGHTS];
    Matrix shadow_matrices[RASTER_MAX_LIGHTS];
    for (int i = 0; i < RASTER_MAX_LIGHTS; ++i) {
        shadow_tiles[i] = res.shadow.light_tile[i];
        shadow_matrices[i] = raster_matrix_from_pt(&res.shadow.light_view_proj[i]);
    }

    rlEnableShader(res.shader_program);
    rlSetUniform(res.locations.color_texture, &color_texture_slot, RL_SHADER_UNIFORM_INT, 1);
    rlSetUniform(res.locations.normal_texture, &normal_texture_slot, RL_SHADER_UNIFORM_INT, 1);
    rlSetUniform(res.locations.emission_texture, &emission_texture_slot, RL_SHADER_UNIFORM_INT, 1);
    rlSetUniform(res.locations.shadow_atlas, &shadow_atlas_slot, RL_SHADER_UNIFORM_INT, 1);
    rlSetUniform(res.locations.shadow_tiles, shadow_tiles, RL_SHADER_UNIFORM_INT, RASTER_MAX_LIGHTS);
    rlSetUniformMatrices(res.locations.shadow_matrices, shadow_matrices, RASTER_MAX_LIGHTS);
    rlSetUniform(res.locations.shadow_atlas_size, shadow_atlas_size, RL_SHADER_UNIFORM_VEC2, 1);
    rlSetUniform(res.locations.shadow_tile_size, &shadow_tile_size, RL_SHADER_UNIFORM_FLOAT, 1);
    rlSetUniform(res.locations.shadow_tile_columns, &shadow_tile_columns, RL_SHADER_UNIFORM_INT, 1);
    raster_renderer_upload_lights(&res);
    rlDisableShader();
    raster_renderer_draw_shadow_atlas(&res);
    return res;
}

static void raster_renderer_draw_shadow_atlas(RasterRenderer* self) {
    assert(self != NULL);
    if (self->shadow.shadow_count == 0) return;

    rlDrawRenderBatchActive();
    int viewport_width = rlGetFramebufferWidth();
    int viewport_height = rlGetFramebufferHeight();

    rlEnableFramebuffer(self->shadow.fbo_id);
    rlDisableColorBlend();
    rlEnableDepthTest();
    rlEnableDepthMask();
    rlDisableBackfaceCulling();
    rlClearColor(255, 255, 255, 255);

    rlEnableShader(self->shadow_shader_program);
    rlEnableVertexArray(self->mesh.vao_id);
    for (int i = 0; i < RASTER_MAX_LIGHTS; ++i) {
        int tile = self->shadow.light_tile[i];
        if (tile < 0) continue;

        int col = tile % self->shadow.tile_columns;
        int row = tile / self->shadow.tile_columns;
        int x = col * RASTER_SHADOW_TILE_SIZE;
        int y = row * RASTER_SHADOW_TILE_SIZE;

        Matrix light_view_proj = raster_matrix_from_pt(&self->shadow.light_view_proj[i]);
        rlSetUniformMatrix(self->shadow_light_view_proj_location, light_view_proj);
        rlViewport(x, y, RASTER_SHADOW_TILE_SIZE, RASTER_SHADOW_TILE_SIZE);
        rlEnableScissorTest();
        rlScissor(x, y, RASTER_SHADOW_TILE_SIZE, RASTER_SHADOW_TILE_SIZE);
        rlClearScreenBuffers();
        rlDisableScissorTest();
        rlDrawVertexArrayElements(0, self->mesh.index_count, NULL);
    }
    rlDisableVertexArray();
    rlDisableShader();

    rlDisableFramebuffer();
    rlViewport(0, 0, viewport_width, viewport_height);
}

static void raster_renderer_draw_sky(RasterRenderer* self, const PT_Camera* cam) {
    assert(self != NULL && cam != NULL);
    rlDrawRenderBatchActive();
    rlDisableColorBlend();
    rlDisableDepthTest();
    rlDisableDepthMask();
    rlDisableBackfaceCulling();

    float forward[3] = {(float)cam->forward.x, (float)cam->forward.y, (float)cam->forward.z};
    float right[3] = {(float)cam->right.x, (float)cam->right.y, (float)cam->right.z};
    float up[3] = {(float)cam->up.x, (float)cam->up.y, (float)cam->up.z};
    float tan_half_fov = (float)tan(cam->vfov * 0.5 * PT_PI / 180.0);
    float aspect = (float)cam->aspect;
    int projection_kind = (int)cam->kind;

    rlEnableShader(self->sky_shader_program);
    rlSetUniform(self->sky_locations.forward, forward, RL_SHADER_UNIFORM_VEC3, 1);
    rlSetUniform(self->sky_locations.right, right, RL_SHADER_UNIFORM_VEC3, 1);
    rlSetUniform(self->sky_locations.up, up, RL_SHADER_UNIFORM_VEC3, 1);
    rlSetUniform(self->sky_locations.tan_half_fov, &tan_half_fov, RL_SHADER_UNIFORM_FLOAT, 1);
    rlSetUniform(self->sky_locations.aspect, &aspect, RL_SHADER_UNIFORM_FLOAT, 1);
    rlSetUniform(self->sky_locations.projection_kind, &projection_kind, RL_SHADER_UNIFORM_INT, 1);

    rlEnableVertexArray(self->sky_vao_id);
    rlDrawVertexArray(0, 3);
    rlDisableVertexArray();
    rlDisableShader();
    rlEnableDepthMask();
}

void raster_renderer_draw(RasterRenderer* self, const PT_Camera* cam) {
    assert(self != NULL && cam != NULL);
    raster_renderer_draw_sky(self, cam);

    rlDrawRenderBatchActive();
    rlDisableColorBlend();
    rlEnableShader(self->shader_program);

    PT_Matrix4D m = PT_MATRIX4D_IDENTITY, v, p;
    v = pt_camera_view_matrix(cam);
    p = pt_camera_projection_matrix(cam);

    Matrix model_mat = raster_matrix_from_pt(&m), view_mat = raster_matrix_from_pt(&v),
           proj_mat = raster_matrix_from_pt(&p);

    rlSetUniformMatrix(self->locations.model_mat, model_mat);
    rlSetUniformMatrix(self->locations.view_mat, view_mat);
    rlSetUniformMatrix(self->locations.proj_mat, proj_mat);

    int mode = (int)self->view_mode;
    float near = (float)cam->near_plane;
    float far = (float)cam->far_plane;
    float camera_position[3] = {(float)cam->ori.x, (float)cam->ori.y, (float)cam->ori.z};
    rlSetUniform(self->locations.view_mode, &mode, RL_SHADER_UNIFORM_INT, 1);
    rlSetUniform(self->locations.near_plane, &near, RL_SHADER_UNIFORM_FLOAT, 1);
    rlSetUniform(self->locations.far_plane, &far, RL_SHADER_UNIFORM_FLOAT, 1);
    rlSetUniform(self->locations.camera_position, camera_position, RL_SHADER_UNIFORM_VEC3, 1);

    rlEnableDepthTest();
    rlEnableDepthMask();
    rlDisableBackfaceCulling();

    rlActiveTextureSlot(3);
    rlEnableTexture(self->shadow.target_texture_id != 0 ? self->shadow.target_texture_id : rlGetTextureIdDefault());
    rlEnableVertexArray(self->mesh.vao_id);
    int obj_size = self->scene.objects.size;
    for (int i = 0; i < obj_size; ++i) {
        const PT_RasterObject* obj = (const PT_RasterObject*)pt_list_get_const(&self->scene.objects, i);
        assert(obj != NULL);
        const PT_RasterMaterial* mat =
            (const PT_RasterMaterial*)pt_list_get_const(&self->scene.materials, obj->material_index);
        assert(mat != NULL);

        float ambient[3] = {(float)mat->ambient.r, (float)mat->ambient.g, (float)mat->ambient.b};
        float diffuse[3] = {(float)mat->diffuse.r, (float)mat->diffuse.g, (float)mat->diffuse.b};
        float specular[3] = {(float)mat->specular.r, (float)mat->specular.g, (float)mat->specular.b};
        float shininess = (float)mat->shininess;
        float emission[3] = {(float)mat->emission.r, (float)mat->emission.g, (float)mat->emission.b};

        rlSetUniform(self->locations.ambient, ambient, RL_SHADER_UNIFORM_VEC3, 1);
        rlSetUniform(self->locations.diffuse, diffuse, RL_SHADER_UNIFORM_VEC3, 1);
        rlSetUniform(self->locations.specular, specular, RL_SHADER_UNIFORM_VEC3, 1);
        rlSetUniform(self->locations.shininess, &shininess, RL_SHADER_UNIFORM_FLOAT, 1);
        rlSetUniform(self->locations.emission, emission, RL_SHADER_UNIFORM_VEC3, 1);

        int has_color_texture = mat->color_texture >= 0 ? 1 : 0;
        int has_normal_texture = mat->normal_texture >= 0 ? 1 : 0;
        int has_emission_texture = mat->emission_texture >= 0 ? 1 : 0;
        unsigned int color_texture_id = rlGetTextureIdDefault();
        unsigned int normal_texture_id = rlGetTextureIdDefault();
        unsigned int emission_texture_id = rlGetTextureIdDefault();
        if (has_color_texture) {
            assert(mat->color_texture < self->scene.textures.size);
            color_texture_id = self->texture_ids[mat->color_texture];
        }
        if (has_normal_texture) {
            assert(mat->normal_texture < self->scene.textures.size);
            normal_texture_id = self->texture_ids[mat->normal_texture];
        }
        if (has_emission_texture) {
            assert(mat->emission_texture < self->scene.textures.size);
            emission_texture_id = self->texture_ids[mat->emission_texture];
        }

        rlSetUniform(self->locations.has_color_texture, &has_color_texture, RL_SHADER_UNIFORM_INT, 1);
        rlSetUniform(self->locations.has_normal_texture, &has_normal_texture, RL_SHADER_UNIFORM_INT, 1);
        rlSetUniform(self->locations.has_emission_texture, &has_emission_texture, RL_SHADER_UNIFORM_INT, 1);
        rlActiveTextureSlot(0);
        rlEnableTexture(color_texture_id);
        rlActiveTextureSlot(1);
        rlEnableTexture(normal_texture_id);
        rlActiveTextureSlot(2);
        rlEnableTexture(emission_texture_id);

        rlDrawVertexArrayElements(obj->begin, obj->end - obj->begin, NULL);
    }
    rlDisableVertexArray();

    rlActiveTextureSlot(3);
    rlEnableTexture(rlGetTextureIdDefault());
    rlActiveTextureSlot(2);
    rlEnableTexture(rlGetTextureIdDefault());
    rlActiveTextureSlot(1);
    rlEnableTexture(rlGetTextureIdDefault());
    rlActiveTextureSlot(0);
    rlEnableTexture(rlGetTextureIdDefault());
    rlDisableDepthTest();
    rlDisableShader();
}

void raster_renderer_destroy(RasterRenderer* self) {
    assert(self != NULL);
    int texture_cnt = self->scene.textures.size;
    for (int i = 0; i < texture_cnt; ++i) {
        rlUnloadTexture(self->texture_ids[i]);
    }
    free(self->texture_ids);
    if (self->shadow.fbo_id != 0) rlUnloadFramebuffer(self->shadow.fbo_id);
    if (self->shadow.target_texture_id != 0) rlUnloadTexture(self->shadow.target_texture_id);
    rlUnloadShaderProgram(self->shadow_shader_program);
    rlUnloadVertexArray(self->sky_vao_id);
    rlUnloadShaderProgram(self->sky_shader_program);
    rlUnloadVertexArray(self->mesh.vao_id);
    rlUnloadVertexBuffer(self->mesh.vbo_id);
    rlUnloadVertexBuffer(self->mesh.ebo_id);
    rlUnloadShaderProgram(self->shader_program);
    pt_raster_scene_destroy(&self->scene);
    *self = (RasterRenderer){0};
}
