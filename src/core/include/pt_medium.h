#ifndef PT_MEDIUM_H
#define PT_MEDIUM_H

#include <stdint.h>
#include "pt_color.h"
#include "pt_geometry.h"
#include "pt_list.h"

typedef struct PT_MediumEntry {
    PT_ObjectId object_id;
    double ior;
    PT_Color absorption;
} PT_MediumEntry;

extern const PT_MediumEntry PT_MEDIUM_AIR;

typedef struct PT_MediumStack {
    PT_List items;
} PT_MediumStack;

PT_MediumStack pt_medium_stack_create(size_t reserve_capacity);

void pt_medium_stack_destroy(PT_MediumStack* self);
void pt_medium_stack_clear(PT_MediumStack* self);

bool pt_medium_stack_empty(const PT_MediumStack* self);
size_t pt_medium_stack_size(const PT_MediumStack* self);

PT_MediumEntry pt_medium_stack_top(PT_MediumStack* self);
PT_MediumEntry pt_medium_stack_below_top(PT_MediumStack* self);

void pt_medium_stack_push(PT_MediumStack* self, PT_MediumEntry entry);
void pt_medium_stack_pop(PT_MediumStack* self);
void pt_medium_stack_pop_matching(PT_MediumStack* self, PT_ObjectId object_id);

PT_MediumEntry pt_medium_stack_current(PT_MediumStack* self);
double pt_medium_stack_current_ior(PT_MediumStack* self);

#endif  // PT_MEDIUM_H
