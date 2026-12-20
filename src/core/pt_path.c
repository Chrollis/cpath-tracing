#include "pt_path.h"
#include "pt_assert.h"
#include <math.h>
#include "pt_assets.h"
#include "pt_geometry.h"
#include "pt_random.h"
#include "pt_scene.h"

PT_Color pt_environment_sample(PT_Vector3D dir) {
    double t = 0.5 * (dir.y + 1.0);
    return pt_color_add(pt_color_mul((PT_Color){0.5, 0.7, 1.0}, t), pt_color_mul((PT_Color){0.1, 0.15, 0.25}, 1.0 - t));
}

static PT_Color pt_path_clamp_direct(PT_Color color) {
    if (!isfinite(color.r) || !isfinite(color.g) || !isfinite(color.b)) {
        return PT_COLOR_BLACK;
    }
    double peak = fmax(color.r, fmax(color.g, color.b));
    if (peak <= PT_PATH_DIRECT_CLAMP) return color;
    return pt_color_mul(color, PT_PATH_DIRECT_CLAMP / peak);
}

typedef struct PT_MediumBoundaryEvent {
    bool is_front;
    PT_MediumEntry entry;
} PT_MediumBoundaryEvent;

void pt_path_init_medium(const PT_Scene* scene, const PT_AssetLib* assets, PT_Ray ray, PT_MediumStack* medium) {
    PT_ASSERT(scene != NULL && assets != NULL && medium != NULL);

    pt_medium_stack_clear(medium);
    PT_List events = pt_list_create(0, NULL, (int)sizeof(PT_MediumBoundaryEvent));
    PT_Ray probe = ray;
    int hit_count = 0;
    while (true) {
        PT_HitRecord rec = {0};
        if (!pt_scene_intersect(scene, probe, PT_EPS, INFINITY, &rec)) break;

        PT_ASSERT(hit_count < PT_SCENE_SHAPE_SLOT_MAX_SIZE * 2);
        hit_count += 1;

        if (rec.flags & PT_HIT_FLAG_SOLID) {
            const PT_PBRMaterial* mat = pt_asset_lib_get_material(assets, rec.pbr_material_id);
            PT_ASSERT(mat != NULL);
            const PT_Texture* at_tex = pt_asset_lib_get_texture(assets, mat->at_texture_id);
            const PT_Texture* imrt_tex = pt_asset_lib_get_texture(assets, mat->imrt_texture_id);
            PT_PBRProperties props = pt_pbr_sample_properties(mat, &rec, at_tex, imrt_tex);
            PT_MediumBoundaryEvent event = {
                .is_front = (rec.flags & PT_HIT_FLAG_FRONT_FACE) != 0u,
                .entry = {
                    rec.object_id,
                    props.ior,
                    pt_medium_absorption_from_base_color(mat->base_color),
                },
            };
            pt_list_push_back(&events, &event);
        }
        probe.ori = pt_ray_at(probe, rec.t + PT_RAY_OFFSET);
    }

    pt_list_reverse(&events, 0, events.size);
    for (int i = 0; i < events.size; ++i) {
        const PT_MediumBoundaryEvent* event =
            (const PT_MediumBoundaryEvent*)pt_list_get_const(&events, i);
        if (event->is_front) {
            pt_medium_stack_pop_matching(medium, event->entry.object_id);
        } else {
            pt_medium_stack_push(medium, event->entry);
        }
    }
    pt_list_destroy(&events);
}

PT_Color pt_path_trace_ray(
    const PT_Scene* scene,
    const PT_AssetLib* assets,
    PT_Ray ray,
    PT_XorRng* rng,
    PT_MediumStack* medium,
    int min_depth,
    int max_depth,
    bool enable_shadows) {
    PT_ASSERT(scene != NULL && assets != NULL && rng != NULL);
    PT_ASSERT(medium != NULL && min_depth >= 0 && min_depth <= max_depth);

    PT_Color throughput = PT_COLOR_WHITE;
    PT_Color radiance = PT_COLOR_BLACK;
    PT_Ray curr_ray = ray;
    int curr_depth = 0;
    double ior_i = 1.0, ior_t = 1.0;

    while (curr_depth < max_depth) {
        PT_HitRecord rec = {0};
        if (!pt_scene_intersect(scene, curr_ray, PT_EPS, INFINITY, &rec)) {
            PT_Color bg = pt_environment_sample(curr_ray.dir);
            radiance = pt_color_add(radiance, pt_color_cw_mul(throughput, bg));
            break;
        }

        PT_Vector3D view_dir = pt_vector3d_mul(curr_ray.dir, -1.0);
        PT_Color direct = PT_COLOR_BLACK;
        const PT_PBRMaterial* mat = pt_asset_lib_get_material(assets, rec.pbr_material_id);
        PT_ASSERT(mat != NULL);
        const PT_ColorTexture* color_tex = pt_asset_lib_get_color_texture(assets, mat->color_texture_id);
        const PT_ColorTexture* emission_tex = pt_asset_lib_get_color_texture(assets, mat->emission_texture_id);
        const PT_NormalTexture* normal_tex = pt_asset_lib_get_normal_texture(assets, mat->normal_texture_id);
        const PT_Texture* at_tex = pt_asset_lib_get_texture(assets, mat->at_texture_id);
        const PT_Texture* imrt_tex = pt_asset_lib_get_texture(assets, mat->imrt_texture_id);

        PT_ColorSample color = pt_pbr_sample_color(mat, &rec, color_tex);
        PT_TBN tbn = pt_pbr_sample_tbn(mat, &rec, normal_tex);
        PT_PBRProperties props = pt_pbr_sample_properties(mat, &rec, at_tex, imrt_tex);
        PT_Color emission = pt_pbr_sample_emission(mat, &rec, emission_tex);

        PT_MediumEntry curr_med = pt_medium_stack_current(medium);
        throughput = pt_color_cw_mul(throughput, pt_medium_transmittance(curr_med.absorption, rec.t));
        radiance = pt_color_add(radiance, pt_color_cw_mul(throughput, emission));

        ior_i = curr_med.ior;
        ior_t = props.ior;
        bool is_solid = rec.flags & PT_HIT_FLAG_SOLID;
        bool is_front = rec.flags & PT_HIT_FLAG_FRONT_FACE;
        if (is_solid) {
            if (!is_front) {
                PT_ASSERT(curr_med.object_id == rec.object_id);
                ior_t = pt_medium_stack_below_top(medium).ior;
            }
        }

        PT_PBRShadingData shading = pt_pbr_prepare(color, props, ior_i, ior_t);

        if (pt_medium_stack_empty(medium)) {
            for (int i = 0; i < PT_SCENE_LIGHT_SLOT_MAX_SIZE; ++i) {
                const PT_Light* light = scene->light_slots[i];
                if (light == NULL) continue;
                PT_LightSample ls = pt_light_sample(light, rec.point);
                if (enable_shadows &&
                    pt_scene_any_hit(scene, ls.shadow_ray, PT_EPS, ls.distance > 0.0 ? ls.distance : INFINITY)) {
                    continue;
                }
                PT_Color direct_part = pt_pbr_eval_direct(shading, &tbn, view_dir, ls.direction);
                direct = pt_color_add(direct, pt_color_cw_mul(direct_part, ls.intensity));
            }

            direct = pt_path_clamp_direct(direct);
            radiance = pt_color_add(radiance, pt_color_cw_mul(throughput, direct));
        } else {
            PT_Color compensation =
                pt_color_mul(shading.diffuse_color, 0.05);  // Temporary fill for missing transmissive direct lighting
            radiance = pt_color_add(radiance, pt_color_cw_mul(throughput, compensation));
        }
        double survival_prob = (curr_depth > min_depth) ? 0.8 : 1.0;
        if (pt_xor_rng_rand(rng) > survival_prob) break;

        PT_PBRScatterResult res = {0};
        if (!pt_pbr_scatter(color, &tbn, props, &rec, curr_ray, ior_i, ior_t, rng, &res)) break;

        switch (res.event) {
            case PT_PBR_EVENT_REFLECT:
                break;
            case PT_PBR_EVENT_PASS_THROUGH:
            case PT_PBR_EVENT_TRANSMIT:
                if (is_solid) {
                    if (is_front) {
                        pt_medium_stack_push(
                            medium,
                            (PT_MediumEntry){
                                rec.object_id, props.ior, pt_medium_absorption_from_base_color(mat->base_color)});
                    } else {
                        pt_medium_stack_pop_matching(medium, rec.object_id);
                    }
                }
                break;
            default:
                PT_ASSERT(false);
        }

        throughput = pt_color_cw_mul(throughput, pt_color_mul(res.attenuation, 1.0 / survival_prob));
        curr_ray = res.outgoing;
        curr_depth += 1;
    }

    return radiance;
}
