#include "pt_bvh.h"
#include <assert.h>
#include <stdlib.h>
#include "pt_shapes.h"

typedef struct {
    PT_AABB bounds;
    PT_Vector3D centroid;
} PT_BVHPrimitive;

static double pt_bvh_centroid_on_axis(const PT_BVHPrimitive* primitive, char axis) {
    switch (axis) {
        case 'x':
            return primitive->centroid.x;
        case 'y':
            return primitive->centroid.y;
        case 'z':
            return primitive->centroid.z;
        default:
            assert(false);
    }
    return 0.0;
}

static void pt_bvh_quickselect(
    const PT_BVHPrimitive* primitives, size_t* indices, size_t nth, size_t begin, size_t end, char axis) {
    assert(primitives != NULL && indices != NULL);
    assert(begin < end && nth >= begin && nth < end);
    assert(axis == 'x' || axis == 'y' || axis == 'z');
    while (end - begin > 1) {
        double pivot = (pt_bvh_centroid_on_axis(&primitives[indices[begin]], axis) +
                        pt_bvh_centroid_on_axis(&primitives[indices[begin + (end - begin) / 2]], axis) +
                        pt_bvh_centroid_on_axis(&primitives[indices[end - 1]], axis)) /
                       3;
        size_t less = begin;
        size_t scan = begin;
        size_t greater = end;
        while (scan < greater) {
            double value = pt_bvh_centroid_on_axis(&primitives[indices[scan]], axis);
            if (value < pivot) {
                size_t tmp = indices[less];
                indices[less] = indices[scan];
                indices[scan] = tmp;
                ++less;
                ++scan;
            } else if (value > pivot) {
                --greater;
                size_t tmp = indices[scan];
                indices[scan] = indices[greater];
                indices[greater] = tmp;
            } else {
                ++scan;
            }
        }
        if (nth < less) {
            end = less;
        } else if (nth >= greater) {
            begin = greater;
        } else {
            return;
        }
    }
}

static PT_BVHNode* pt_bvh_build_node(
    const PT_BVHPrimitive* primitives, size_t* indices, size_t begin, size_t end, size_t leaf_size) {
    assert(primitives != NULL && indices != NULL);
    assert(begin < end && leaf_size > 0);
    PT_BVHNode* node = (PT_BVHNode*)calloc(1, sizeof(PT_BVHNode));
    assert(node != NULL);

    size_t count = end - begin;
    if (count <= leaf_size) {
        node->begin = begin;
        node->end = end;
        node->bounds = primitives[indices[begin]].bounds;
        for (size_t i = begin + 1; i < end; ++i) {
            node->bounds = pt_aabb_merge(&node->bounds, &primitives[indices[i]].bounds);
        }
        return node;
    }

    PT_AABB centroid_bounds = {primitives[indices[begin]].centroid, primitives[indices[begin]].centroid};
    for (size_t i = begin + 1; i < end; ++i) {
        centroid_bounds = pt_aabb_merge_point(&centroid_bounds, primitives[indices[i]].centroid);
    }

    double dx = centroid_bounds.mx.x - centroid_bounds.mn.x;
    double dy = centroid_bounds.mx.y - centroid_bounds.mn.y;
    double dz = centroid_bounds.mx.z - centroid_bounds.mn.z;
    char axis = 'x';
    if (dy > dz && dy > dx) {
        axis = 'y';
    } else if (dz > dy && dz > dx) {
        axis = 'z';
    }
    size_t mid = begin + count / 2;
    pt_bvh_quickselect(primitives, indices, mid, begin, end, axis);

    node->lc = pt_bvh_build_node(primitives, indices, begin, mid, leaf_size);
    node->rc = pt_bvh_build_node(primitives, indices, mid, end, leaf_size);
    node->bounds = pt_aabb_merge(&node->lc->bounds, &node->rc->bounds);
    return node;
}

PT_BVH pt_bvh_build(PT_List* objects, size_t leaf_size) {
    assert(objects != NULL);
    assert(objects->elem_size == sizeof(PT_Shape));
    assert(leaf_size > 0);

    PT_BVH bvh = {0};
    bvh.object_count = objects->size;
    bvh.leaf_size = leaf_size;
    if (objects->size == 0) {
        return bvh;
    }

    PT_BVHPrimitive* primitives = malloc(objects->size * sizeof(PT_BVHPrimitive));
    bvh.indices = malloc(objects->size * sizeof(size_t));
    assert(primitives != NULL && bvh.indices != NULL);

    for (size_t i = 0; i < objects->size; ++i) {
        PT_Shape* shape = (PT_Shape*)pt_list_get(objects, i);
        PT_AABB bounds = pt_shape_bounding_box(shape);
        PT_Vector3D center = pt_vector3d_mul(pt_vector3d_add(bounds.mn, bounds.mx), 0.5);
        primitives[i] = (PT_BVHPrimitive){bounds, center};
        bvh.indices[i] = i;
    }

    bvh.root = pt_bvh_build_node(primitives, bvh.indices, 0, objects->size, leaf_size);
    free(primitives);
    return bvh;
}