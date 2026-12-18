#ifndef PT_BVH_H
#define PT_BVH_H

#include "pt_shapes.h"

typedef struct PT_BVHNode {
    struct PT_BVHNode *lc, *rc;
    PT_AABB bounds;
    int begin, end;  // [begin, end)
} PT_BVHNode;

typedef struct PT_BVH {
    PT_BVHNode* root;
    int* indices;
} PT_BVH;

PT_BVH pt_bvh_create(PT_Shape* const* slots, int slot_count, int leaf_size);
void pt_bvh_destroy(PT_BVH* self);
bool pt_bvh_intersect(
    const PT_BVH* self,
    PT_Shape* const* slots,
    int slot_count,
    PT_Ray ray,
    double t_mn,
    double t_mx,
    PT_HitRecord* rec);
bool pt_bvh_any_hit(
    const PT_BVH* self,
    PT_Shape* const* slots,
    int slot_count,
    PT_Ray ray,
    double t_mn,
    double t_mx);

#endif  // PT_BVH_H
