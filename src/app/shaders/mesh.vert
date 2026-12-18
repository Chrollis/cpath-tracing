#version 330

layout(location = 0) in vec3 vertex_position;
layout(location = 1) in vec3 vertex_normal;

uniform mat4 uModel;
uniform mat4 uView;
uniform mat4 uProjection;

out vec3 world_normal;
out float view_depth;

void main() {
    vec4 world_position = uModel * vec4(vertex_position, 1.0);
    vec4 view_position = uView * world_position;

    world_normal = mat3(uModel) * vertex_normal;
    view_depth = -view_position.z;

    gl_Position = uProjection * view_position;
}