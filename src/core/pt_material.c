#include "pt_material.h"
#include <math.h>
#include "assert.h"

PT_ColorSample pt_material_sample_color(
    const PT_Material* material, const PT_ColorTexture* color_texture, const PT_HitRecord* hit) {
    assert(material != NULL && hit != NULL);

    PT_ColorSample result = {
        material->base_color,
        material->opacity,
    };

    if (color_texture != NULL) {
        PT_ColorSample texture = pt_color_texture_sample(color_texture, hit);

        result.rgb = pt_color_mul(result.rgb, texture.rgb);
        result.alpha *= texture.alpha;
    }

    return result;
}

PT_Vector3D pt_material_shading_normal(const PT_Material* material, const PT_NormalTexture* normal_texture, const PT_HitRecord* hit) {
    assert(material != NULL && hit != NULL);

    if (normal_texture == NULL) {
        return hit->normal;
    }

    return pt_normal_texture_sample(normal_texture, hit);
}

bool pt_material_scatter(
    const PT_Material* material,
    const PT_ColorTexture* color_texture,
    const PT_NormalTexture* normal_texture,
    const PT_HitRecord* rec,
    PT_Ray incoming,
    PT_XorRng* rng,
    PT_Color* attenuation,
    PT_Ray* outgoing) {
    assert(material != NULL && rec != NULL && rng != NULL);
    assert(attenuation != NULL && outgoing != NULL);

    PT_Vector3D shading_normal = pt_material_shading_normal(material, normal_texture, rec);
    PT_ColorSample sample_color = pt_material_sample_color(material, color_texture, rec);

    if (pt_vector3d_dot(shading_normal, incoming.dir) > 0.0) {
        shading_normal = pt_vector3d_mul(shading_normal, -1.0);
    }

    switch (material->kind) {
        case PT_MATERIAL_LAMBERTIAN:
            if (sample_color.alpha < 1.0 && pt_xor_rng_rand(rng) >= sample_color.alpha) {
                *outgoing = pt_ray_offset(pt_ray_create(rec->point, incoming.dir), PT_RAY_OFFSET);
            } else {
                PT_Vector3D scatter_dir = pt_vector3d_add(shading_normal, pt_xor_rng_rand_on_hemisphere(rng, shading_normal));
                if (pt_vector3d_norm(scatter_dir) < PT_EPS) {
                    scatter_dir = shading_normal;
                }
                *outgoing = pt_ray_offset(pt_ray_create(rec->point, scatter_dir), PT_RAY_OFFSET);
            }
            *attenuation = sample_color.rgb;
            return true;
        case PT_MATERIAL_METAL:
            if (sample_color.alpha < 1.0 && pt_xor_rng_rand(rng) >= sample_color.alpha) {
                *outgoing = pt_ray_offset(pt_ray_create(rec->point, incoming.dir), PT_RAY_OFFSET);
            } else {
                PT_Vector3D reflect_dir = pt_reflect(incoming.dir, shading_normal);
                if (material->as.metal.fuzziness > 0.0) {
                    reflect_dir = pt_vector3d_add(
                        reflect_dir, pt_vector3d_mul(pt_xor_rng_rand_in_unit_sphere(rng), material->as.metal.fuzziness));
                }
                if (pt_vector3d_dot(reflect_dir, shading_normal) < PT_EPS) {
                    return false;
                }
                *outgoing = pt_ray_offset(pt_ray_create(rec->point, reflect_dir), PT_RAY_OFFSET);
            }
            *attenuation = sample_color.rgb;
            return true;
        case PT_MATERIAL_DIELECTRIC: {
            PT_Vector3D outward_normal;
            double ni_over_nt, cosine, reflect_prob;

            if (pt_vector3d_dot(incoming.dir, shading_normal) < PT_EPS) {
                outward_normal = shading_normal;
                ni_over_nt = 1.0 / material->as.dielectric.refraction_index;
                cosine = -pt_vector3d_dot(incoming.dir, shading_normal);
            } else {
                outward_normal = pt_vector3d_mul(shading_normal, -1.0);
                ni_over_nt = material->as.dielectric.refraction_index;
                cosine = material->as.dielectric.refraction_index * pt_vector3d_dot(incoming.dir, shading_normal);
            }

            PT_Vector3D refract_dir;
            if (pt_refract(incoming.dir, outward_normal, ni_over_nt, &refract_dir)) {
                reflect_prob = pt_schlick(cosine, material->as.dielectric.refraction_index);
            } else {
                reflect_prob = 1.0;
            }

            if (pt_xor_rng_rand(rng) < reflect_prob) {
                PT_Vector3D reflect_dir = pt_reflect(incoming.dir, shading_normal);
                *outgoing = pt_ray_offset(pt_ray_create(rec->point, reflect_dir), PT_RAY_OFFSET);
                *attenuation = (PT_Color){1.0, 1.0, 1.0};
            } else {
                *outgoing = pt_ray_offset(pt_ray_create(rec->point, refract_dir), PT_RAY_OFFSET);
                double t_inside = pt_vector3d_norm(pt_vector3d_sub(rec->point, outgoing->ori));
                double absorption = exp(-material->as.dielectric.absorption_strength * t_inside);
                *attenuation = pt_color_scale(sample_color.rgb, absorption);
            }
            return true;
        }
    }
    return false;
}
