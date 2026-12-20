#include "pt_pbr.h"
#include "pt_assert.h"
#include <math.h>

PT_ColorSample pt_pbr_sample_color(
    const PT_PBRMaterial* material, const PT_HitRecord* hit, const PT_ColorTexture* color_texture) {
    PT_ASSERT(material != NULL && hit != NULL);
    PT_ColorSample raw = {material->base_color, material->opacity};
    if (color_texture != NULL) {
        PT_ColorSample tex = pt_color_texture_sample(color_texture, hit->u, hit->v);
        raw.rgb = pt_color_cw_mul(raw.rgb, tex.rgb);
        raw.alpha *= tex.alpha;
    }
    return raw;
}

PT_Vector3D pt_pbr_sample_normal(
    const PT_PBRMaterial* material, const PT_HitRecord* hit, const PT_NormalTexture* normal_texture) {
    PT_ASSERT(material != NULL && hit != NULL);
    if (normal_texture != NULL) {
        PT_Vector3D tangent_normal =
            pt_normal_texture_sample(normal_texture, hit->u, hit->v);
        return pt_tbn_apply_normal(&hit->tbn, tangent_normal);
    } else {
        return hit->tbn.normal;
    }
}

static void pt_pbr_build_tbn(
    const PT_HitRecord* hit, PT_Vector3D normal, PT_Vector3D* tangent, PT_Vector3D* bitangent) {
    PT_ASSERT(hit != NULL && tangent != NULL && bitangent != NULL);
    double handedness =
        pt_vector3d_dot(hit->tbn.bitangent, pt_vector3d_cross(hit->tbn.normal, hit->tbn.tangent)) < 0.0 ? -1.0 : 1.0;

    PT_Vector3D t =
        pt_vector3d_sub(hit->tbn.tangent, pt_vector3d_mul(normal, pt_vector3d_dot(normal, hit->tbn.tangent)));
    double t_len = pt_vector3d_norm(t);
    if (t_len > PT_EPS) {
        t = pt_vector3d_div(t, t_len);
    } else {
        PT_Vector3D axis = fabs(normal.y) < 0.9 ? (PT_Vector3D){0.0, 1.0, 0.0} : (PT_Vector3D){1.0, 0.0, 0.0};
        t = pt_vector3d_unit(pt_vector3d_cross(normal, axis));
    }

    *tangent = t;
    *bitangent = pt_vector3d_mul(pt_vector3d_cross(normal, t), handedness);
}

PT_TBN pt_pbr_sample_tbn(
    const PT_PBRMaterial* material, const PT_HitRecord* hit, const PT_NormalTexture* normal_texture) {
    PT_ASSERT(material != NULL && hit != NULL);
    PT_TBN tbn = hit->tbn;
    if (normal_texture == NULL) return tbn;

    tbn.normal = pt_pbr_sample_normal(material, hit, normal_texture);
    pt_pbr_build_tbn(hit, tbn.normal, &tbn.tangent, &tbn.bitangent);
    return tbn;
}

PT_Color pt_pbr_sample_emission(
    const PT_PBRMaterial* material, const PT_HitRecord* hit, const PT_ColorTexture* emission_texture) {
    PT_ASSERT(material != NULL && hit != NULL);
    if (emission_texture == NULL) {
        return pt_color_mul(material->emission_color, material->emission_strength);
    }

    PT_ColorSample tex = pt_color_texture_sample(emission_texture, hit->u, hit->v);
    PT_Color emission = pt_color_cw_mul(material->emission_color, tex.rgb);
    emission = pt_color_mul(emission, material->emission_strength * tex.alpha);
    return emission;
}

PT_PBRProperties pt_pbr_sample_properties(
    const PT_PBRMaterial* material,
    const PT_HitRecord* hit,
    const PT_Texture* at_texture,
    const PT_Texture* imrt_texture) {
    PT_ASSERT(material != NULL && hit != NULL);
    PT_PBRProperties raw = material->properties;
    if (at_texture != NULL) {
        PT_ColorSample tex = pt_texture_sample(at_texture, hit->u, hit->v);
        raw.absorption = pt_color_cw_mul(raw.absorption, tex.rgb);
        raw.transmission *= tex.alpha;
    }
    if (imrt_texture != NULL) {
        PT_ColorSample tex = pt_texture_sample(imrt_texture, hit->u, hit->v);
        raw.ior = 1.0 + tex.rgb.r * (raw.ior - 1.0);
        raw.metallic *= tex.rgb.g;
        raw.roughness *= tex.rgb.b;
        raw.thickness *= tex.alpha;
    }
    return raw;
}

PT_PBRShadingData pt_pbr_prepare(
    PT_ColorSample color, PT_PBRProperties props, double ior_incident, double ior_transmitted) {
    PT_PBRShadingData data = {0};
    data.metallic = pt_clamp(props.metallic, 0.0, 1.0);
    data.roughness = pt_clamp(props.roughness, 0.0, 1.0);
    data.transmission = pt_clamp(props.transmission, 0.0, 1.0);
    data.ggx_alpha2 = fmax(data.roughness * data.roughness, 1e-4);
    data.ggx_alpha2 *= data.ggx_alpha2;
    double diffuse_weight = (1.0 - data.metallic) * (1.0 - data.transmission);
    data.diffuse_color = pt_color_mul(color.rgb, diffuse_weight);
    double f0_dielectric = (ior_incident - ior_transmitted) / (ior_incident + ior_transmitted);
    f0_dielectric *= f0_dielectric;
    data.f0 = pt_color_lerp((PT_Color){f0_dielectric, f0_dielectric, f0_dielectric}, color.rgb, data.metallic);
    return data;
}

double pt_pbr_ggx_distribution(double ndoth, double alpha2) {
    PT_ASSERT(alpha2 > 0.0);
    ndoth = pt_clamp(ndoth, 0.0, 1.0);

    double nh2 = ndoth * ndoth;
    double k = nh2 * (alpha2 - 1) + 1;
    return alpha2 / (PT_PI * k * k);
}

double pt_pbr_ggx_geometry(double ndotv, double ndotl, double alpha2) {
    PT_ASSERT(alpha2 > 0.0);
    ndotv = pt_clamp(ndotv, 0.0, 1.0);
    ndotl = pt_clamp(ndotl, 0.0, 1.0);
    if (ndotv <= 0.0 || ndotl <= 0.0) return 0.0;

    double nv2 = ndotv * ndotv, nl2 = ndotl * ndotl;
    double m = sqrt(alpha2 + (1 - alpha2) * nv2);
    double n = sqrt(alpha2 + (1 - alpha2) * nl2);
    return 2 * ndotv * ndotl / (ndotl * m + ndotv * n);
}

PT_Color pt_pbr_fresnel_schlick(PT_Color f0, double cos_theta) {
    cos_theta = pt_clamp(cos_theta, 0.0, 1.0);

    double c = 1 - cos_theta;
    double c2 = c * c;
    double c5 = c2 * c2 * c;
    PT_Color F = {0};
    F.r = f0.r + (1.0 - f0.r) * c5;
    F.g = f0.g + (1.0 - f0.g) * c5;
    F.b = f0.b + (1.0 - f0.b) * c5;
    return F;
}

PT_PBRBSDFResult pt_pbr_eval_bsdf(
    PT_PBRShadingData data, const PT_TBN* tbn, PT_Vector3D view_dir, PT_Vector3D out_dir) {
    PT_ASSERT(tbn != NULL);
    PT_Vector3D normal = tbn->normal;
    double ndotl = pt_clamp(pt_vector3d_dot(normal, out_dir), 0.0, 1.0);
    if (ndotl <= 0.0) {
        return (PT_PBRBSDFResult){PT_COLOR_BLACK, PT_COLOR_BLACK};
    }
    PT_Color diffuse = pt_color_mul(data.diffuse_color, ndotl / PT_PI);

    double ndotv = pt_clamp(pt_vector3d_dot(normal, view_dir), 0.0, 1.0);
    if (ndotv <= 0.0) {
        return (PT_PBRBSDFResult){diffuse, PT_COLOR_BLACK};
    }
    PT_Vector3D half_dir = pt_vector3d_add(out_dir, view_dir);
    double half_dir_len = pt_vector3d_norm(half_dir);
    if (half_dir_len <= PT_EPS) {
        return (PT_PBRBSDFResult){diffuse, PT_COLOR_BLACK};
    }
    half_dir = pt_vector3d_div(half_dir, half_dir_len);
    double ndoth = pt_vector3d_dot(normal, half_dir);
    double vdoth = pt_vector3d_dot(view_dir, half_dir);

    double D = pt_pbr_ggx_distribution(ndoth, data.ggx_alpha2);
    double G = pt_pbr_ggx_geometry(ndotv, ndotl, data.ggx_alpha2);
    PT_Color F = pt_pbr_fresnel_schlick(data.f0, vdoth);
    double k = D * G / (4 * ndotv);  //  F * D * G * ndotl / (4.0 * ndotv * ndotl)
    PT_Color specular = pt_color_mul(F, k);

    return (PT_PBRBSDFResult){diffuse, specular};
}

PT_Color pt_pbr_eval_direct(PT_PBRShadingData data, const PT_TBN* tbn, PT_Vector3D view_dir, PT_Vector3D light_dir) {
    PT_PBRBSDFResult res = pt_pbr_eval_bsdf(data, tbn, view_dir, light_dir);
    return pt_color_add(res.diffuse, res.specular);
}

bool pt_pbr_sample_ggx_reflection(
    const PT_TBN* tbn, PT_Vector3D view_dir, double ggx_alpha2, PT_XorRng* rng, PT_Vector3D* out_dir, double* out_pdf) {
    PT_ASSERT(tbn != NULL && rng != NULL && out_dir != NULL && out_pdf != NULL && ggx_alpha2 > 0.0);
    double u1 = pt_xor_rng_rand(rng), u2 = pt_xor_rng_rand(rng);
    double cos_theta_h = sqrt((1 - u1) / (1 + (ggx_alpha2 - 1) * u1));
    double sin_theta_h = sqrt(1 - cos_theta_h * cos_theta_h);
    double phi = 2 * PT_PI * u2;
    PT_Vector3D h_tangent = {sin_theta_h * cos(phi), sin_theta_h * sin(phi), cos_theta_h};

    PT_Vector3D H = pt_vector3d_add(
        pt_vector3d_mul(tbn->tangent, h_tangent.x),
        pt_vector3d_add(pt_vector3d_mul(tbn->bitangent, h_tangent.y), pt_vector3d_mul(tbn->normal, h_tangent.z)));
    *out_dir = pt_reflect_view(view_dir, H);
    if (pt_vector3d_dot(tbn->normal, *out_dir) <= 0.0) {
        return false;
    }

    double ndoth = pt_clamp(pt_vector3d_dot(tbn->normal, H), 0.0, 1.0);
    if (ndoth <= 0.0) {
        return false;
    }
    double vdoth = pt_clamp(pt_vector3d_dot(view_dir, H), 0.0, 1.0);
    if (vdoth <= 0.0) {
        return false;
    }
    *out_pdf = pt_pbr_ggx_distribution(ndoth, ggx_alpha2) * ndoth / (4.0 * vdoth);
    return true;
}

typedef struct PT_PBRLobeProbabilities {
    double specular, diffuse, transmission;
} PT_PBRLobeProbabilities;

typedef enum PT_PBRLobeKind {
    PT_PBR_LOBE_SPECULAR,
    PT_PBR_LOBE_DIFFUSE,
    PT_PBR_LOBE_TRANSMISSION,
} PT_PBRLobeKind;

static PT_PBRLobeProbabilities pt_pbr_lobe_probabilities(PT_PBRShadingData data, double ndotv) {
    ndotv = pt_clamp(ndotv, 0.0, 1.0);
    PT_Color F = pt_pbr_fresnel_schlick(data.f0, ndotv);
    double F_i = pt_clamp(pt_color_luminance(F), 0.0, 1.0);
    double w_s = 0.0, w_t, w_d;
    if (ndotv > 0.0) w_s = data.metallic + (1 - data.metallic) * F_i;
    w_t = (1 - data.metallic) * data.transmission * (1 - F_i);
    w_d = (1 - data.metallic) * (1 - data.transmission);
    double W = w_s + w_t + w_d;
    if (W < PT_EPS) {
        if (pt_color_eq(data.diffuse_color, PT_COLOR_BLACK)) {
            return (PT_PBRLobeProbabilities){1.0, 0.0, 0.0};
        } else {
            return (PT_PBRLobeProbabilities){0.0, 1.0, 0.0};
        }
    }
    double inv_W = 1.0 / W;
    return (PT_PBRLobeProbabilities){w_s * inv_W, w_d * inv_W, w_t * inv_W};
}

static PT_PBRLobeKind pt_pbr_choose_lobe(PT_PBRLobeProbabilities lobes, PT_XorRng* rng) {
    PT_ASSERT(rng != NULL);
    double r = pt_xor_rng_rand(rng);
    if (r < lobes.specular) {
        return PT_PBR_LOBE_SPECULAR;
    } else if (r < lobes.specular + lobes.diffuse) {
        return PT_PBR_LOBE_DIFFUSE;
    } else {
        return PT_PBR_LOBE_TRANSMISSION;
    }
}

static bool pt_pbr_sample_specular_lobe(
    PT_PBRShadingData data,
    const PT_TBN* tbn,
    PT_Vector3D view_dir,
    double p_specular,
    const PT_HitRecord* hit,
    PT_XorRng* rng,
    PT_PBRScatterResult* result) {
    PT_ASSERT(tbn != NULL && hit != NULL && rng != NULL && result != NULL && p_specular > 0.0);

    PT_Vector3D W = {0};
    double sample_pdf = 0.0;
    if (!pt_pbr_sample_ggx_reflection(tbn, view_dir, data.ggx_alpha2, rng, &W, &sample_pdf)) {
        return false;
    }

    double total_pdf = p_specular * sample_pdf;
    if (total_pdf <= 0.0) return false;

    PT_PBRBSDFResult bsdf = pt_pbr_eval_bsdf(data, tbn, view_dir, W);
    result->outgoing = pt_ray_offset_create(hit->point, W, PT_RAY_OFFSET);
    result->attenuation = pt_color_mul(bsdf.specular, 1.0 / total_pdf);
    result->pdf = total_pdf;
    result->event = PT_PBR_EVENT_REFLECT;
    return true;
}

static bool pt_pbr_sample_diffuse_lobe(
    PT_PBRShadingData data,
    const PT_TBN* tbn,
    PT_Vector3D view_dir,
    double p_diffuse,
    const PT_HitRecord* hit,
    PT_XorRng* rng,
    PT_PBRScatterResult* result) {
    PT_ASSERT(tbn != NULL && hit != NULL && rng != NULL && result != NULL && p_diffuse > 0.0);

    PT_Vector3D normal = tbn->normal;
    PT_Vector3D W = pt_xor_rng_rand_cosine_direction(rng, normal);
    double ndotw = pt_clamp(pt_vector3d_dot(normal, W), 0.0, 1.0);
    if (ndotw <= 0.0) return false;

    double total_pdf = p_diffuse * ndotw / PT_PI;
    if (total_pdf <= 0.0) return false;

    PT_PBRBSDFResult bsdf = pt_pbr_eval_bsdf(data, tbn, view_dir, W);
    result->outgoing = pt_ray_offset_create(hit->point, W, PT_RAY_OFFSET);
    result->attenuation = pt_color_mul(bsdf.diffuse, 1.0 / total_pdf);
    result->pdf = total_pdf;
    result->event = PT_PBR_EVENT_REFLECT;
    return true;
}

static bool pt_pbr_sample_transmission_lobe(
    PT_PBRShadingData data,
    const PT_TBN* tbn,
    double p_transmission,
    const PT_HitRecord* hit,
    PT_Ray incoming,
    double ior_incident,
    double ior_transmitted,
    PT_PBRScatterResult* result) {
    PT_ASSERT(tbn != NULL && hit != NULL && result != NULL && p_transmission > 0.0);

    PT_Vector3D normal = tbn->normal;
    PT_Vector3D view_dir = pt_vector3d_mul(incoming.dir, -1.0);
    double ndotv = pt_clamp(pt_vector3d_dot(view_dir, normal), 0.0, 1.0);
    double F_i = pt_clamp(pt_color_luminance(pt_pbr_fresnel_schlick(data.f0, ndotv)), 0.0, 1.0);
    double transmission_weight = (1.0 - data.metallic) * data.transmission * (1.0 - F_i);
    if (transmission_weight <= 0.0) return false;

    double eta = ior_incident / ior_transmitted;
    PT_Vector3D refracted;
    if (!pt_refract(incoming.dir, normal, eta, &refracted)) return false;

    result->outgoing = pt_ray_offset_create(hit->point, refracted, PT_RAY_OFFSET);
    result->attenuation = pt_color_mul(PT_COLOR_WHITE, transmission_weight / p_transmission);
    result->pdf = 0.0;
    result->event = PT_PBR_EVENT_TRANSMIT;
    return true;
}

bool pt_pbr_scatter(
    PT_ColorSample color,
    const PT_TBN* tbn,
    PT_PBRProperties props,
    const PT_HitRecord* hit,
    PT_Ray incoming,
    double ior_incident,
    double ior_transmitted,
    PT_XorRng* rng,
    PT_PBRScatterResult* result) {
    PT_ASSERT(tbn != NULL && hit != NULL && rng != NULL && result != NULL);
    PT_PBRShadingData data = pt_pbr_prepare(color, props, ior_incident, ior_transmitted);
    PT_Vector3D normal = tbn->normal;
    result->pdf = 0.0;

    if (color.alpha < 1.0 && pt_xor_rng_rand(rng) >= color.alpha) {
        result->outgoing = pt_ray_offset_create(hit->point, incoming.dir, PT_RAY_OFFSET);
        result->attenuation = PT_COLOR_WHITE;
        result->event = PT_PBR_EVENT_PASS_THROUGH;
        return true;
    }

    PT_Vector3D view_dir = pt_vector3d_mul(incoming.dir, -1.0);
    double c = pt_clamp(pt_vector3d_dot(view_dir, normal), 0.0, 1.0);
    PT_PBRLobeProbabilities lobes = pt_pbr_lobe_probabilities(data, c);

    switch (pt_pbr_choose_lobe(lobes, rng)) {
        case PT_PBR_LOBE_SPECULAR:
            return pt_pbr_sample_specular_lobe(
                data, tbn, view_dir, lobes.specular, hit, rng, result);
        case PT_PBR_LOBE_DIFFUSE:
            return pt_pbr_sample_diffuse_lobe(
                data, tbn, view_dir, lobes.diffuse, hit, rng, result);
        case PT_PBR_LOBE_TRANSMISSION:
            return pt_pbr_sample_transmission_lobe(
                data,
                tbn,
                lobes.transmission,
                hit,
                incoming,
                ior_incident,
                ior_transmitted,
                result);
        default:
            PT_ASSERT(false);
    }
    return false;
}
