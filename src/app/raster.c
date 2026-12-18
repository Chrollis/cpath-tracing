#include "raster.h"
#include <assert.h>
#include <memory.h>
#include <rlgl.h>
#include <stdlib.h>
#include "fragment_shader.h"
#include "vertex_shader.h"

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
    int v_size = res.scene.vertices.size;
    assert(v_size < UINT16_MAX);
    int i_size = res.scene.indices.size;

    res.shader_program = rlLoadShaderProgram(vertex_shader, fragment_shader);
    assert(res.shader_program != 0);
    res.view_location = rlGetLocationUniform(res.shader_program, "uView");
    res.model_location = rlGetLocationUniform(res.shader_program, "uModel");
    res.projection_location = rlGetLocationUniform(res.shader_program, "uProjection");
    assert(res.view_location != -1 && res.model_location != -1 && res.projection_location != -1);
    res.view_mode_location = rlGetLocationUniform(res.shader_program, "uViewMode");
    assert(res.view_mode_location != -1);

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

    PT_CameraBasis basis = pt_camera_get_basis(cam);
    PT_Matrix4D m = PT_MATRIX4D_IDENTITY, v, p;
    v = pt_camera_view_matrix(cam, &basis);
    p = pt_camera_projection_matrix(cam);

    Matrix model_mat = raster_matrix_from_pt(&m), view_mat = raster_matrix_from_pt(&v),
           proj_mat = raster_matrix_from_pt(&p);

    rlSetUniformMatrix(self->model_location, model_mat);
    rlSetUniformMatrix(self->view_location, view_mat);
    rlSetUniformMatrix(self->projection_location, proj_mat);

    int mode = (int)self->view_mode;
    rlSetUniform(self->view_mode_location, &mode, RL_SHADER_UNIFORM_INT, 1);

    rlEnableDepthTest();
    rlEnableDepthMask();
    rlDisableBackfaceCulling();

    rlEnableVertexArray(self->mesh.vao_id);
    rlDrawVertexArrayElements(0, self->mesh.index_count, NULL);
    rlDisableVertexArray();

    rlDisableDepthTest();
    rlDisableShader();
}

void raster_renderer_destroy(RasterRenderer* self) {
    assert(self != NULL);
    rlUnloadVertexArray(self->mesh.vao_id);
    rlUnloadVertexBuffer(self->mesh.vbo_id);
    rlUnloadVertexBuffer(self->mesh.ebo_id);
    rlUnloadShaderProgram(self->shader_program);
    pt_raster_scene_destroy(&self->scene);
    *self = (RasterRenderer){0};
}