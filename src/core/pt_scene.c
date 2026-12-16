#include "pt_scene.h"
#include <stdlib.h>
#include "pt_shapes.h"

PT_Scene pt_scene_create(PT_SceneKind kind);
PT_Scene pt_scene_destroy(PT_Scene* self);
bool pt_scene_intersect(const PT_Scene* self, PT_Ray ray, double t_mn, double t_mx, PT_HitRecord* rec);
bool pt_scene_any_hit(const PT_USS* scene, PT_Ray ray, double t_mn, double t_mx);