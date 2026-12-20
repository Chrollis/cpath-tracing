#include "pt_list.h"
#include "pt_assert.h"
#include <limits.h>
#include <memory.h>
#include <stdlib.h>
#include <string.h>

PT_List pt_list_create(int n, const void* val, int elem_size) {
    if (n != 0) PT_ASSERT(val != NULL);
    PT_ASSERT(n >= 0 && elem_size > 0 && n <= INT_MAX / elem_size);

    if (n == 0) {
        return (PT_List){NULL, 0, 0, elem_size};
    }

    uint8_t* n_data = (uint8_t*)malloc(n * elem_size);
    PT_ASSERT(n_data != NULL);
    for (int i = 0, offset = 0; i < n; ++i, offset += elem_size) {
        memcpy(n_data + offset, val, elem_size);
    }
    return (PT_List){n_data, n, n, elem_size};
}

void pt_list_destroy(PT_List* self) {
    PT_ASSERT(self != NULL);
    free(self->data);
    *self = (PT_List){0};
}

PT_List pt_list_move(PT_List* self) {
    PT_ASSERT(self != NULL);
    PT_List cp = {self->data, self->size, self->capacity, self->elem_size};
    *self = (PT_List){0};
    return cp;
}

PT_List pt_list_copy(const PT_List* self) {
    PT_ASSERT(self != NULL);

    if (self->capacity == 0) {
        return (PT_List){NULL, 0, 0, self->elem_size};
    }

    uint8_t* n_data = (uint8_t*)malloc(self->capacity * self->elem_size);
    PT_ASSERT(n_data != NULL);
    if (self->size != 0) memcpy(n_data, self->data, self->size * self->elem_size);

    return (PT_List){n_data, self->size, self->capacity, self->elem_size};
}

static int pt_list_max_size(const PT_List* self) {
    PT_ASSERT(self != NULL && self->elem_size > 0);
    return INT_MAX / self->elem_size;
}

static int pt_list_new_size(const PT_List* self, int required) {
    PT_ASSERT(self != NULL && required >= 0 && required <= pt_list_max_size(self));
    if (required <= self->capacity) return self->capacity;
    if (self->size / 2 <= pt_list_max_size(self) - required) return self->size / 2 + required;
    return required;
}

typedef struct PT_ListTempCopy {
    const uint8_t* data;
    uint8_t* owned;
} PT_ListTempCopy;

static PT_ListTempCopy pt_list_temp_borrow_or_copy(const PT_List* self, const void* data, int bytes) {
    PT_ASSERT(self != NULL && data != NULL && bytes > 0);
    PT_ListTempCopy result = {(const uint8_t*)data, NULL};

    uintptr_t begin = (uintptr_t)self->data;
    uintptr_t end = begin + self->elem_size * self->size;
    uintptr_t address = (uintptr_t)data;

    if (self->size != 0 && address >= begin && address < end) {
        result.owned = (uint8_t*)malloc(bytes);
        PT_ASSERT(result.owned != NULL);
        memcpy(result.owned, data, bytes);
        result.data = result.owned;
    }
    return result;
}

static void pt_list_temp_destroy(PT_ListTempCopy* self) {
    PT_ASSERT(self != NULL);
    free(self->owned);
    *self = (PT_ListTempCopy){0};
}

void pt_list_resize(PT_List* self, int n, const void* val) {
    PT_ASSERT(self != NULL && n >= 0);
    if (n == self->size) return;
    if (n > self->size) {
        PT_ASSERT(val != NULL && n <= pt_list_max_size(self));
        if (n > self->capacity) {
            int n_capacity = pt_list_new_size(self, n);
            pt_list_reserve(self, n_capacity);
        }
        for (int i = self->size; i < n; ++i) {
            memcpy(self->data + i * self->elem_size, val, self->elem_size);
        }
    }
    self->size = n;
}

void pt_list_reserve(PT_List* self, int n) {
    PT_ASSERT(self != NULL && n >= 0);
    if (n <= self->capacity) return;
    PT_ASSERT(n <= pt_list_max_size(self));

    uint8_t* n_data = (uint8_t*)realloc(self->data, n * self->elem_size);
    PT_ASSERT(n_data != NULL);
    self->data = n_data;
    self->capacity = n;
}

void pt_list_reverse(PT_List* self, int begin, int end) {
    PT_ASSERT(self != NULL && begin <= end);
    PT_ASSERT(begin >= 0 && end <= self->size);
    if (end - begin < 2) return;
    uint8_t* tmp = (uint8_t*)malloc(self->elem_size);
    for (int i = 0;; ++i) {
        int a = begin + i;
        int b = end - i - 1;
        if (a >= b) break;
        uint8_t* a_val = self->data + a * self->elem_size;
        uint8_t* b_val = self->data + b * self->elem_size;
        memmove(tmp, a_val, self->elem_size);
        memmove(a_val, b_val, self->elem_size);
        memmove(b_val, tmp, self->elem_size);
    }
    free(tmp);
}

void* pt_list_front(PT_List* self) {
    PT_ASSERT(self != NULL && self->size >= 1);
    return self->data;
}

void* pt_list_back(PT_List* self) {
    PT_ASSERT(self != NULL && self->size >= 1);
    return self->data + (self->size - 1) * self->elem_size;
}

void* pt_list_get(PT_List* self, int index) {
    PT_ASSERT(self != NULL && index >= 0 && self->size > index);
    return self->data + index * self->elem_size;
}

const void* pt_list_get_const(const PT_List* self, int index) {
    PT_ASSERT(self != NULL && index >= 0 && self->size > index);
    return self->data + index * self->elem_size;
}

void pt_list_push_back(PT_List* self, const void* val) {
    PT_ASSERT(self != NULL && val != NULL);
    PT_ASSERT(self->size < pt_list_max_size(self));

    PT_ListTempCopy tmp = pt_list_temp_borrow_or_copy(self, val, self->elem_size);

    if (self->size == self->capacity) {
        int n_capacity = pt_list_new_size(self, self->size + 1);
        pt_list_reserve(self, n_capacity);
    }
    memcpy(self->data + self->elem_size * self->size, tmp.data, self->elem_size);
    pt_list_temp_destroy(&tmp);

    self->size += 1;
}

void pt_list_pop_back(PT_List* self) {
    PT_ASSERT(self != NULL && self->size >= 1);
    self->size -= 1;
}

bool pt_list_empty(const PT_List* self) {
    PT_ASSERT(self != NULL);
    return self->size == 0;
}

void pt_list_clear(PT_List* self) {
    PT_ASSERT(self != NULL);
    self->size = 0;
}

void pt_list_shrink_to_fit(PT_List* self) {
    PT_ASSERT(self != NULL);
    if (self->size == self->capacity) return;

    if (self->size == 0) {
        free(self->data);
        self->data = NULL;
        self->capacity = 0;
        return;
    }

    uint8_t* n_data = (uint8_t*)realloc(self->data, self->size * self->elem_size);
    PT_ASSERT(n_data != NULL);
    self->data = n_data;
    self->capacity = self->size;
}

void pt_list_assign(PT_List* self, int n, const void* val) {
    PT_ASSERT(self != NULL && n >= 0 && n <= pt_list_max_size(self));

    if (n == 0) {
        self->size = 0;
        return;
    }
    PT_ASSERT(val != NULL);

    PT_ListTempCopy tmp = pt_list_temp_borrow_or_copy(self, val, self->elem_size);

    if (n > self->capacity) {
        pt_list_reserve(self, n);
    }
    for (int i = 0; i < n; ++i) {
        memmove(self->data + i * self->elem_size, tmp.data, self->elem_size);
    }
    pt_list_temp_destroy(&tmp);
    self->size = n;
}

void pt_list_assign_range(PT_List* self, PT_List* src, int begin, int end) {
    PT_ASSERT(self != NULL && src != NULL && self->elem_size == src->elem_size);
    PT_ASSERT(begin >= 0 && begin <= src->size && end >= 0 && end <= src->size && begin <= end);

    int n_size = end - begin;
    if (n_size == 0) {
        self->size = 0;
        return;
    }
    PT_ASSERT(n_size <= pt_list_max_size(self));
    int mem_size = n_size * self->elem_size;

    PT_ListTempCopy tmp = pt_list_temp_borrow_or_copy(self, src->data + begin * src->elem_size, mem_size);

    if (n_size > self->capacity) {
        pt_list_reserve(self, n_size);
    }
    memmove(self->data, tmp.data, mem_size);
    pt_list_temp_destroy(&tmp);
    self->size = n_size;
}

int pt_list_insert(PT_List* self, int pos, const void* val) {
    PT_ASSERT(self != NULL && val != NULL && pos >= 0 && pos <= self->size);
    PT_ASSERT(self->size < pt_list_max_size(self));

    PT_ListTempCopy tmp = pt_list_temp_borrow_or_copy(self, val, self->elem_size);

    if (self->size == self->capacity) {
        int n_capacity = pt_list_new_size(self, self->size + 1);
        pt_list_reserve(self, n_capacity);
    }

    uint8_t* st = self->data + pos * self->elem_size;
    if (self->size != pos) memmove(st + self->elem_size, st, (self->size - pos) * self->elem_size);
    memcpy(st, tmp.data, self->elem_size);

    self->size += 1;
    pt_list_temp_destroy(&tmp);
    return pos;
}

int pt_list_insert_range(PT_List* self, int pos, PT_List* src, int begin, int end) {
    PT_ASSERT(self != NULL && pos >= 0 && pos <= self->size && src != NULL && self->elem_size == src->elem_size);
    PT_ASSERT(begin >= 0 && begin <= src->size && end >= 0 && end <= src->size && begin <= end);
    int count = end - begin;
    if (count == 0) return pos;
    PT_ASSERT(count <= pt_list_max_size(self) - self->size);
    int mem_size = count * self->elem_size;

    PT_ListTempCopy tmp = pt_list_temp_borrow_or_copy(self, src->data + begin * src->elem_size, mem_size);

    if (self->size + count > self->capacity) {
        int n_capacity = pt_list_new_size(self, self->size + count);
        pt_list_reserve(self, n_capacity);
    }

    uint8_t* st = self->data + pos * self->elem_size;
    if (self->size != pos) memmove(st + count * self->elem_size, st, (self->size - pos) * self->elem_size);
    memcpy(st, tmp.data, mem_size);

    self->size += count;
    pt_list_temp_destroy(&tmp);
    return pos;
}

int pt_list_erase(PT_List* self, int pos) {
    PT_ASSERT(self != NULL && pos >= 0 && pos < self->size);
    uint8_t* st = self->data + pos * self->elem_size;
    if (self->size - 1 != pos) memmove(st, st + self->elem_size, (self->size - pos - 1) * self->elem_size);
    self->size -= 1;
    return pos;
}

int pt_list_erase_range(PT_List* self, int begin, int end) {
    PT_ASSERT(self != NULL && begin >= 0 && begin <= self->size && end >= 0 && end <= self->size && begin <= end);
    int count = end - begin;
    if (count == 0) return begin;
    uint8_t* st = self->data + begin * self->elem_size;
    if (self->size != end) memmove(st, st + count * self->elem_size, (self->size - end) * self->elem_size);
    self->size -= count;
    return begin;
}

int pt_list_erase_if(PT_List* self, bool (*pred)(const void*)) {
    PT_ASSERT(self != NULL && pred != NULL);
    int write = 0;
    int removed = 0;

    for (int read = 0; read < self->size; ++read) {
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
