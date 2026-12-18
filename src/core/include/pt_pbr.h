#ifndef PT_PBR_H
#define PT_PBR_H

#include <stdbool.h>
#include <stdint.h>
#include "pt_color.h"
#include "pt_geometry.h"
#include "pt_maths.h"
#include "pt_medium.h"
#include "pt_random.h"
#include "pt_texture.h"

typedef struct PT_PBRProperties {
    double transmission, ior;
    double metallic, roughness, thickness;
    PT_Color absorption;
} PT_PBRProperties;

typedef struct PT_PBRMaterial {
    PT_Color base_color, emission_color;
    double opacity, emission_strength;
    PT_PBRProperties properties;

    PT_ObjectId color_texture_id;
    PT_ObjectId normal_texture_id;
    PT_ObjectId emission_texture_id;  // [*color, strength mask]
    PT_ObjectId at_texture_id;        // [*absorption, transmission]
    PT_ObjectId imrt_texture_id;      // [ior, metallic, roughness, thickness]
} PT_PBRMaterial;

PT_ColorSample pt_pbr_sample_color(
    const PT_PBRMaterial* material, const PT_HitRecord* hit, const PT_ColorTexture* color_texture);
PT_Vector3D pt_pbr_sample_normal(
    const PT_PBRMaterial* material, const PT_HitRecord* hit, const PT_NormalTexture* normal_texture);
PT_TBN pt_pbr_sample_tbn(
    const PT_PBRMaterial* material, const PT_HitRecord* hit, const PT_NormalTexture* normal_texture);
PT_Color pt_pbr_sample_emission(
    const PT_PBRMaterial* material, const PT_HitRecord* hit, const PT_ColorTexture* emission_texture);

PT_PBRProperties pt_pbr_sample_properties(
    const PT_PBRMaterial* material,
    const PT_HitRecord* hit,
    const PT_Texture* at_texture,
    const PT_Texture* imrt_texture);

typedef struct PT_PBRBSDFResult {
    PT_Color diffuse;
    PT_Color specular;
} PT_PBRBSDFResult;

typedef struct PT_PBRShadingData {
    PT_Color diffuse_color;
    PT_Color f0;
    double metallic;
    double roughness;
    double transmission;
    double ggx_alpha2;
} PT_PBRShadingData;

PT_PBRShadingData pt_pbr_prepare(
    PT_ColorSample color, PT_PBRProperties props, double ior_incident, double ior_transmitted);

double pt_pbr_ggx_distribution(double ndoth, double alpha2);
double pt_pbr_ggx_geometry(double ndotv, double ndotl, double alpha2);
PT_Color pt_pbr_fresnel_schlick(PT_Color f0, double cos_theta);

PT_PBRBSDFResult pt_pbr_eval_bsdf(PT_PBRShadingData data, const PT_TBN* tbn, PT_Vector3D view_dir, PT_Vector3D out_dir);

PT_Color pt_pbr_eval_direct(PT_PBRShadingData data, const PT_TBN* tbn, PT_Vector3D view_dir, PT_Vector3D light_dir);

bool pt_pbr_sample_ggx_reflection(
    const PT_TBN* tbn, PT_Vector3D view_dir, double ggx_alpha2, PT_XorRng* rng, PT_Vector3D* out_dir, double* out_pdf);

typedef enum PT_PBREventKind {
    PT_PBR_EVENT_REFLECT,
    PT_PBR_EVENT_TRANSMIT,
    PT_PBR_EVENT_PASS_THROUGH,
} PT_PBREventKind;

typedef struct PT_PBRScatterResult {
    PT_Ray outgoing;
    PT_Color attenuation;
    double pdf;
    PT_PBREventKind event;
} PT_PBRScatterResult;

bool pt_pbr_scatter(
    PT_ColorSample color,
    const PT_TBN* tbn,
    PT_PBRProperties props,
    const PT_HitRecord* hit,
    PT_Ray incoming,
    double ior_incident,
    double ior_transmitted,
    PT_XorRng* rng,
    PT_PBRScatterResult* result);

#endif  // PT_PBR_H
