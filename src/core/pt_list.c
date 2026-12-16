#include "pt_list.h"
#include <assert.h>
#include <memory.h>
#include <stdlib.h>
#include <string.h>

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

PT_List pt_list_move(PT_List* self) {
    assert(self != NULL);
    PT_List cp = {self->data, self->size, self->capacity, self->elem_size};
    *self = (PT_List){0};
    return cp;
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

static size_t pt_list_max_size(const PT_List* self) {
    assert(self != NULL && self->elem_size > 0);
    return SIZE_MAX / self->elem_size;
}

static size_t pt_list_new_size(const PT_List* self, size_t required) {
    assert(self != NULL && required <= pt_list_max_size(self));
    if (required <= self->capacity) return self->capacity;
    if (self->size / 2 <= pt_list_max_size(self) - required) return self->size / 2 + required;
    return required;
}

typedef struct PT_ListTempCopy {
    const uint8_t* data;
    uint8_t* owned;
} PT_ListTempCopy;

static PT_ListTempCopy pt_list_temp_borrow_or_copy(const PT_List* self, const void* data, size_t bytes) {
    assert(self != NULL && data != NULL && bytes > 0);
    PT_ListTempCopy result = {(const uint8_t*)data, NULL};

    uintptr_t begin = (uintptr_t)self->data;
    uintptr_t end = begin + self->elem_size * self->size;
    uintptr_t address = (uintptr_t)data;

    if (self->size != 0 && address >= begin && address < end) {
        result.owned = (uint8_t*)malloc(bytes);
        assert(result.owned != NULL);
        memcpy(result.owned, data, bytes);
        result.data = result.owned;
    }
    return result;
}

static void pt_list_temp_destroy(PT_ListTempCopy* self) {
    assert(self != NULL);
    free(self->owned);
    *self = (PT_ListTempCopy){0};
}

void pt_list_resize(PT_List* self, size_t n, const void* val) {
    assert(self != NULL);
    if (n == self->size) return;
    if (n > self->size) {
        assert(val != NULL && n <= pt_list_max_size(self));
        if (n > self->capacity) {
            size_t n_capacity = pt_list_new_size(self, n);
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

    PT_ListTempCopy tmp = pt_list_temp_borrow_or_copy(self, val, self->elem_size);

    if (self->size == self->capacity) {
        size_t n_capacity = pt_list_new_size(self, self->size + 1);
        pt_list_reserve(self, n_capacity);
    }
    memcpy(self->data + self->elem_size * self->size, tmp.data, self->elem_size);
    pt_list_temp_destroy(&tmp);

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

void pt_list_assign(PT_List* self, size_t n, const void* val) {
    assert(self != NULL && n <= pt_list_max_size(self));

    if (n == 0) {
        self->size = 0;
        return;
    }
    assert(val != NULL);

    PT_ListTempCopy tmp = pt_list_temp_borrow_or_copy(self, val, self->elem_size);

    if (n > self->capacity) {
        pt_list_reserve(self, n);
    }
    for (size_t i = 0; i < n; ++i) {
        memmove(self->data + i * self->elem_size, tmp.data, self->elem_size);
    }
    pt_list_temp_destroy(&tmp);
    self->size = n;
}

void pt_list_assign_range(PT_List* self, PT_List* src, size_t begin, size_t end) {
    assert(self != NULL && src != NULL && self->elem_size == src->elem_size);
    assert(begin <= src->size && end <= src->size && begin <= end);

    size_t n_size = end - begin;
    if (n_size == 0) {
        self->size = 0;
        return;
    }
    assert(n_size <= pt_list_max_size(self));
    size_t mem_size = n_size * self->elem_size;

    PT_ListTempCopy tmp = pt_list_temp_borrow_or_copy(
        self, src->data + begin * src->elem_size, mem_size);

    if (n_size > self->capacity) {
        pt_list_reserve(self, n_size);
    }
    memmove(self->data, tmp.data, mem_size);
    pt_list_temp_destroy(&tmp);
    self->size = n_size;
}

size_t pt_list_insert(PT_List* self, size_t pos, const void* val) {
    assert(self != NULL && val != NULL && pos <= self->size);
    assert(self->size < pt_list_max_size(self));

    PT_ListTempCopy tmp = pt_list_temp_borrow_or_copy(self, val, self->elem_size);

    if (self->size == self->capacity) {
        size_t n_capacity = pt_list_new_size(self, self->size + 1);
        pt_list_reserve(self, n_capacity);
    }

    uint8_t* st = self->data + pos * self->elem_size;
    if (self->size != pos) memmove(st + self->elem_size, st, (self->size - pos) * self->elem_size);
    memcpy(st, tmp.data, self->elem_size);

    self->size += 1;
    pt_list_temp_destroy(&tmp);
    return pos;
}

size_t pt_list_insert_range(PT_List* self, size_t pos, PT_List* src, size_t begin, size_t end) {
    assert(self != NULL && pos <= self->size && src != NULL && self->elem_size == src->elem_size);
    assert(begin <= src->size && end <= src->size && begin <= end);
    size_t count = end - begin;
    if (count == 0) return pos;
    assert(count <= pt_list_max_size(self) - self->size);
    size_t mem_size = count * self->elem_size;

    PT_ListTempCopy tmp = pt_list_temp_borrow_or_copy(
        self, src->data + begin * src->elem_size, mem_size);

    if (self->size + count > self->capacity) {
        size_t n_capacity = pt_list_new_size(self, self->size + count);
        pt_list_reserve(self, n_capacity);
    }

    uint8_t* st = self->data + pos * self->elem_size;
    if (self->size != pos) memmove(st + count * self->elem_size, st, (self->size - pos) * self->elem_size);
    memcpy(st, tmp.data, mem_size);

    self->size += count;
    pt_list_temp_destroy(&tmp);
    return pos;
}

size_t pt_list_erase(PT_List* self, size_t pos) {
    assert(self != NULL && pos < self->size);
    uint8_t* st = self->data + pos * self->elem_size;
    if (self->size - 1 != pos) memmove(st, st + self->elem_size, (self->size - pos - 1) * self->elem_size);
    self->size -= 1;
    return pos;
}

size_t pt_list_erase_range(PT_List* self, size_t begin, size_t end) {
    assert(self != NULL && begin <= self->size && end <= self->size && begin <= end);
    size_t count = end - begin;
    if (count == 0) return begin;
    uint8_t* st = self->data + begin * self->elem_size;
    if (self->size != end) memmove(st, st + count * self->elem_size, (self->size - end) * self->elem_size);
    self->size -= count;
    return begin;
}

size_t pt_list_erase_if(PT_List* self, bool (*pred)(const void*)) {
    assert(self != NULL && pred != NULL);
    size_t write = 0;
    size_t removed = 0;

    for (size_t read = 0; read < self->size; ++read) {
        void* src = self->data + read * self->elem_size;
        if (pred(src)) {
            ++removed;
            continue;
        }
        if (write != read) {
            memmove(self->data + write * self->elem_size, src, self->elem_size);
        }
        ++write;
    }
    self->size = write;
    return removed;
}
