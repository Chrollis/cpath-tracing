#include "pt_medium.h"
#include "pt_assert.h"
#include <math.h>

const PT_MediumEntry PT_MEDIUM_AIR = {
    .object_id = PT_OBJECT_ID_INVALID,
    .ior = 1.000292,
    .absorption = {0.0, 0.0, 0.0},
};

PT_Color pt_medium_absorption_from_base_color(PT_Color base_color) {
    return (PT_Color){
        -log(pt_clamp(base_color.r, PT_EPS, 1.0)),
        -log(pt_clamp(base_color.g, PT_EPS, 1.0)),
        -log(pt_clamp(base_color.b, PT_EPS, 1.0)),
    };
}

PT_Color pt_medium_transmittance(PT_Color absorption, double distance) {
    PT_ASSERT(absorption.r >= 0.0 && absorption.g >= 0.0 && absorption.b >= 0.0);
    PT_ASSERT(distance >= 0.0);
    return (PT_Color){
        exp(-absorption.r * distance),
        exp(-absorption.g * distance),
        exp(-absorption.b * distance),
    };
}

PT_MediumStack pt_medium_stack_create(int reserve_capacity) {
    PT_List st = pt_list_create(0, NULL, (int)sizeof(PT_MediumEntry));
    pt_list_reserve(&st, reserve_capacity);
    return (PT_MediumStack){st};
}

void pt_medium_stack_destroy(PT_MediumStack* self) {
    PT_ASSERT(self != NULL);
    pt_list_destroy(&self->items);
    *self = (PT_MediumStack){0};
}

void pt_medium_stack_clear(PT_MediumStack* self) {
    PT_ASSERT(self != NULL);
    pt_list_clear(&self->items);
}

bool pt_medium_stack_empty(const PT_MediumStack* self) {
    PT_ASSERT(self != NULL);
    return pt_list_empty(&self->items);
}

int pt_medium_stack_size(const PT_MediumStack* self) {
    PT_ASSERT(self != NULL);
    return self->items.size;
}

PT_MediumEntry pt_medium_stack_top(PT_MediumStack* self) {
    PT_ASSERT(self != NULL);
    PT_ASSERT(!pt_medium_stack_empty(self));
    return *(PT_MediumEntry*)pt_list_back(&self->items);
}

PT_MediumEntry pt_medium_stack_below_top(PT_MediumStack* self) {
    PT_ASSERT(self != NULL && self->items.size >= 1);
    if (self->items.size >= 2)
        return *(PT_MediumEntry*)pt_list_get(&self->items, self->items.size - 2);
    else
        return PT_MEDIUM_AIR;
}

void pt_medium_stack_push(PT_MediumStack* self, PT_MediumEntry entry) {
    PT_ASSERT(self != NULL);
    pt_list_push_back(&self->items, &entry);
}

void pt_medium_stack_pop(PT_MediumStack* self) {
    PT_ASSERT(self != NULL);
    PT_ASSERT(!pt_medium_stack_empty(self));
    pt_list_pop_back(&self->items);
}

void pt_medium_stack_pop_matching(PT_MediumStack* self, PT_ObjectId object_id) {
    PT_ASSERT(self != NULL);
    PT_ASSERT(!pt_medium_stack_empty(self));
    PT_MediumEntry top = pt_medium_stack_top(self);
    PT_ASSERT(top.object_id == object_id);
    pt_list_pop_back(&self->items);
}

PT_MediumEntry pt_medium_stack_current(PT_MediumStack* self) {
    PT_ASSERT(self != NULL);
    if (pt_medium_stack_empty(self)) {
        return PT_MEDIUM_AIR;
    }
    return pt_medium_stack_top(self);
}

double pt_medium_stack_current_ior(PT_MediumStack* self) {
    PT_ASSERT(self != NULL);
    return pt_medium_stack_current(self).ior;
}
