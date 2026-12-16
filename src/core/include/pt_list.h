#ifndef PT_LIST_H
#define PT_LIST_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct PT_List {
    uint8_t* data;
    size_t size;
    size_t capacity;
    size_t elem_size;
} PT_List;

PT_List pt_list_create(size_t n, const void* val, size_t elem_size);
void pt_list_destroy(PT_List* self);
PT_List pt_list_move(PT_List* self);
PT_List pt_list_copy(const PT_List* self);

void pt_list_resize(PT_List* self, size_t n, const void* val);
void pt_list_reserve(PT_List* self, size_t n);

void* pt_list_front(PT_List* self);
void* pt_list_back(PT_List* self);
void* pt_list_get(PT_List* self, size_t index);
const void* pt_list_get_const(const PT_List* self, size_t index);

void pt_list_push_back(PT_List* self, const void* val);
void pt_list_pop_back(PT_List* self);
bool pt_list_empty(const PT_List* self);
void pt_list_clear(PT_List* self);
void pt_list_shrink_to_fit(PT_List* self);

void pt_list_assign(PT_List* self, size_t n, const void* val);
void pt_list_assign_range(PT_List* self, PT_List* src, size_t begin, size_t end);  // [begin, end)
size_t pt_list_insert(PT_List* self, size_t pos, const void* val);
size_t pt_list_insert_range(PT_List* self, size_t pos, PT_List* src, size_t begin, size_t end);  // [begin, end)
size_t pt_list_erase(PT_List* self, size_t pos);  // Returns the position of the next element, or size if at end
size_t pt_list_erase_range(
    PT_List* self,
    size_t begin,
    size_t end);  // [begin, end), returns the position of the next element, or size if at end
size_t pt_list_erase_if(PT_List* self, bool (*pred)(const void*));  // Returns the count of removed elements

#endif  // PT_LIST_H
