#version 330

out vec4 final_color;

void main() {
    final_color = vec4(gl_FragCoord.z, 0.0, 0.0, 1.0);
}
