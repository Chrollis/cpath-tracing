#include "pt_list.h"
#include <stdio.h>

#define CHECK(condition)                                                       \
    do {                                                                       \
        if (!(condition)) {                                                    \
            fprintf(stderr, "check failed at %s:%d: %s\n", __FILE__, __LINE__, \
                #condition);                                                   \
            return 1;                                                          \
        }                                                                      \
    } while (0)

static int value_at(PT_List* list, size_t index) {
    return *(int*)pt_list_get(list, index);
}

static bool is_even(const void* value) {
    return (*(const int*)value % 2) == 0;
}

static int check_values(PT_List* list, const int* expected, size_t count) {
    bool equal = list->size == count;
    for (size_t i = 0; equal && i < count; ++i) {
        equal = value_at(list, i) == expected[i];
    }
    if (!equal) {
        fprintf(stderr, "expected:");
        for (size_t i = 0; i < count; ++i) fprintf(stderr, " %d", expected[i]);
        fprintf(stderr, "\nactual:  ");
        for (size_t i = 0; i < list->size; ++i) {
            fprintf(stderr, " %d", value_at(list, i));
        }
        fprintf(stderr, "\n");
    }
    return equal;
}

int main(void) {
    {
        int probe_values[] = {20, 30, 40};
        PT_List probe = pt_list_create(3, probe_values, sizeof(int));
        const int expected[] = {20, 20, 20};
        CHECK(check_values(&probe, expected, 3));
        pt_list_destroy(&probe);
    }

    int initial = 5;
    PT_List list = pt_list_create(0, NULL, sizeof(int));
    pt_list_resize(&list, 3, &initial);
    pt_list_push_back(&list, pt_list_get(&list, 0));
    {
        const int expected[] = {5, 5, 5, 5};
        CHECK(check_values(&list, expected, 4));
    }

    int replacement = 7;
    pt_list_assign(&list, 5, &replacement);
    {
        const int expected[] = {7, 7, 7, 7, 7};
        CHECK(check_values(&list, expected, 5));
    }

    int seed = 10;
    PT_List self_insert = pt_list_create(2, &seed, sizeof(int));
    pt_list_insert(&self_insert, 0, pt_list_get(&self_insert, 0));
    {
        const int expected[] = {10, 10, 10};
        CHECK(check_values(&self_insert, expected, 3));
    }

    int nine = 9;
    pt_list_insert(&self_insert, 1, &nine);
    int source_values[] = {20, 30, 40};
    PT_List source = pt_list_create(3, source_values, sizeof(int));
    *(int*)pt_list_get(&source, 1) = 30;
    *(int*)pt_list_get(&source, 2) = 40;
    CHECK(check_values(&source, source_values, 3));
    pt_list_insert_range(&self_insert, 2, &source, 0, 3);
    {
        const int expected[] = {10, 9, 20, 30, 40, 10, 10};
        CHECK(check_values(&self_insert, expected, 7));
    }
    pt_list_insert_range(&self_insert, 1, &self_insert, 3, 6);
    {
        const int expected[] = {10, 30, 40, 10, 9, 20, 30, 40, 10, 10};
        CHECK(check_values(&self_insert, expected, 10));
    }

    pt_list_assign_range(&source, &self_insert, 1, 4);
    {
        const int expected[] = {30, 40, 10};
        CHECK(check_values(&source, expected, 3));
    }
    pt_list_assign_range(&source, &source, 1, 3);
    {
        const int expected[] = {40, 10};
        CHECK(check_values(&source, expected, 2));
    }

    CHECK(pt_list_erase(&source, 0) == 0);
    CHECK(source.size == 1 && value_at(&source, 0) == 10);
    CHECK(pt_list_erase_range(&source, 0, 1) == 0);
    CHECK(source.size == 0);

    int odd = 1;
    pt_list_resize(&source, 6, &odd);
    for (size_t i = 0; i < source.size; ++i) {
        *(int*)pt_list_get(&source, i) = (int)i + 1;
    }
    CHECK(pt_list_erase_if(&source, is_even) == 3);
    {
        const int expected[] = {1, 3, 5};
        CHECK(check_values(&source, expected, 3));
    }

    PT_List copy = pt_list_copy(&source);
    {
        const int expected[] = {1, 3, 5};
        CHECK(check_values(&copy, expected, 3));
    }
    PT_List moved = pt_list_move(&copy);
    CHECK(copy.data == NULL && copy.size == 0 && copy.capacity == 0);
    {
        const int expected[] = {1, 3, 5};
        CHECK(check_values(&moved, expected, 3));
    }

    pt_list_clear(&list);
    pt_list_shrink_to_fit(&list);
    CHECK(list.data == NULL && list.size == 0 && list.capacity == 0);

    pt_list_destroy(&list);
    pt_list_destroy(&self_insert);
    pt_list_destroy(&source);
    pt_list_destroy(&moved);
    return 0;
}
