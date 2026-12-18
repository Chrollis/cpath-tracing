#version 330

in vec3 world_normal;

uniform int uViewMode;

out vec4 final_color;

void main() {
    if (uViewMode == 0) {
        vec3 normal = normalize(world_normal);

        if (!gl_FrontFacing) {
            normal = -normal;
        }

        final_color = vec4(normal * 0.5 + 0.5, 1.0);
    } else if (uViewMode == 1) {
        final_color = vec4(1.0);
    } else {
        final_color = vec4(1.0);
    }
}
