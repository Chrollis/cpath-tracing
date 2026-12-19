#version 330

out vec2 screen_ndc;

void main() {
    vec2 corner = vec2(float((gl_VertexID << 1) & 2), float(gl_VertexID & 2));
    screen_ndc = corner * 2.0 - 1.0;
    gl_Position = vec4(screen_ndc, 1.0, 1.0);
}
