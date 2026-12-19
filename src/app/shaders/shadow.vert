#version 330

layout(location = 0) in vec3 vertex_position;

uniform mat4 uLightViewProj;

void main() {
    gl_Position = uLightViewProj * vec4(vertex_position, 1.0);
}
