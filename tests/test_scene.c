#include "pt_scene.h"
#include "pt_shapes.h"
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

static PT_Shape make_sphere(double x, uint32_t material_index) {
    PT_Sphere sphere = pt_sphere_create((PT_Vector3D){x, 0.0, 0.0}, 1.0);
    return pt_shape_sphere_create(sphere, material_index);
}

static PT_Shape make_plane(double z, uint32_t material_index) {
    PT_Plane plane = pt_plane_create(
        (PT_Vector3D){0.0, 0.0, z},
        (PT_Vector3D){1.0, 0.0, 0.0},
        (PT_Vector3D){0.0, 1.0, 0.0},
        1.0,
        1.0);
    return pt_shape_plane_create(plane, material_index);
}

static PT_Ray make_ray(double x) {
    return pt_ray_create((PT_Vector3D){x, 0.0, 5.0}, (PT_Vector3D){0.0, 0.0, -1.0});
}

static bool hit_with(
    const PT_Scene* scene,
    PT_Ray ray,
    double expected_t,
    uint32_t expected_material,
    PT_ObjectId expected_id) {
    PT_HitRecord rec = {0};
    return pt_scene_intersect(scene, ray, PT_EPS, 100.0, &rec) &&
           fabs(rec.t - expected_t) < 1e-9 &&
           rec.material_index == expected_material &&
           rec.object_id == expected_id;
}

static int run_case(PT_SceneKind kind, PT_SceneAccelParams params, PT_SceneKind other_kind) {
    PT_Scene scene = pt_scene_create(kind, params);
    CHECK(!pt_scene_dirty(&scene));
    CHECK(pt_scene_get(&scene, 0) == NULL);
    CHECK(!pt_scene_remove(&scene, 0));
    CHECK(!pt_scene_remove(&scene, PT_OBJECT_ID_INVALID));

    PT_Ray ray_x0 = make_ray(0.0);
    PT_HitRecord rec = {0};
    CHECK(!pt_scene_intersect(&scene, ray_x0, PT_EPS, 100.0, &rec));

    PT_Shape sphere0 = make_sphere(0.0, 7);
    PT_ObjectId id0 = pt_scene_add_object(&scene, &sphere0);
    CHECK(id0 == 0);
    CHECK(pt_scene_dirty(&scene));
    const PT_Shape* stored = pt_scene_get(&scene, id0);
    CHECK(stored != NULL && stored->material_index == 7);
    pt_scene_rebuild(&scene);
    CHECK(!pt_scene_dirty(&scene));
    CHECK(hit_with(&scene, ray_x0, 4.0, 7, id0));
    CHECK(pt_scene_any_hit(&scene, ray_x0, PT_EPS, 100.0));

    PT_Shape plane = make_plane(2.0, 9);
    PT_ObjectId plane_id = pt_scene_add_plane(&scene, &plane);
    CHECK(plane_id == PT_SCENE_OBJECT_MAX_SIZE);
    CHECK(pt_scene_dirty(&scene));
    pt_scene_rebuild(&scene);
    CHECK(!pt_scene_dirty(&scene));
    CHECK(hit_with(&scene, ray_x0, 3.0, 9, plane_id));
    CHECK(pt_scene_any_hit(&scene, ray_x0, PT_EPS, 100.0));

    CHECK(pt_scene_remove(&scene, plane_id));
    CHECK(pt_scene_get(&scene, plane_id) == NULL);
    CHECK(scene.plane_count == 0 && scene.next_plane_slot == 0);
    CHECK(pt_scene_dirty(&scene));
    pt_scene_rebuild(&scene);
    CHECK(!pt_scene_dirty(&scene));
    CHECK(hit_with(&scene, ray_x0, 4.0, 7, id0));

    PT_Shape plane2 = make_plane(2.0, 9);
    PT_ObjectId plane_id2 = pt_scene_add_plane(&scene, &plane2);
    CHECK(plane_id2 == plane_id);
    CHECK(pt_scene_remove(&scene, plane_id2));
    pt_scene_rebuild(&scene);
    CHECK(!pt_scene_dirty(&scene));

    PT_Shape sphere1 = make_sphere(2.0, 11);
    PT_ObjectId id1 = pt_scene_add_object(&scene, &sphere1);
    CHECK(id1 == 1);
    CHECK(pt_scene_dirty(&scene));
    pt_scene_rebuild(&scene);
    CHECK(!pt_scene_dirty(&scene));

    PT_Ray ray_x2 = make_ray(2.0);
    CHECK(hit_with(&scene, ray_x2, 4.0, 11, id1));

    CHECK(pt_scene_remove(&scene, id0));
    CHECK(pt_scene_get(&scene, id0) == NULL);
    CHECK(scene.object_count == 1 && scene.next_object_slot == 0);
    CHECK(pt_scene_dirty(&scene));
    pt_scene_rebuild(&scene);
    CHECK(!pt_scene_dirty(&scene));
    CHECK(!pt_scene_intersect(&scene, ray_x0, PT_EPS, 100.0, &rec));
    CHECK(!pt_scene_any_hit(&scene, ray_x0, PT_EPS, 100.0));
    CHECK(hit_with(&scene, ray_x2, 4.0, 11, id1));
    CHECK(pt_scene_any_hit(&scene, ray_x2, PT_EPS, 100.0));

    PT_Shape sphere2 = make_sphere(0.0, 13);
    PT_ObjectId id2 = pt_scene_add_object(&scene, &sphere2);
    CHECK(id2 == id0);
    stored = pt_scene_get(&scene, id2);
    CHECK(stored != NULL && stored->material_index == 13);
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
    CHECK(scene.slots[0] == NULL);
    CHECK(scene.slots[PT_SCENE_OBJECT_MAX_SIZE] == NULL);
    CHECK(scene.object_count == 0 && scene.plane_count == 0);
    return 0;
}

int main(void) {
    PT_SceneAccelParams bvh_params = {2, 0, 0, 0};
    PT_SceneAccelParams uss_params = {0, 3, 3, 3};
    CHECK(run_case(PT_SCENE_BVH, bvh_params, PT_SCENE_USS) == 0);
    CHECK(run_case(PT_SCENE_USS, uss_params, PT_SCENE_BVH) == 0);
    return 0;
}
