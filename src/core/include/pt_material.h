#ifndef PT_MATERIAL_H
#define PT_MATERIAL_H

#include "pt_color.h"
#include "pt_random.h"
#include "pt_texture.h"

typedef enum {
    MATERIAL_LAMBERTIAN,
    MATERIAL_METAL,
    MATERIAL_DIELECTRIC,
} MaterialKind;

typedef struct {
    MaterialKind kind;

    Color base_color;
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
} Material;

ColorSample material_sample_color(
    const Material* material, const ColorTexture* color_texture, const HitRecord* hit);
Vector3D material_shading_normal(const Material* material, const NormalTexture* normal_texture, const HitRecord* hit);

bool material_scatter(
    const Material* material,
    const ColorTexture* color_texture,
    const NormalTexture* normal_texture,
    const HitRecord* rec,
    Ray incoming,
    XorRng* rng,
    Color* attenuation,
    Ray* outgoing);

#endif  // PT_MATERIAL_H
