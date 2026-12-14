#include "pt_material.h"
#include <math.h>
#include "assert.h"

ColorSample material_sample_color(
    const Material* material, const ColorTexture* color_texture, const HitRecord* hit) {
    assert(material != NULL && hit != NULL);

    ColorSample result = {
        material->base_color,
        material->opacity,
    };

    if (color_texture != NULL) {
        ColorSample texture = color_texture_sample(color_texture, hit);

        result.rgb = color_mul(result.rgb, texture.rgb);
        result.alpha *= texture.alpha;
    }

    return result;
}

Vector3D material_shading_normal(const Material* material, const NormalTexture* normal_texture, const HitRecord* hit) {
    assert(material != NULL && hit != NULL);

    if (normal_texture == NULL) {
        return hit->normal;
    }

    return normal_texture_sample(normal_texture, hit);
}

bool material_scatter(
    const Material* material,
    const ColorTexture* color_texture,
    const NormalTexture* normal_texture,
    const HitRecord* rec,
    Ray incoming,
    XorRng* rng,
    Color* attenuation,
    Ray* outgoing) {
    assert(material != NULL && rec != NULL && rng != NULL);
    assert(attenuation != NULL && outgoing != NULL);

    Vector3D shading_normal = material_shading_normal(material, normal_texture, rec);
    ColorSample sample_color = material_sample_color(material, color_texture, rec);

    if (vector3d_dot(shading_normal, incoming.dir) > 0.0) {
        shading_normal = vector3d_mul(shading_normal, -1.0);
    }

    switch (material->kind) {
        case MATERIAL_LAMBERTIAN:
            if (sample_color.alpha < 1.0 && xor_rng_rand(rng) >= sample_color.alpha) {
                *outgoing = ray_offset(ray_create(rec->point, incoming.dir), RAY_OFFSET);
            } else {
                Vector3D scatter_dir = vector3d_add(shading_normal, xor_rng_rand_on_hemisphere(rng, shading_normal));
                if (vector3d_norm(scatter_dir) < EPS) {
                    scatter_dir = shading_normal;
                }
                *outgoing = ray_offset(ray_create(rec->point, scatter_dir), RAY_OFFSET);
            }
            *attenuation = sample_color.rgb;
            return true;
        case MATERIAL_METAL:
            if (sample_color.alpha < 1.0 && xor_rng_rand(rng) >= sample_color.alpha) {
                *outgoing = ray_offset(ray_create(rec->point, incoming.dir), RAY_OFFSET);
            } else {
                Vector3D reflect_dir = reflect(incoming.dir, shading_normal);
                if (material->as.metal.fuzziness > 0.0) {
                    reflect_dir = vector3d_add(
                        reflect_dir, vector3d_mul(xor_rng_rand_in_unit_sphere(rng), material->as.metal.fuzziness));
                }
                if (vector3d_dot(reflect_dir, shading_normal) < EPS) {
                    return false;
                }
                *outgoing = ray_offset(ray_create(rec->point, reflect_dir), RAY_OFFSET);
            }
            *attenuation = sample_color.rgb;
            return true;
        case MATERIAL_DIELECTRIC: {
            Vector3D outward_normal;
            double ni_over_nt, cosine, reflect_prob;

            if (vector3d_dot(incoming.dir, shading_normal) < EPS) {
                outward_normal = shading_normal;
                ni_over_nt = 1.0 / material->as.dielectric.refraction_index;
                cosine = -vector3d_dot(incoming.dir, shading_normal);
            } else {
                outward_normal = vector3d_mul(shading_normal, -1.0);
                ni_over_nt = material->as.dielectric.refraction_index;
                cosine = material->as.dielectric.refraction_index * vector3d_dot(incoming.dir, shading_normal);
            }

            Vector3D refract_dir;
            if (refract(incoming.dir, outward_normal, ni_over_nt, &refract_dir)) {
                reflect_prob = schlick(cosine, material->as.dielectric.refraction_index);
            } else {
                reflect_prob = 1.0;
            }

            if (xor_rng_rand(rng) < reflect_prob) {
                Vector3D reflect_dir = reflect(incoming.dir, shading_normal);
                *outgoing = ray_offset(ray_create(rec->point, reflect_dir), RAY_OFFSET);
                *attenuation = (Color){1.0, 1.0, 1.0};
            } else {
                *outgoing = ray_offset(ray_create(rec->point, refract_dir), RAY_OFFSET);
                double t_inside = vector3d_norm(vector3d_sub(rec->point, outgoing->ori));
                double absorption = exp(-material->as.dielectric.absorption_strength * t_inside);
                *attenuation = color_scale(sample_color.rgb, absorption);
            }
            return true;
        }
    }
    return false;
}
