#ifndef PT_BVH_H
#define PT_BVH_H

#include "pt_geometry.h"
#include "pt_list.h"

typedef struct PT_BVHNode {
    struct PT_BVHNode *lc, *rc;
    PT_AABB bounds;
    size_t begin, end;  // [begin, end)
} PT_BVHNode;

typedef struct PT_BVH {
    PT_BVHNode* root;
    size_t* indices;
    size_t object_count;
    size_t leaf_size;
} PT_BVH;

PT_BVH pt_bvh_create(const PT_List* objects, size_t leaf_size);
void pt_bvh_destroy(PT_BVH* self);
bool pt_bvh_intersect(
    const PT_BVH* self,
    const PT_List* objects,
    PT_Ray ray,
    double t_mn,
    double t_mx,
    PT_HitRecord* rec);
bool pt_bvh_any_hit(
    const PT_BVH* self,
    const PT_List* objects,
    PT_Ray ray,
    double t_mn,
    double t_mx);

#endif  // PT_BVH_H
