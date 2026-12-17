#include "pt_pbr.h"
#include <assert.h>
#include <math.h>

PT_ColorSample pt_pbr_sample_color(
    const PT_PBRMaterial* material, const PT_HitRecord* hit, const PT_ColorTexture* color_texture) {
    assert(material != NULL && hit != NULL);
    PT_ColorSample raw = {material->base_color, material->opacity};
    if (color_texture != NULL) {
        PT_ColorSample tex = pt_color_texture_sample(color_texture, hit);
        raw.rgb = pt_color_cw_mul(raw.rgb, tex.rgb);
        raw.alpha *= tex.alpha;
    }
    return raw;
}

PT_Vector3D pt_pbr_sample_normal(
    const PT_PBRMaterial* material, const PT_HitRecord* hit, const PT_NormalTexture* normal_texture) {
    assert(material != NULL && hit != NULL);
    if (normal_texture != NULL) {
        return pt_normal_texture_sample(normal_texture, hit);
    } else {
        return hit->normal;
    }
}

PT_Color pt_pbr_sample_emission(
    const PT_PBRMaterial* material, const PT_HitRecord* hit, const PT_ColorTexture* emission_texture) {
    assert(material != NULL && hit != NULL);
    if (emission_texture == NULL) {
        return pt_color_mul(material->emission_color, material->emission_strength);
    }

    PT_ColorSample tex = pt_color_texture_sample(emission_texture, hit);
    PT_Color emission = pt_color_cw_mul(material->emission_color, tex.rgb);
    emission = pt_color_mul(emission, material->emission_strength * tex.alpha);
    return emission;
}

PT_PBRProperties pt_pbr_sample_properties(
    const PT_PBRMaterial* material,
    const PT_HitRecord* hit,
    const PT_Texture* at_texture,
    const PT_Texture* imrt_texture) {
    assert(material != NULL && hit != NULL);
    PT_PBRProperties raw = material->properties;
    if (at_texture != NULL) {
        PT_ColorSample tex = pt_texture_sample(at_texture, hit);
        raw.absorption = pt_color_cw_mul(raw.absorption, tex.rgb);
        raw.transmission *= tex.alpha;
    }
    if (imrt_texture != NULL) {
        PT_ColorSample tex = pt_texture_sample(imrt_texture, hit);
        raw.ior = 1.0 + tex.rgb.r * (raw.ior - 1.0);  // i == 0, vacuum; i == 1, raw.ior
        raw.metallic *= tex.rgb.g;
        raw.roughness *= tex.rgb.b;
        raw.thickness *= tex.alpha;
    }
    return raw;
}

bool pt_pbr_scatter(
    PT_ColorSample color,
    PT_Vector3D normal,
    PT_PBRProperties props,
    const PT_HitRecord* hit,
    PT_Ray incoming,
    double ior_incident,
    double ior_transmitted,
    PT_XorRng* rng,
    PT_PBRScatterResult* result) {
    assert(hit != NULL && rng != NULL && result != NULL);

    if (color.alpha < 1.0 && pt_xor_rng_rand(rng) >= color.alpha) {
        result->outgoing = pt_ray_offset_create(hit->point, incoming.dir, PT_RAY_OFFSET);
        result->attenuation = PT_COLOR_WHITE;
        result->event = PT_PBR_EVENT_PASS_THROUGH;
        return true;
    }

    double p_metal = props.metallic;
    double p_dielectric = (1 - p_metal) * props.transmission;
    double prob = pt_xor_rng_rand(rng);
    double cos_i = pt_clamp(-pt_vector3d_dot(incoming.dir, normal), 0.0, 1.0);

    if (prob < p_metal) {
        PT_Vector3D reflected = pt_reflect(incoming.dir, normal);
        double fuzziness = props.roughness * props.roughness;

        if (fuzziness > 0.0) {
            reflected = pt_vector3d_add(reflected, pt_vector3d_mul(pt_xor_rng_rand_in_unit_sphere(rng), fuzziness));
        }
        if (pt_vector3d_dot(reflected, normal) < 0.0) {
            return false;
        }
        result->outgoing = pt_ray_offset_create(hit->point, reflected, PT_RAY_OFFSET);
        result->attenuation = color.rgb;
        result->event = PT_PBR_EVENT_REFLECT;
    } else if (prob > p_metal + p_dielectric) {
        PT_Vector3D scattered = pt_xor_rng_rand_cosine_direction(rng, normal);
        result->outgoing = pt_ray_offset_create(hit->point, scattered, PT_RAY_OFFSET);
        result->attenuation = color.rgb;
        result->event = PT_PBR_EVENT_REFLECT;
    } else {
        double eta = ior_incident / ior_transmitted;
        double r0 = (ior_incident - ior_transmitted) / (ior_incident + ior_transmitted);
        r0 = r0 * r0;
        double fresnel = r0 + (1.0 - r0) * pow(1.0 - cos_i, 5.0);
        PT_Vector3D refracted;
        if (!pt_refract(incoming.dir, normal, eta, &refracted)) {
            fresnel = 1.0;
        }
        if (pt_xor_rng_rand(rng) < fresnel) {
            PT_Vector3D reflected = pt_reflect(incoming.dir, normal);
            result->outgoing = pt_ray_offset_create(hit->point, reflected, PT_RAY_OFFSET);
            result->attenuation = PT_COLOR_WHITE;
            result->event = PT_PBR_EVENT_REFLECT;
        } else {
            result->outgoing = pt_ray_offset_create(hit->point, refracted, PT_RAY_OFFSET);
            result->attenuation = PT_COLOR_WHITE;
            result->event = PT_PBR_EVENT_TRANSMIT;
        }
    }
    return true;
}
