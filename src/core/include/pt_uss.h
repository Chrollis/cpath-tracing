#ifndef PT_USS_H
#define PT_USS_H

#include "pt_geometry.h"
#include "pt_list.h"
#include "pt_maths.h"
#include "pt_shapes.h"

typedef struct PT_USSCell {
    PT_List indices;
} PT_USSCell;

typedef struct PT_USS {
    size_t nx, ny, nz;
    size_t cell_count;

    PT_USSCell* cells;
    PT_AABB bounds;
    PT_Vector3D step, inv_step;
} PT_USS;

PT_USS pt_uss_create(PT_Shape* const* slots, size_t slot_count, size_t nx, size_t ny, size_t nz);
void pt_uss_destroy(PT_USS* self);
bool pt_uss_intersect(
    const PT_USS* self,
    PT_Shape* const* slots,
    size_t slot_count,
    PT_Ray ray,
    double t_mn,
    double t_mx,
    PT_HitRecord* rec);
bool pt_uss_any_hit(
    const PT_USS* self,
    PT_Shape* const* slots,
    size_t slot_count,
    PT_Ray ray,
    double t_mn,
    double t_mx);

#endif  // PT_USS_H
