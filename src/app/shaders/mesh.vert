#version 330

layout(location = 0) in vec3 vertex_position;
layout(location = 1) in vec3 vertex_normal;
layout(location = 2) in vec3 vertex_tangent;
layout(location = 3) in vec3 vertex_bitangent;
layout(location = 4) in vec2 vertex_uv;

uniform mat4 uModelMat;
uniform mat4 uViewMat;
uniform mat4 uProjMat;

out vec3 world_normal;
out vec3 world_position;
out float view_depth;
out vec2 frag_uv;
out vec3 world_tangent;
out vec3 world_bitangent;

void main() {
    vec4 world_pos = uModelMat * vec4(vertex_position, 1.0);
    vec4 view_pos = uViewMat * world_pos;

    world_normal = mat3(uModelMat) * vertex_normal;
    world_position = world_pos.xyz;
    view_depth = -view_pos.z;
    frag_uv = vertex_uv;
    world_tangent = mat3(uModelMat) * vertex_tangent;
    world_bitangent = mat3(uModelMat) * vertex_bitangent;

    gl_Position = uProjMat * view_pos;
}