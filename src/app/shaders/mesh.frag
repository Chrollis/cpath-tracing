#version 330

#define MAX_LIGHTS 16  // Must match RASTER_MAX_LIGHTS in raster.h.

in vec3 world_normal;
in vec3 world_position;
in float view_depth;

uniform int uViewMode;
uniform float uNearPlane;
uniform float uFarPlane;

uniform vec3 uCameraPosition;
uniform int uLightCount;
uniform int uLightKind[MAX_LIGHTS];
uniform vec3 uLightPosDir[MAX_LIGHTS];
uniform vec3 uLightColor[MAX_LIGHTS];
uniform vec3 uLightAttenuation[MAX_LIGHTS];

uniform vec3 uAmbient;
uniform vec3 uDiffuse;
uniform vec3 uSpecular;
uniform float uShininess;
uniform vec3 uEmission;

out vec4 final_color;

void main() {
    if (uViewMode == 0) {
        vec3 normal = normalize(world_normal);
        if (!gl_FrontFacing) {
            normal = -normal;
        }
        final_color = vec4(normal * 0.5 + 0.5, 1.0);
    } else if (uViewMode == 1) {
        float t = clamp((view_depth - uNearPlane) / (uFarPlane - uNearPlane), 0.0, 1.0);
        t = log(2 * t + 1) / log(3);
        final_color = vec4(vec3(1.0 - t), 1.0);
    } else {
        vec3 V = normalize(uCameraPosition - world_position);
        vec3 N = normalize(world_normal);
        if(!gl_FrontFacing){
            N = -N;
        }
        vec3 color = uEmission + uAmbient * 0.05;

        for(int i = 0; i < uLightCount; ++i){
            vec3 L;
            float attenuation = 1.0;
            if(uLightKind[i] == 0){
                vec3 offset = uLightPosDir[i] - world_position;
                float distance = length(offset);
                if(distance <= 0.0001){
                    continue;
                }
                L = offset / distance;

                vec3 a = uLightAttenuation[i];
                float denominator = max(a.x + a.y * distance + a.z * distance * distance, 0.0001);
                attenuation = 1.0 / denominator;
            } else {
                L = normalize(-uLightPosDir[i]);
            }

            float ndotl = max(dot(N, L), 0.0);
            vec3 radiance = uLightColor[i] * attenuation;
            color += uDiffuse * ndotl * radiance;

            if(ndotl > 0.0) {
                vec3 H = normalize(V + L);
                float ndoth = max(dot(N, H), 0.0);
                color += uSpecular * pow(ndoth, uShininess) * radiance;
            }
        }

        final_color = vec4(color, 1.0);
    }
}
