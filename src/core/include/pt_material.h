#ifndef PT_MATERIAL_H
#define PT_MATERIAL_H

#include "pt_color.h"
#include "pt_random.h"
#include "pt_texture.h"

typedef enum {
    PT_MATERIAL_LAMBERTIAN,
    PT_MATERIAL_METAL,
    PT_MATERIAL_DIELECTRIC,
} PT_MaterialKind;

typedef struct {
    PT_MaterialKind kind;

    PT_Color base_color;
    double opacity;

    uint32_t color_texture_index;
    uint32_t normal_texture_index;

    union {
        struct {
            double fuzziness;
        } metal;
        struct {
            double refraction_index;
            double absorption_strength;
        } dielectric;
    } as;
} PT_Material;

PT_ColorSample pt_material_sample_color(
    const PT_Material* material, const PT_ColorTexture* color_texture, const PT_HitRecord* hit);
PT_Vector3D pt_material_shading_normal(const PT_Material* material, const PT_NormalTexture* normal_texture, const PT_HitRecord* hit);

bool pt_material_scatter(
    const PT_Material* material,
    const PT_ColorTexture* color_texture,
    const PT_NormalTexture* normal_texture,
    const PT_HitRecord* rec,
    PT_Ray incoming,
    PT_XorRng* rng,
    PT_Color* attenuation,
    PT_Ray* outgoing);

#endif  // PT_MATERIAL_H
