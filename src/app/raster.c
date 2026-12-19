#include "raster.h"
#include <assert.h>
#include <memory.h>
#include <rlgl.h>
#include <stdlib.h>
#include "fragment_shader.h"
#include "vertex_shader.h"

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
}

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

    res.shader_program = rlLoadShaderProgram(vertex_shader, fragment_shader);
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

    raster_uniform_location_assert(&res.locations);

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
    rlEnableShader(res.shader_program);
    rlSetUniform(res.locations.color_texture, &color_texture_slot, RL_SHADER_UNIFORM_INT, 1);
    rlSetUniform(res.locations.normal_texture, &normal_texture_slot, RL_SHADER_UNIFORM_INT, 1);
    raster_renderer_upload_lights(&res);
    rlDisableShader();
    return res;
}

static Matrix raster_matrix_from_pt(const PT_Matrix4D* matrix) {
    const double* d = matrix->data;
    Matrix result = {
        (float)d[0], (float)d[1], (float)d[2],  (float)d[3],  (float)d[4],  (float)d[5],  (float)d[6],  (float)d[7],
        (float)d[8], (float)d[9], (float)d[10], (float)d[11], (float)d[12], (float)d[13], (float)d[14], (float)d[15],
    };
    return result;
}

void raster_renderer_draw(RasterRenderer* self, const PT_Camera* cam) {
    assert(self != NULL && cam != NULL);
    rlDrawRenderBatchActive();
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
        unsigned int color_texture_id = rlGetTextureIdDefault();
        unsigned int normal_texture_id = rlGetTextureIdDefault();
        if (has_color_texture) {
            assert(mat->color_texture < self->scene.textures.size);
            color_texture_id = self->texture_ids[mat->color_texture];
        }
        if (has_normal_texture) {
            assert(mat->normal_texture < self->scene.textures.size);
            normal_texture_id = self->texture_ids[mat->normal_texture];
        }

        rlSetUniform(self->locations.has_color_texture, &has_color_texture, RL_SHADER_UNIFORM_INT, 1);
        rlSetUniform(self->locations.has_normal_texture, &has_normal_texture, RL_SHADER_UNIFORM_INT, 1);
        rlActiveTextureSlot(0);
        rlEnableTexture(color_texture_id);
        rlActiveTextureSlot(1);
        rlEnableTexture(normal_texture_id);

        rlDrawVertexArrayElements(obj->begin, obj->end - obj->begin, NULL);
    }
    rlDisableVertexArray();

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
    rlUnloadVertexArray(self->mesh.vao_id);
    rlUnloadVertexBuffer(self->mesh.vbo_id);
    rlUnloadVertexBuffer(self->mesh.ebo_id);
    rlUnloadShaderProgram(self->shader_program);
    pt_raster_scene_destroy(&self->scene);
    *self = (RasterRenderer){0};
}
