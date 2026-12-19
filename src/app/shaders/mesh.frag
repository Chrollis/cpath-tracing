#version 330

#include "common/tonemap.glsl"

#define MAX_LIGHTS 16  // Must match RASTER_MAX_LIGHTS.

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
uniform sampler2D uEmissionTexture;
uniform int uHasEmissionTexture;

uniform sampler2D uShadowAtlas;
uniform int uShadowTile[MAX_LIGHTS];
uniform mat4 uShadowMatrices[MAX_LIGHTS];
uniform vec2 uShadowAtlasSize;
uniform float uShadowTileSize;
uniform int uShadowTileColumns;

out vec4 final_color;

float shadow_visibility(int light_index, int tile, vec3 position, float ndotl) {
    vec4 light_clip = uShadowMatrices[light_index] * vec4(position, 1.0);
    vec3 coord = light_clip.xyz / light_clip.w;
    coord = coord * 0.5 + 0.5;
    if (coord.x <= 0.0 || coord.x >= 1.0 || coord.y <= 0.0 || coord.y >= 1.0 ||
        coord.z <= 0.0 || coord.z >= 1.0) {
        return 1.0;
    }

    float bias = max(0.0015 * (1.0 - ndotl), 0.0006);
    vec2 tile_origin =
        vec2(float(tile % uShadowTileColumns), float(tile / uShadowTileColumns)) *
        uShadowTileSize;
    vec2 local = coord.xy * uShadowTileSize;
    float lit = 0.0;
    for (int y = -1; y <= 1; ++y) {
        for (int x = -1; x <= 1; ++x) {
            vec2 pixel = clamp(
                local + vec2(float(x), float(y)) * 4.0,
                vec2(0.5),
                vec2(uShadowTileSize - 0.5));
            float closest = texture(uShadowAtlas, (tile_origin + pixel) / uShadowAtlasSize).r;
            lit += coord.z - bias <= closest ? 1.0 : 0.0;
        }
    }
    return lit / 9.0;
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
        vec3 emission = uEmission;
        if (uHasEmissionTexture != 0) {
            vec4 emission_sample = texture(uEmissionTexture, frag_uv);
            emission *= emission_sample.rgb * emission_sample.a;
        }
        vec3 color = emission + ambient * 0.05;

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
            int tile = uShadowTile[i];
            if (tile >= 0) {
                radiance *= shadow_visibility(i, tile, world_position, ndotl);
            }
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
