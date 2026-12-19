#version 330

#define MAX_LIGHTS 16  // Must match RASTER_MAX_LIGHTS in raster.h.

in vec3 world_normal;
in vec3 world_position;
in float view_depth;
in vec2 frag_uv;
in vec3 world_tangent;
in vec3 world_bitangent;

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

uniform sampler2D uColorTexture;
uniform int uHasColorTexture;
uniform sampler2D uNormalTexture;
uniform int uHasNormalTexture;

out vec4 final_color;

vec3 tonemap(vec3 color) {
    float luminance = dot(color, vec3(0.2126, 0.7152, 0.0722));
    float mapped = luminance / (1.0 + luminance);
    return color * (mapped / (luminance + 1e-6));
}

vec3 linear_to_srgb(vec3 color) {
    color = clamp(color, 0.0, 1.0);
    vec3 low = color * 12.92;
    vec3 high = 1.055 * pow(color, vec3(1.0 / 2.4)) - 0.055;
    return mix(low, high, step(vec3(0.0031308), color));
}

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
        vec3 geometric_normal = normalize(world_normal);
        if(!gl_FrontFacing){
            geometric_normal = -geometric_normal;
        }

        vec3 N = geometric_normal;
        if(uHasNormalTexture != 0){
            vec3 T_raw = world_tangent -
            geometric_normal * dot(geometric_normal, world_tangent);

            vec3 T = normalize(T_raw);
            float handedness = dot(world_bitangent, cross(geometric_normal, world_tangent)) < 0.0 ? -1.0 : 1.0;
            vec3 B = normalize(cross(geometric_normal, T)) * handedness;

            vec3 tangent_normal = texture(uNormalTexture, frag_uv).xyz;
            N = normalize(T * tangent_normal.x + B * tangent_normal.y + geometric_normal * tangent_normal.z);
        }

        vec3 texture_color = vec3(1.0);
        if (uHasColorTexture != 0) {
            texture_color = texture(uColorTexture, frag_uv).rgb;
        }

        vec3 ambient = uAmbient * texture_color;
        vec3 diffuse = uDiffuse * texture_color;
        vec3 specular = uSpecular * texture_color;
        vec3 color = uEmission + ambient * 0.05;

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
            color += diffuse * ndotl * radiance;

            if(ndotl > 0.0) {
                vec3 H = normalize(V + L);
                float ndoth = max(dot(N, H), 0.0);
                color += specular * pow(ndoth, uShininess) * radiance;
            }
        }

        final_color = vec4(linear_to_srgb(tonemap(color)), 1.0);
    }
}
