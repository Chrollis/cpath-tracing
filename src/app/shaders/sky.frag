#version 330

#include "common/tonemap.glsl"

in vec2 screen_ndc;

uniform vec3 uCameraForward;
uniform vec3 uCameraRight;
uniform vec3 uCameraUp;
uniform float uTanHalfFov;
uniform float uAspect;
uniform int uProjectionKind;

out vec4 final_color;

void main() {
    vec3 dir;
    if (uProjectionKind == 0) {
        dir = normalize(
            uCameraForward +
            uCameraRight * (screen_ndc.x * uAspect * uTanHalfFov) +
            uCameraUp * (screen_ndc.y * uTanHalfFov));
    } else {
        dir = normalize(uCameraForward);
    }

    float t = 0.5 * (dir.y + 1.0);
    vec3 sky = mix(vec3(0.1, 0.15, 0.25), vec3(0.5, 0.7, 1.0), t);
    final_color = vec4(linear_to_srgb(tonemap(sky)), 1.0);
}
