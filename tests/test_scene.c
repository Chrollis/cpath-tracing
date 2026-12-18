#include <math.h>
#include <stdio.h>
#include "pt_scene.h"
#include "pt_shapes.h"

#define CHECK(condition)                                                                    \
    do {                                                                                    \
        if (!(condition)) {                                                                 \
            fprintf(stderr, "check failed at %s:%d: %s\n", __FILE__, __LINE__, #condition); \
            return 1;                                                                       \
        }                                                                                   \
    } while (0)

static PT_Shape make_sphere(double x, PT_ObjectId pbr_material_id) {
    PT_Sphere sphere = pt_sphere_create((PT_Vector3D){x, 0.0, 0.0}, 1.0);
    return pt_shape_sphere_create(sphere, pbr_material_id);
}

static PT_Shape make_plane(double z, PT_ObjectId pbr_material_id) {
    PT_Plane plane = pt_plane_create(
        (PT_Vector3D){0.0, 0.0, z}, (PT_Vector3D){1.0, 0.0, 0.0}, (PT_Vector3D){0.0, 1.0, 0.0}, 1.0, 1.0);
    return pt_shape_plane_create(plane, pbr_material_id);
}

static PT_Ray make_ray(double x) {
    return pt_ray_create((PT_Vector3D){x, 0.0, 5.0}, (PT_Vector3D){0.0, 0.0, -1.0});
}

static bool hit_with(
    const PT_Scene* scene,
    PT_Ray ray,
    double expected_t,
    PT_ObjectId expected_pbr_material_id,
    PT_ObjectId expected_id) {
    PT_HitRecord rec = {0};
    return pt_scene_intersect(scene, ray, PT_EPS, 100.0, &rec) && fabs(rec.t - expected_t) < 1e-9 &&
           rec.pbr_material_id == expected_pbr_material_id && rec.object_id == expected_id;
}

static int run_case(PT_SceneKind kind, PT_SceneAccelParams params, PT_SceneKind other_kind) {
    PT_Scene scene = pt_scene_create(kind, params);
    CHECK(!pt_scene_dirty(&scene));
    CHECK(pt_scene_get_shape(&scene, 0) == NULL);
    CHECK(pt_scene_get_shape(&scene, PT_OBJECT_ID_INVALID) == NULL);
    CHECK(!pt_scene_remove_shape(&scene, 0));
    CHECK(!pt_scene_remove_shape(&scene, PT_OBJECT_ID_INVALID));

    PT_Ray ray_x0 = make_ray(0.0);
    PT_HitRecord rec = {0};
    CHECK(!pt_scene_intersect(&scene, ray_x0, PT_EPS, 100.0, &rec));

    PT_Shape sphere0 = make_sphere(0.0, 7);
    PT_ObjectId id0 = pt_scene_add_shape(&scene, &sphere0);
    CHECK(id0 == 0);
    CHECK(pt_scene_dirty(&scene));
    const PT_Shape* stored = pt_scene_get_shape(&scene, id0);
    CHECK(stored != NULL && stored->pbr_material_id == 7);
    pt_scene_rebuild(&scene);
    CHECK(!pt_scene_dirty(&scene));
    CHECK(hit_with(&scene, ray_x0, 4.0, 7, id0));
    CHECK(pt_scene_any_hit(&scene, ray_x0, PT_EPS, 100.0));

    PT_Shape plane = make_plane(2.0, 9);
    PT_ObjectId plane_id = pt_scene_add_shape(&scene, &plane);
    CHECK(plane_id == PT_SCENE_BOUNDED_SHAPE_MAX_SIZE);
    CHECK(pt_scene_dirty(&scene));
    pt_scene_rebuild(&scene);
    CHECK(!pt_scene_dirty(&scene));
    CHECK(hit_with(&scene, ray_x0, 3.0, 9, plane_id));
    CHECK(pt_scene_any_hit(&scene, ray_x0, PT_EPS, 100.0));

    CHECK(pt_scene_remove_shape(&scene, plane_id));
    CHECK(pt_scene_get_shape(&scene, plane_id) == NULL);
    CHECK(scene.unbounded_shape_count == 0 && scene.next_unbounded_shape_slot == 0);
    CHECK(pt_scene_dirty(&scene));
    pt_scene_rebuild(&scene);
    CHECK(!pt_scene_dirty(&scene));
    CHECK(hit_with(&scene, ray_x0, 4.0, 7, id0));

    PT_Shape plane2 = make_plane(2.0, 9);
    PT_ObjectId plane_id2 = pt_scene_add_shape(&scene, &plane2);
    CHECK(plane_id2 == plane_id);
    CHECK(pt_scene_remove_shape(&scene, plane_id2));
    pt_scene_rebuild(&scene);
    CHECK(!pt_scene_dirty(&scene));

    PT_Shape sphere1 = make_sphere(2.0, 11);
    PT_ObjectId id1 = pt_scene_add_shape(&scene, &sphere1);
    CHECK(id1 == 1);
    CHECK(pt_scene_dirty(&scene));
    pt_scene_rebuild(&scene);
    CHECK(!pt_scene_dirty(&scene));

    PT_Ray ray_x2 = make_ray(2.0);
    CHECK(hit_with(&scene, ray_x2, 4.0, 11, id1));

    CHECK(pt_scene_remove_shape(&scene, id0));
    CHECK(pt_scene_get_shape(&scene, id0) == NULL);
    CHECK(scene.bounded_shape_count == 1 && scene.next_bounded_shape_slot == 0);
    CHECK(pt_scene_dirty(&scene));
    pt_scene_rebuild(&scene);
    CHECK(!pt_scene_dirty(&scene));
    CHECK(!pt_scene_intersect(&scene, ray_x0, PT_EPS, 100.0, &rec));
    CHECK(!pt_scene_any_hit(&scene, ray_x0, PT_EPS, 100.0));
    CHECK(hit_with(&scene, ray_x2, 4.0, 11, id1));
    CHECK(pt_scene_any_hit(&scene, ray_x2, PT_EPS, 100.0));

    PT_Shape sphere2 = make_sphere(0.0, 13);
    PT_ObjectId id2 = pt_scene_add_shape(&scene, &sphere2);
    CHECK(id2 == id0);
    stored = pt_scene_get_shape(&scene, id2);
    CHECK(stored != NULL && stored->pbr_material_id == 13);
    CHECK(pt_scene_dirty(&scene));
    pt_scene_rebuild(&scene);
    CHECK(!pt_scene_dirty(&scene));
    CHECK(hit_with(&scene, ray_x0, 4.0, 13, id2));
    CHECK(hit_with(&scene, ray_x2, 4.0, 11, id1));

    PT_SceneAccelParams other_params = {2, 3, 3, 3};
    pt_scene_set_accel(&scene, other_kind, other_params);
    CHECK(scene.kind == other_kind);
    CHECK(scene.params.bvh_leaf_size == other_params.bvh_leaf_size);
    CHECK(scene.params.uss_nx == other_params.uss_nx);
    CHECK(scene.params.uss_ny == other_params.uss_ny);
    CHECK(scene.params.uss_nz == other_params.uss_nz);
    CHECK(!pt_scene_dirty(&scene));
    CHECK(hit_with(&scene, ray_x0, 4.0, 13, id2));
    CHECK(hit_with(&scene, ray_x2, 4.0, 11, id1));

    pt_scene_destroy(&scene);
    CHECK(scene.shape_slots[0] == NULL);
    CHECK(scene.shape_slots[PT_SCENE_BOUNDED_SHAPE_MAX_SIZE] == NULL);
    CHECK(scene.bounded_shape_count == 0 && scene.unbounded_shape_count == 0);
    return 0;
}

static int run_light_case(void) {
    PT_SceneAccelParams params = {2, 0, 0, 0};
    PT_Scene scene = pt_scene_create(PT_SCENE_BVH, params);
    CHECK(!pt_scene_dirty(&scene));
    CHECK(pt_scene_get_light(&scene, PT_OBJECT_ID_INVALID) == NULL);

    PT_Light point = pt_light_point_create(
        (PT_Color){1.0, 0.8, 0.6}, 1.0, (PT_Vector3D){0.0, 1.0, 0.0}, (PT_Vector3D){1.0, 0.0, 1.0});
    PT_LightSample point_sample = pt_light_sample(&point, (PT_Vector3D){0.0, 0.0, 0.0});
    CHECK(fabs(point_sample.direction.x) < 1e-12 && fabs(point_sample.direction.y - 1.0) < 1e-12 &&
          fabs(point_sample.direction.z) < 1e-12);
    CHECK(fabs(point_sample.distance - 1.0) < 1e-12);
    CHECK(fabs(point_sample.intensity.r - 0.5) < 1e-12 && fabs(point_sample.intensity.g - 0.4) < 1e-12 &&
          fabs(point_sample.intensity.b - 0.3) < 1e-12);
    CHECK(fabs(point_sample.shadow_ray.ori.y - PT_RAY_OFFSET) < 1e-12);

    PT_ObjectId id0 = pt_scene_add_light(&scene, &point);
    CHECK(id0 == 0);
    CHECK(!pt_scene_dirty(&scene));
    const PT_Light* stored = pt_scene_get_light(&scene, id0);
    CHECK(stored != NULL && stored->kind == PT_LIGHT_POINT && stored->strength == 1.0);
    point.strength = 99.0;
    CHECK(stored->strength == 1.0);

    PT_Light parallel =
        pt_light_parallel_create((PT_Color){0.5, 0.7, 1.0}, 2.0, (PT_Vector3D){0.0, -1.0, 0.0});
    PT_ObjectId id1 = pt_scene_add_light(&scene, &parallel);
    CHECK(id1 == 1);
    CHECK(pt_scene_get_light(&scene, id1) != NULL);

    CHECK(pt_scene_remove_light(&scene, id0));
    CHECK(pt_scene_get_light(&scene, id0) == NULL);
    CHECK(scene.light_count == 1 && scene.next_light_slot == 0);
    CHECK(!pt_scene_dirty(&scene));

    PT_Light replacement = pt_light_point_create(
        (PT_Color){0.2, 0.4, 1.0}, 0.5, (PT_Vector3D){1.0, 2.0, 3.0}, (PT_Vector3D){1.0, 0.0, 1.0});
    PT_ObjectId reused = pt_scene_add_light(&scene, &replacement);
    CHECK(reused == id0);
    stored = pt_scene_get_light(&scene, reused);
    CHECK(stored != NULL && stored->strength == 0.5);

    for (int i = 2; i < PT_SCENE_LIGHT_SLOT_MAX_SIZE; ++i) {
        CHECK(pt_scene_add_light(&scene, &replacement) == i);
    }
    CHECK(pt_scene_add_light(&scene, &replacement) == PT_OBJECT_ID_INVALID);
    CHECK(scene.light_count == PT_SCENE_LIGHT_SLOT_MAX_SIZE);

    CHECK(pt_scene_remove_light(&scene, 5));
    CHECK(scene.light_count == PT_SCENE_LIGHT_SLOT_MAX_SIZE - 1 && scene.next_light_slot == 5);
    CHECK(pt_scene_add_light(&scene, &replacement) == 5);
    CHECK(scene.light_count == PT_SCENE_LIGHT_SLOT_MAX_SIZE);
    CHECK(!pt_scene_remove_light(&scene, PT_SCENE_LIGHT_SLOT_MAX_SIZE));
    CHECK(!pt_scene_remove_light(&scene, PT_OBJECT_ID_INVALID));

    pt_scene_destroy(&scene);
    CHECK(scene.light_slots[0] == NULL);
    CHECK(scene.light_count == 0);
    return 0;
}

int main(void) {
    CHECK(pt_shape_kind_is_unbounded(PT_SHAPE_PLANE));
    CHECK(!pt_shape_kind_is_unbounded(PT_SHAPE_SPHERE));
    CHECK(!pt_shape_kind_is_unbounded(PT_SHAPE_TRIANGLE));

    PT_SceneAccelParams bvh_params = {2, 0, 0, 0};
    PT_SceneAccelParams uss_params = {0, 3, 3, 3};
    CHECK(run_case(PT_SCENE_BVH, bvh_params, PT_SCENE_USS) == 0);
    CHECK(run_case(PT_SCENE_USS, uss_params, PT_SCENE_BVH) == 0);
    CHECK(run_light_case() == 0);
    return 0;
}
