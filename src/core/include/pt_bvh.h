#ifndef PT_BVH_H
#define PT_BVH_H

#include "pt_geometry.h"
#include "pt_list.h"

typedef struct PT_BVHNode {
    struct PT_BVHNode *lc, *rc;
    PT_AABB bounds;
    size_t begin, end;  // [begin, end)
} PT_BVHNode;

typedef struct {
    PT_BVHNode* root;
    size_t* indices;
    size_t object_count;
    size_t leaf_size;
} PT_BVH;

PT_BVH pt_bvh_build(PT_List* objects, size_t leaf_size);

#endif  // PT_BVH_H
