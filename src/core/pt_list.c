#include "pt_list.h"
#include <assert.h>
#include <memory.h>
#include <stdlib.h>

PT_List pt_list_create(size_t n, const void* val, size_t elem_size) {
    if (n != 0) assert(val != NULL);
    assert(elem_size > 0 && n <= SIZE_MAX / elem_size);

    uint8_t* n_data = (uint8_t*)malloc(n * elem_size);
    if (n != 0) {
        assert(n_data != NULL);
        for (size_t i = 0, offset = 0; i < n; ++i, offset += elem_size) {
            memcpy(n_data + offset, val, elem_size);
        }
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
    uint8_t* n_data = (uint8_t*)malloc(self->capacity * self->elem_size);
    if (self->capacity != 0) {
        assert(n_data != NULL);
        if (self->size != 0) memcpy(n_data, self->data, self->size * self->elem_size);
    }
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
    }
    size_t n_capacity = n > pt_list_max_size(self) / 2 ? n : n + n;
    if (n_capacity > self->capacity) {
        uint8_t* n_data = (uint8_t*)malloc(n_capacity * self->elem_size);
        if (n_capacity != 0) {
            assert(n_data != NULL);
            self->capacity = n_capacity;
            if (n > self->size) {
                if (self->size != 0) memcpy(n_data, self->data, self->size * self->elem_size);
            } else {
                if (n != 0) memcpy(n_data, self->data, n * self->elem_size);
            }
            free(self->data);
            self->data = n_data;
        }
    }
    for (size_t i = self->size, offset = self->size * self->elem_size; i < n; ++i, offset += self->elem_size) {
        memcpy(self->data + offset, val, self->elem_size);
    }
    self->size = n;
}

void pt_list_reserve(PT_List* self, size_t n) {
    assert(self != NULL);
    if (n <= self->capacity) return;
    assert(n <= pt_list_max_size(self));
    uint8_t* n_data = (uint8_t*)malloc(n * self->elem_size);
    if (n != 0) {
        assert(n_data != NULL);
        self->capacity = n;
        if (self->size != 0) memcpy(n_data, self->data, self->size * self->elem_size);
        free(self->data);
        self->data = n_data;
    }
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

void pt_list_push_back(PT_List* self, const void* val) {
    assert(self != NULL && val != NULL);
    if (self->size + 1 > self->capacity) {
        size_t n_size = self->size + 1;
        assert(n_size <= pt_list_max_size(self));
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
    uint8_t* n_data = (uint8_t*)malloc(self->size * self->elem_size);
    if (self->size != 0) {
        assert(n_data != NULL);
        memcpy(n_data, self->data, self->size * self->elem_size);
    }
    free(self->data);
    self->data = n_data;
    self->capacity = self->size;
}