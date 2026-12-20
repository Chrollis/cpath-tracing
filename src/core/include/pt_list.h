#ifndef PT_LIST_H
#define PT_LIST_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct PT_List {
    uint8_t* data;
    int size;
    int capacity;
    int elem_size;
} PT_List;

PT_List pt_list_create(int n, const void* val, int elem_size);
void pt_list_destroy(PT_List* self);
PT_List pt_list_move(PT_List* self);
PT_List pt_list_copy(const PT_List* self);

void pt_list_resize(PT_List* self, int n, const void* val);
void pt_list_reserve(PT_List* self, int n);
void pt_list_reverse(PT_List* self, int begin, int end);  // [begin, end)

void* pt_list_front(PT_List* self);
void* pt_list_back(PT_List* self);
void* pt_list_get(PT_List* self, int index);
const void* pt_list_get_const(const PT_List* self, int index);

void pt_list_push_back(PT_List* self, const void* val);
void pt_list_pop_back(PT_List* self);
bool pt_list_empty(const PT_List* self);
void pt_list_clear(PT_List* self);
void pt_list_shrink_to_fit(PT_List* self);

void pt_list_assign(PT_List* self, int n, const void* val);
void pt_list_assign_range(PT_List* self, PT_List* src, int begin, int end);  // [begin, end)
int pt_list_insert(PT_List* self, int pos, const void* val);
int pt_list_insert_range(PT_List* self, int pos, PT_List* src, int begin, int end);  // [begin, end)
int pt_list_erase(PT_List* self, int pos);  // Returns the position of the next element, or size if at end
int pt_list_erase_range(
    PT_List* self,
    int begin,
    int end);  // [begin, end), returns the position of the next element, or size if at end
int pt_list_erase_if(PT_List* self, bool (*pred)(const void*));  // Returns the count of removed elements

#endif  // PT_LIST_H
