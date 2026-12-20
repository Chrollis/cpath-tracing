#include "pt_bvh.h"
#include "pt_assert.h"
#include <math.h>
#include <stdlib.h>
#include "pt_list.h"
#include "pt_shapes.h"

typedef struct PT_BVHPrimitive {
    PT_AABB bounds;
    PT_Vector3D centroid;
} PT_BVHPrimitive;

static double pt_bvh_primitive_centroid_on_axis(const PT_BVHPrimitive* primitive, char axis) {
    switch (axis) {
        case 'x':
            return primitive->centroid.x;
        case 'y':
            return primitive->centroid.y;
        case 'z':
            return primitive->centroid.z;
        default:
            PT_ASSERT(false);
    }
    return 0.0;
}

static void pt_bvh_primitive_nth_element(
    const PT_BVHPrimitive* primitives, int* indices, int nth, int begin, int end, char axis) {
    PT_ASSERT(primitives != NULL && indices != NULL);
    PT_ASSERT(begin < end && nth >= begin && nth < end);
    PT_ASSERT(axis == 'x' || axis == 'y' || axis == 'z');
    while (end - begin > 1) {
        double pivot = (pt_bvh_primitive_centroid_on_axis(&primitives[indices[begin]], axis) +
                        pt_bvh_primitive_centroid_on_axis(&primitives[indices[begin + (end - begin) / 2]], axis) +
                        pt_bvh_primitive_centroid_on_axis(&primitives[indices[end - 1]], axis)) /
                       3;
        int less = begin;
        int scan = begin;
        int greater = end;
        while (scan < greater) {
            double value = pt_bvh_primitive_centroid_on_axis(&primitives[indices[scan]], axis);
            if (value < pivot) {
                int tmp = indices[less];
                indices[less] = indices[scan];
                indices[scan] = tmp;
                ++less;
                ++scan;
            } else if (value > pivot) {
                --greater;
                int tmp = indices[scan];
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

static PT_BVHNode* pt_bvh_node_create(
    const PT_BVHPrimitive* primitives, int* indices, int begin, int end, int leaf_size) {
    PT_ASSERT(primitives != NULL && indices != NULL);
    PT_ASSERT(begin < end && leaf_size > 0);
    PT_BVHNode* node = (PT_BVHNode*)calloc(1, sizeof(PT_BVHNode));
    PT_ASSERT(node != NULL);

    int count = end - begin;
    if (count <= leaf_size) {
        node->begin = begin;
        node->end = end;
        node->bounds = primitives[indices[begin]].bounds;
        for (int i = begin + 1; i < end; ++i) {
            node->bounds = pt_aabb_merge(&node->bounds, &primitives[indices[i]].bounds);
        }
        return node;
    }

    PT_AABB centroid_bounds = {primitives[indices[begin]].centroid, primitives[indices[begin]].centroid};
    for (int i = begin + 1; i < end; ++i) {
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
    int mid = begin + count / 2;
    pt_bvh_primitive_nth_element(primitives, indices, mid, begin, end, axis);

    node->lc = pt_bvh_node_create(primitives, indices, begin, mid, leaf_size);
    node->rc = pt_bvh_node_create(primitives, indices, mid, end, leaf_size);
    node->bounds = pt_aabb_merge(&node->lc->bounds, &node->rc->bounds);
    return node;
}

PT_BVH pt_bvh_create(PT_Shape* const* slots, int slot_count, int leaf_size) {
    PT_ASSERT(slots != NULL || slot_count == 0);
    PT_ASSERT(slot_count >= 0 && leaf_size > 0);

    PT_BVH bvh = {0};
    int valid_count = 0;
    for (int i = 0; i < slot_count; ++i) {
        if (slots[i] != NULL) ++valid_count;
    }
    if (valid_count == 0) return bvh;

    PT_BVHPrimitive* primitives = malloc(valid_count * sizeof(PT_BVHPrimitive));
    int* primitive_slots = malloc(valid_count * sizeof(int));
    int* order = malloc(valid_count * sizeof(int));
    PT_ASSERT(primitives != NULL && primitive_slots != NULL && order != NULL);

    int valid_index = 0;
    for (int i = 0; i < slot_count; ++i) {
        const PT_Shape* shape = slots[i];
        if (shape == NULL) continue;
        PT_AABB bounds = pt_shape_bounding_box(shape);
        PT_Vector3D center = pt_vector3d_mul(pt_vector3d_add(bounds.mn, bounds.mx), 0.5);
        primitives[valid_index] = (PT_BVHPrimitive){bounds, center};
        primitive_slots[valid_index] = i;
        order[valid_index] = valid_index;
        ++valid_index;
    }
    PT_ASSERT(valid_index == valid_count);

    bvh.root = pt_bvh_node_create(primitives, order, 0, valid_count, leaf_size);
    bvh.indices = malloc(valid_count * sizeof(int));
    PT_ASSERT(bvh.indices != NULL);
    for (int i = 0; i < valid_count; ++i) {
        bvh.indices[i] = primitive_slots[order[i]];
    }

    free(primitives);
    free(primitive_slots);
    free(order);
    return bvh;
}

static void pt_bvh_node_destroy(PT_BVHNode* node) {
    PT_ASSERT(node != NULL);
    if (node->lc != NULL) pt_bvh_node_destroy(node->lc);
    if (node->rc != NULL) pt_bvh_node_destroy(node->rc);
    free(node->lc);
    free(node->rc);
    *node = (PT_BVHNode){0};
}

void pt_bvh_destroy(PT_BVH* self) {
    PT_ASSERT(self != NULL);
    if (self->root != NULL) pt_bvh_node_destroy(self->root);
    free(self->root);
    free(self->indices);
    *self = (PT_BVH){0};
}

bool pt_bvh_intersect(
    const PT_BVH* self,
    PT_Shape* const* slots,
    int slot_count,
    PT_Ray ray,
    double t_mn,
    double t_mx,
    PT_HitRecord* rec) {
    PT_ASSERT(self != NULL && slots != NULL && slot_count >= 0 && rec != NULL);
    if (self->root == NULL || self->indices == NULL) return false;

    double root_en = t_mn;
    double root_ex = t_mx;
    if (!pt_aabb_hit(&self->root->bounds, ray, t_mn, t_mx, &root_en, &root_ex)) {
        return false;
    }

    typedef struct PT_BVHStackEntry {
        const PT_BVHNode* node;
        double t_mn, t_mx;
    } PT_BVHStackEntry;
    PT_List stack = pt_list_create(0, NULL, (int)sizeof(PT_BVHStackEntry));
    pt_list_reserve(&stack, 64);
    PT_BVHStackEntry root_entry = {self->root, root_en, root_ex};
    pt_list_push_back(&stack, &root_entry);

    double closest_so_far = t_mx;
    bool hit = false;

    while (!pt_list_empty(&stack)) {
        PT_BVHStackEntry top = *(PT_BVHStackEntry*)pt_list_back(&stack);
        pt_list_pop_back(&stack);
        if (top.t_mn >= closest_so_far) continue;

        if (!top.node->lc && !top.node->rc) {
            PT_HitRecord candidate = {0};
            for (int i = top.node->begin; i < top.node->end; ++i) {
                int slot = self->indices[i];
                PT_ASSERT(slot >= 0 && slot < slot_count);
                if (slot < 0 || slot >= slot_count) continue;
                const PT_Shape* obj = slots[slot];
                if (obj == NULL) continue;
                candidate.object_id = slot;
                if (pt_shape_intersect(obj, ray, top.t_mn, closest_so_far, &candidate)) {
                    hit = true;
                    *rec = candidate;
                    closest_so_far = rec->t;
                }
            }
        } else {
            double tl_en = top.t_mn, tl_ex = top.t_mx;
            double tr_en = top.t_mn, tr_ex = top.t_mx;
            bool hit_l =
                top.node->lc ? pt_aabb_hit(&top.node->lc->bounds, ray, top.t_mn, top.t_mx, &tl_en, &tl_ex) : false;
            bool hit_r =
                top.node->rc ? pt_aabb_hit(&top.node->rc->bounds, ray, top.t_mn, top.t_mx, &tr_en, &tr_ex) : false;
            if (hit_l && hit_r) {
                PT_BVHStackEntry l = {top.node->lc, tl_en, fmin(tl_ex, closest_so_far)};
                PT_BVHStackEntry r = {top.node->rc, tr_en, fmin(tr_ex, closest_so_far)};
                if (tl_en < tr_en) {
                    pt_list_push_back(&stack, &r);
                    pt_list_push_back(&stack, &l);
                } else {
                    pt_list_push_back(&stack, &l);
                    pt_list_push_back(&stack, &r);
                }
            } else if (hit_l) {
                PT_BVHStackEntry l = {top.node->lc, tl_en, fmin(tl_ex, closest_so_far)};
                pt_list_push_back(&stack, &l);
            } else if (hit_r) {
                PT_BVHStackEntry r = {top.node->rc, tr_en, fmin(tr_ex, closest_so_far)};
                pt_list_push_back(&stack, &r);
            }
        }
    }
    pt_list_destroy(&stack);
    return hit;
}

bool pt_bvh_any_hit(
    const PT_BVH* self,
    PT_Shape* const* slots,
    int slot_count,
    PT_Ray ray,
    double t_mn,
    double t_mx) {
    PT_ASSERT(self != NULL && slots != NULL && slot_count >= 0);
    if (self->root == NULL || self->indices == NULL) return false;

    double root_en = t_mn;
    double root_ex = t_mx;
    if (!pt_aabb_hit(&self->root->bounds, ray, t_mn, t_mx, &root_en, &root_ex)) {
        return false;
    }

    typedef struct PT_BVHStackEntry {
        const PT_BVHNode* node;
        double t_mn, t_mx;
    } PT_BVHStackEntry;
    PT_List stack = pt_list_create(0, NULL, (int)sizeof(PT_BVHStackEntry));
    pt_list_reserve(&stack, 64);
    PT_BVHStackEntry root_entry = {self->root, root_en, root_ex};
    pt_list_push_back(&stack, &root_entry);

    bool hit = false;
    while (!pt_list_empty(&stack)) {
        PT_BVHStackEntry top = *(PT_BVHStackEntry*)pt_list_back(&stack);
        pt_list_pop_back(&stack);
        if (top.t_mn >= t_mx) continue;

        if (!top.node->lc && !top.node->rc) {
            for (int i = top.node->begin; i < top.node->end; ++i) {
                int slot = self->indices[i];
                PT_ASSERT(slot >= 0 && slot < slot_count);
                if (slot < 0 || slot >= slot_count) continue;
                const PT_Shape* obj = slots[slot];
                if (obj == NULL) continue;
                if (pt_shape_any_hit(obj, ray, top.t_mn, t_mx)) {
                    hit = true;
                    break;
                }
            }
            if (hit) break;
        } else {
            double tl_en = top.t_mn, tl_ex = top.t_mx;
            double tr_en = top.t_mn, tr_ex = top.t_mx;
            bool hit_l =
                top.node->lc ? pt_aabb_hit(&top.node->lc->bounds, ray, top.t_mn, top.t_mx, &tl_en, &tl_ex) : false;
            bool hit_r =
                top.node->rc ? pt_aabb_hit(&top.node->rc->bounds, ray, top.t_mn, top.t_mx, &tr_en, &tr_ex) : false;
            if (hit_l && hit_r) {
                PT_BVHStackEntry l = {top.node->lc, tl_en, fmin(tl_ex, t_mx)};
                PT_BVHStackEntry r = {top.node->rc, tr_en, fmin(tr_ex, t_mx)};
                if (tl_en < tr_en) {
                    pt_list_push_back(&stack, &r);
                    pt_list_push_back(&stack, &l);
                } else {
                    pt_list_push_back(&stack, &l);
                    pt_list_push_back(&stack, &r);
                }
            } else if (hit_l) {
                PT_BVHStackEntry l = {top.node->lc, tl_en, fmin(tl_ex, t_mx)};
                pt_list_push_back(&stack, &l);
            } else if (hit_r) {
                PT_BVHStackEntry r = {top.node->rc, tr_en, fmin(tr_ex, t_mx)};
                pt_list_push_back(&stack, &r);
            }
        }
    }
    pt_list_destroy(&stack);
    return hit;
}
