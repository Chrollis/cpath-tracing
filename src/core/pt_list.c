#include "pt_list.h"
#include <assert.h>
#include <memory.h>
#include <stdlib.h>

PT_List pt_list_create(size_t n, const void* val, size_t elem_size) {
    if (n != 0) assert(val != NULL);
    assert(elem_size > 0 && n <= SIZE_MAX / elem_size);

    if (n == 0) {
        return (PT_List){NULL, 0, 0, elem_size};
    }

    uint8_t* n_data = (uint8_t*)malloc(n * elem_size);
    assert(n_data != NULL);
    for (size_t i = 0, offset = 0; i < n; ++i, offset += elem_size) {
        memcpy(n_data + offset, val, elem_size);
    }
    return (PT_List){n_data, n, n, elem_size};
}

void pt_list_destroy(PT_List* self) {
    assert(self != NULL);
    free(self->data);
    *self = (PT_List){0};
}

PT_List pt_list_copy(const PT_List* self) {
    assert(self != NULL);

    if (self->capacity == 0) {
        return (PT_List){NULL, 0, 0, self->elem_size};
    }

    uint8_t* n_data = (uint8_t*)malloc(self->capacity * self->elem_size);
    assert(n_data != NULL);
    if (self->size != 0) memcpy(n_data, self->data, self->size * self->elem_size);

    return (PT_List){n_data, self->size, self->capacity, self->elem_size};
}

size_t pt_list_max_size(const PT_List* self) {
    assert(self != NULL && self->elem_size > 0);
    return SIZE_MAX / self->elem_size;
}

void pt_list_resize(PT_List* self, size_t n, const void* val) {
    assert(self != NULL);
    if (n == self->size) return;

    if (n > self->size) {
        assert(val != NULL && n <= pt_list_max_size(self));

        if (n > self->capacity) {
            size_t n_capacity = n > pt_list_max_size(self) / 2 ? n : n + n;
            pt_list_reserve(self, n_capacity);
        }

        for (size_t i = self->size; i < n; ++i) {
            memcpy(self->data + i * self->elem_size, val, self->elem_size);
        }
    }

    self->size = n;
}

void pt_list_reserve(PT_List* self, size_t n) {
    assert(self != NULL);
    if (n <= self->capacity) return;
    assert(n <= pt_list_max_size(self));

    uint8_t* n_data = (uint8_t*)realloc(self->data, n * self->elem_size);
    assert(n_data != NULL);
    self->data = n_data;
    self->capacity = n;
}

void* pt_list_front(PT_List* self) {
    assert(self != NULL && self->size >= 1);
    return self->data;
}

void* pt_list_back(PT_List* self) {
    assert(self != NULL && self->size >= 1);
    return self->data + (self->size - 1) * self->elem_size;
}

void* pt_list_get(PT_List* self, size_t index) {
    assert(self != NULL && self->size > index);
    return self->data + index * self->elem_size;
}

const void* pt_list_get_const(const PT_List* self, size_t index) {
    assert(self != NULL && self->size > index);
    return self->data + index * self->elem_size;
}

void pt_list_push_back(PT_List* self, const void* val) {
    assert(self != NULL && val != NULL);
    assert(self->size < pt_list_max_size(self));

    if (self->size == self->capacity) {
        size_t n_size = self->size + 1;
        size_t n_capacity = n_size > pt_list_max_size(self) / 2 ? n_size : n_size + n_size;
        pt_list_reserve(self, n_capacity);
    }
    memcpy(self->data + self->elem_size * self->size, val, self->elem_size);
    self->size += 1;
}

void pt_list_pop_back(PT_List* self) {
    assert(self != NULL && self->size >= 1);
    self->size -= 1;
}

bool pt_list_empty(const PT_List* self) {
    assert(self != NULL);
    return self->size == 0;
}

void pt_list_clear(PT_List* self) {
    assert(self != NULL);
    self->size = 0;
}

void pt_list_shrink_to_fit(PT_List* self) {
    assert(self != NULL);
    if (self->size == self->capacity) return;

    if (self->size == 0) {
        free(self->data);
        self->data = NULL;
        self->capacity = 0;
        return;
    }

    uint8_t* n_data = (uint8_t*)realloc(self->data, self->size * self->elem_size);
    assert(n_data != NULL);
    self->data = n_data;
    self->capacity = self->size;
}
