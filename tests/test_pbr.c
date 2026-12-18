#include "pt_pbr.h"
#include <math.h>
#include <stdio.h>

#define CHECK(condition)                                                       \
    do {                                                                       \
        if (!(condition)) {                                                    \
            fprintf(stderr, "check failed at %s:%d: %s\n", __FILE__, __LINE__, \
                #condition);                                                   \
            return 1;                                                          \
        }                                                                      \
    } while (0)

static bool near(double a, double b) {
    return fabs(a - b) < 1e-9;
}

static bool near_rel(double a, double b) {
    return fabs(a - b) <= 1e-6 * fmax(1.0, fmax(fabs(a), fabs(b)));
}

static bool color_near(PT_Color a, PT_Color b) {
    return near(a.r, b.r) && near(a.g, b.g) && near(a.b, b.b);
}

static bool color_finite(PT_Color c) {
    return isfinite(c.r) && isfinite(c.g) && isfinite(c.b);
}

static bool vector_near(PT_Vector3D a, PT_Vector3D b) {
    return near(a.x, b.x) && near(a.y, b.y) && near(a.z, b.z);
}

static PT_ColorSample sample_tilted_normal(const void* params, const PT_HitRecord* hit) {
    (void)params;
    (void)hit;
    return (PT_ColorSample){(PT_Color){0.5, 0.75, 1.0}, 1.0};
}

static int test_prepare(void) {
    PT_ColorSample color = {(PT_Color){0.5, 0.6, 0.7}, 1.0};
    PT_PBRProperties props = {
        .transmission = 0.0,
        .ior = 1.5,
        .metallic = 0.0,
        .roughness = 0.5,
        .thickness = 0.0,
        .absorption = {0.0, 0.0, 0.0},
    };

    PT_PBRShadingData dielectric = pt_pbr_prepare(color, props, 1.0, 1.5);
    CHECK(near(dielectric.metallic, 0.0));
    CHECK(near(dielectric.roughness, 0.5));
    CHECK(near(dielectric.transmission, 0.0));
    CHECK(near(dielectric.ggx_alpha2, 0.0625));
    CHECK(color_near(dielectric.diffuse_color, color.rgb));
    CHECK(near(dielectric.f0.r, 0.04) && near(dielectric.f0.g, 0.04) && near(dielectric.f0.b, 0.04));

    props.metallic = 1.0;
    props.roughness = 2.0;
    props.transmission = 2.0;
    PT_PBRShadingData metal = pt_pbr_prepare(color, props, 1.0, 1.5);
    CHECK(near(metal.metallic, 1.0));
    CHECK(near(metal.roughness, 1.0));
    CHECK(near(metal.transmission, 1.0));
    CHECK(near(metal.ggx_alpha2, 1.0));
    CHECK(color_near(metal.diffuse_color, PT_COLOR_BLACK));
    CHECK(color_near(metal.f0, color.rgb));

    props.metallic = 0.0;
    props.roughness = 0.0;
    props.transmission = 1.0;
    PT_PBRShadingData smooth_transmissive = pt_pbr_prepare(color, props, 1.0, 1.5);
    CHECK(near(smooth_transmissive.roughness, 0.0));
    CHECK(near(smooth_transmissive.transmission, 1.0));
    CHECK(near(smooth_transmissive.ggx_alpha2, 1e-8));
    CHECK(color_near(smooth_transmissive.diffuse_color, PT_COLOR_BLACK));
    return 0;
}

static int test_ggx_distribution(void) {
    double d_ps = pt_pbr_ggx_distribution(0.0, 1e-8);
    double d_normal = pt_pbr_ggx_distribution(1.0, 1e-8);
    CHECK(isfinite(d_ps) && d_ps >= 0.0);
    CHECK(isfinite(d_normal) && d_normal >= 0.0);
    CHECK(d_normal > d_ps);
    CHECK(isfinite(pt_pbr_ggx_distribution(2.0, 0.25)));
    CHECK(isfinite(pt_pbr_ggx_distribution(-2.0, 0.25)));
    CHECK(near(pt_pbr_ggx_distribution(0.0, 1.0), 1.0 / PT_PI));
    CHECK(near(pt_pbr_ggx_distribution(1.0, 0.25), 4.0 / PT_PI));
    return 0;
}

static int test_ggx_geometry(void) {
    CHECK(near(pt_pbr_ggx_geometry(0.0, 1.0, 0.25), 0.0));
    CHECK(near(pt_pbr_ggx_geometry(1.0, 0.0, 0.25), 0.0));
    CHECK(near(pt_pbr_ggx_geometry(0.0, 0.0, 0.25), 0.0));
    CHECK(isfinite(pt_pbr_ggx_geometry(0.0, 0.0, 1e-8)));
    CHECK(near(pt_pbr_ggx_geometry(1.0, 1.0, 0.25), 1.0));
    CHECK(near(pt_pbr_ggx_geometry(2.0, 2.0, 0.25), 1.0));

    double g = pt_pbr_ggx_geometry(0.3, 0.8, 0.0016);
    CHECK(isfinite(g) && g > 0.0 && g <= 1.0);
    return 0;
}

static int test_fresnel_schlick(void) {
    PT_Color f0 = {0.04, 0.2, 0.6};
    PT_Color white = {1.0, 1.0, 1.0};
    CHECK(color_near(pt_pbr_fresnel_schlick(f0, 1.0), f0));
    CHECK(color_near(pt_pbr_fresnel_schlick(f0, 0.0), white));
    CHECK(color_near(pt_pbr_fresnel_schlick(f0, 2.0), f0));
    CHECK(color_near(pt_pbr_fresnel_schlick(f0, -2.0), white));

    PT_Color grazing = pt_pbr_fresnel_schlick(f0, 0.5);
    CHECK(color_finite(grazing));
    CHECK(grazing.r > f0.r && grazing.g > f0.g && grazing.b > f0.b);
    CHECK(grazing.r < 1.0 && grazing.g < 1.0 && grazing.b < 1.0);
    return 0;
}

static int test_eval_direct(void) {
    PT_ColorSample color = {(PT_Color){0.5, 0.6, 0.7}, 1.0};
    PT_PBRProperties props = {
        .transmission = 0.0,
        .ior = 1.5,
        .metallic = 0.0,
        .roughness = 0.5,
        .thickness = 0.0,
        .absorption = {0.0, 0.0, 0.0},
    };
    PT_PBRShadingData data = pt_pbr_prepare(color, props, 1.0, 1.5);

    PT_TBN tbn = {
        .normal = {0.0, 1.0, 0.0},
        .tangent = {1.0, 0.0, 0.0},
        .bitangent = {0.0, 0.0, -1.0},
    };
    PT_Vector3D view_dir = {0.0, 1.0, 0.0};

    PT_PBRBSDFResult front = pt_pbr_eval_bsdf(data, &tbn, view_dir, (PT_Vector3D){0.0, 1.0, 0.0});
    CHECK(color_near(front.diffuse, pt_color_mul(data.diffuse_color, 1.0 / PT_PI)));
    CHECK(color_finite(front.specular));
    CHECK(near(front.specular.r, 0.04 * 4.0 / PT_PI));
    CHECK(near(front.specular.g, 0.04 * 4.0 / PT_PI));
    CHECK(near(front.specular.b, 0.04 * 4.0 / PT_PI));
    CHECK(color_near(
        pt_pbr_eval_direct(data, &tbn, view_dir, (PT_Vector3D){0.0, 1.0, 0.0}),
        pt_color_add(front.diffuse, front.specular)));

    PT_PBRBSDFResult oblique =
        pt_pbr_eval_bsdf(data, &tbn, view_dir, (PT_Vector3D){sqrt(0.5), sqrt(0.5), 0.0});
    CHECK(near(oblique.diffuse.r, data.diffuse_color.r * sqrt(0.5) / PT_PI));
    CHECK(near(oblique.diffuse.g, data.diffuse_color.g * sqrt(0.5) / PT_PI));
    CHECK(near(oblique.diffuse.b, data.diffuse_color.b * sqrt(0.5) / PT_PI));
    CHECK(color_finite(oblique.specular));

    PT_PBRBSDFResult back = pt_pbr_eval_bsdf(data, &tbn, view_dir, (PT_Vector3D){0.0, -1.0, 0.0});
    CHECK(color_near(back.diffuse, PT_COLOR_BLACK));
    CHECK(color_near(back.specular, PT_COLOR_BLACK));

    PT_PBRBSDFResult grazing =
        pt_pbr_eval_bsdf(data, &tbn, (PT_Vector3D){1.0, 0.0, 0.0}, (PT_Vector3D){0.0, 1.0, 0.0});
    CHECK(color_finite(grazing.diffuse) && color_finite(grazing.specular));
    CHECK(color_near(grazing.diffuse, pt_color_mul(data.diffuse_color, 1.0 / PT_PI)));
    CHECK(color_near(grazing.specular, PT_COLOR_BLACK));

    props.metallic = 1.0;
    PT_PBRShadingData metal = pt_pbr_prepare(color, props, 1.0, 1.5);
    PT_PBRBSDFResult metal_front =
        pt_pbr_eval_bsdf(metal, &tbn, view_dir, (PT_Vector3D){0.0, 1.0, 0.0});
    CHECK(color_near(metal_front.diffuse, PT_COLOR_BLACK));
    CHECK(near(metal_front.specular.r, color.rgb.r * 4.0 / PT_PI));
    CHECK(near(metal_front.specular.g, color.rgb.g * 4.0 / PT_PI));
    CHECK(near(metal_front.specular.b, color.rgb.b * 4.0 / PT_PI));
    return 0;
}

static int test_sample_tbn(void) {
    PT_PBRMaterial material = {0};
    PT_HitRecord hit = {0};
    hit.tbn.normal = (PT_Vector3D){0.0, 1.0, 0.0};
    hit.tbn.tangent = (PT_Vector3D){1.0, 0.0, 0.0};
    hit.tbn.bitangent = (PT_Vector3D){0.0, 0.0, -1.0};

    PT_TBN unchanged = pt_pbr_sample_tbn(&material, &hit, NULL);
    CHECK(vector_near(unchanged.normal, hit.tbn.normal));
    CHECK(vector_near(unchanged.tangent, hit.tbn.tangent));
    CHECK(vector_near(unchanged.bitangent, hit.tbn.bitangent));

    PT_NormalTexture normal_texture = {0};
    normal_texture.data.kind = PT_TEXTURE_CUSTOM;
    normal_texture.data.as.custom.sample = sample_tilted_normal;
    normal_texture.data.as.custom.params = NULL;
    normal_texture.strength = 1.0;

    PT_TBN sampled = pt_pbr_sample_tbn(&material, &hit, &normal_texture);
    CHECK(near(pt_vector3d_norm(sampled.normal), 1.0));
    CHECK(near(pt_vector3d_norm(sampled.tangent), 1.0));
    CHECK(near(pt_vector3d_norm(sampled.bitangent), 1.0));
    CHECK(near(pt_vector3d_dot(sampled.normal, sampled.tangent), 0.0));
    CHECK(near(pt_vector3d_dot(sampled.normal, sampled.bitangent), 0.0));
    CHECK(near(pt_vector3d_dot(sampled.tangent, sampled.bitangent), 0.0));
    CHECK(pt_vector3d_dot(sampled.bitangent, pt_vector3d_cross(sampled.normal, sampled.tangent)) > 0.999);

    hit.tbn.bitangent = (PT_Vector3D){0.0, 0.0, 1.0};
    sampled = pt_pbr_sample_tbn(&material, &hit, &normal_texture);
    CHECK(pt_vector3d_dot(sampled.bitangent, pt_vector3d_cross(sampled.normal, sampled.tangent)) < -0.999);
    return 0;
}

static int test_sample_ggx_reflection(void) {
    PT_XorRng rng = pt_xor_rng_from_seed(12345);
    PT_TBN tbn = {
        .normal = {0.0, 1.0, 0.0},
        .tangent = {1.0, 0.0, 0.0},
        .bitangent = {0.0, 0.0, -1.0},
    };
    PT_Vector3D view_dir = {0.0, 1.0, 0.0};
    double alphas[] = {1e-8, 0.0625, 1.0};

    int alpha_count = (int)(sizeof(alphas) / sizeof(alphas[0]));
    for (int a = 0; a < alpha_count; ++a) {
        int valid_count = 0;
        for (int i = 0; i < 2000; ++i) {
            PT_Vector3D out_dir = {0};
            double pdf = 0.0;
            bool ok = pt_pbr_sample_ggx_reflection(
                &tbn, view_dir, alphas[a], &rng, &out_dir, &pdf);
            if (!ok) continue;

            ++valid_count;
            CHECK(near(pt_vector3d_norm(out_dir), 1.0));
            CHECK(pt_vector3d_dot(tbn.normal, out_dir) > 0.0);
            CHECK(isfinite(pdf) && pdf > 0.0);

            PT_Vector3D half_dir = pt_vector3d_unit(pt_vector3d_add(view_dir, out_dir));
            double ndoth = pt_clamp(pt_vector3d_dot(tbn.normal, half_dir), 0.0, 1.0);
            double vdoth = pt_clamp(pt_vector3d_dot(view_dir, half_dir), 0.0, 1.0);
            double expected_pdf =
                pt_pbr_ggx_distribution(ndoth, alphas[a]) * ndoth / (4.0 * vdoth);
            CHECK(near_rel(pdf, expected_pdf));
        }
        CHECK(valid_count > 0);
    }

    double min_x = 1.0, max_x = -1.0, min_z = 1.0, max_z = -1.0;
    for (int i = 0; i < 2000; ++i) {
        PT_Vector3D out_dir = {0};
        double pdf = 0.0;
        if (!pt_pbr_sample_ggx_reflection(&tbn, view_dir, 0.25, &rng, &out_dir, &pdf)) {
            continue;
        }
        min_x = fmin(min_x, out_dir.x);
        max_x = fmax(max_x, out_dir.x);
        min_z = fmin(min_z, out_dir.z);
        max_z = fmax(max_z, out_dir.z);
    }
    CHECK(min_x < -0.1 && max_x > 0.1);
    CHECK(min_z < -0.1 && max_z > 0.1);

    PT_TBN mirrored = tbn;
    mirrored.bitangent = (PT_Vector3D){0.0, 0.0, 1.0};
    int mirrored_valid = 0;
    for (int i = 0; i < 500; ++i) {
        PT_Vector3D out_dir = {0};
        double pdf = 0.0;
        if (!pt_pbr_sample_ggx_reflection(&mirrored, view_dir, 0.25, &rng, &out_dir, &pdf)) {
            continue;
        }
        ++mirrored_valid;
        CHECK(near(pt_vector3d_norm(out_dir), 1.0));
        CHECK(pt_vector3d_dot(mirrored.normal, out_dir) > 0.0);
        CHECK(isfinite(pdf) && pdf > 0.0);
    }
    CHECK(mirrored_valid > 0);
    return 0;
}

static int test_scatter(void) {
    PT_ColorSample color = {(PT_Color){0.5, 0.6, 0.7}, 1.0};
    PT_PBRProperties props = {
        .transmission = 0.0,
        .ior = 1.5,
        .metallic = 1.0,
        .roughness = 0.5,
        .thickness = 0.0,
        .absorption = {0.0, 0.0, 0.0},
    };
    PT_TBN tbn = {
        .normal = {0.0, 1.0, 0.0},
        .tangent = {1.0, 0.0, 0.0},
        .bitangent = {0.0, 0.0, -1.0},
    };
    PT_HitRecord hit = {0};
    hit.point = (PT_Vector3D){0.0, 0.0, 0.0};
    hit.tbn = tbn;
    PT_Ray incoming = pt_ray_create((PT_Vector3D){0.0, 2.0, 0.0}, (PT_Vector3D){0.0, -1.0, 0.0});
    PT_XorRng rng = pt_xor_rng_from_seed(999);

    PT_PBRScatterResult result = {0};
    bool ok = false;
    for (int i = 0; i < 100 && !ok; ++i) {
        ok = pt_pbr_scatter(
            color, &tbn, props, &hit, incoming, PT_MEDIUM_AIR.ior, props.ior, &rng, &result);
    }
    CHECK(ok);
    CHECK(result.event == PT_PBR_EVENT_REFLECT);
    CHECK(isfinite(result.pdf) && result.pdf > 0.0);
    CHECK(color_finite(result.attenuation));
    CHECK(near(pt_vector3d_norm(result.outgoing.dir), 1.0));
    CHECK(pt_vector3d_dot(tbn.normal, result.outgoing.dir) > 0.0);

    PT_PBRShadingData data = pt_pbr_prepare(color, props, PT_MEDIUM_AIR.ior, props.ior);
    PT_Vector3D view_dir = {0.0, 1.0, 0.0};
    PT_PBRBSDFResult bsdf = pt_pbr_eval_bsdf(data, &tbn, view_dir, result.outgoing.dir);
    CHECK(color_near(result.attenuation, pt_color_mul(bsdf.specular, 1.0 / result.pdf)));

    props.metallic = 0.0;
    props.transmission = 1.0;
    bool got_transmit = false;
    for (int i = 0; i < 100 && !got_transmit; ++i) {
        bool sample_ok = pt_pbr_scatter(
            color, &tbn, props, &hit, incoming, PT_MEDIUM_AIR.ior, props.ior, &rng, &result);
        if (sample_ok && result.event == PT_PBR_EVENT_TRANSMIT) got_transmit = true;
    }
    CHECK(got_transmit);
    CHECK(result.event == PT_PBR_EVENT_TRANSMIT);
    CHECK(near(result.pdf, 0.0));
    CHECK(color_finite(result.attenuation));
    CHECK(near(pt_vector3d_norm(result.outgoing.dir), 1.0));
    return 0;
}

int main(void) {
    CHECK(test_prepare() == 0);
    CHECK(test_ggx_distribution() == 0);
    CHECK(test_ggx_geometry() == 0);
    CHECK(test_fresnel_schlick() == 0);
    CHECK(test_eval_direct() == 0);
    CHECK(test_sample_tbn() == 0);
    CHECK(test_sample_ggx_reflection() == 0);
    CHECK(test_scatter() == 0);
    return 0;
}
