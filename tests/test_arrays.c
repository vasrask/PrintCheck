#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include "test_arrays.h"
#include "printcheck/arrays.h"

static int test_failures;

int test_arrays_failures(void)
{
    return test_failures;
}

static int comp1(void *c1, void *c2)
{
    return (int)(uintptr_t) c1 > (int)(uintptr_t) c2;
} /* comp1 */

static int comp2(void *c1, void *c2)
{
    int diff = (int)(uintptr_t) c1 - (int)(uintptr_t) c2;
    if (diff == 0) return 0;
    if (diff > 0) return 1;
    return -1;
} /* comp2 */

static void print_test_result(char *name, int expr)
{
    printf("%s: %s\n", name, expr ? "Pass" : "Fail");
    if (!expr) {
        test_failures++;
    }
} /* print_test_result */

void test_ptr_array_new()
{
    PtrArray *array = ptr_array_sized_new(0, 10);
    print_test_result("ptr_array_new", array != NULL && array->capacity == 10 && array->zero_terminated == 0);
    ptr_array_free_dum(array);
} /* test_ptr_array_new */

void test_ptr_array_append_val()
{
    int i = 0;
    uintptr_t value = 8;
    PtrArray *array = ptr_array_sized_new(0, 5);
    for (i = 1; i < 6; i++) {
        ptr_array_append_val(array, (void *)(uintptr_t) ((rand() % 100) + 1));
    }
    ptr_array_append_val(array, (void *) value);
    print_test_result("ptr_array_append_val", (int)(uintptr_t) array->data[array->len - 1] == (int) value);
    ptr_array_free_dum(array);
} /* test_ptr_array_append_val */

void test_ptr_array_prepend_val()
{
    int i = 0;
    uintptr_t value = 8;
    PtrArray *array = ptr_array_sized_new(0, 5);
    for (i = 1; i < 6; i++) {
        ptr_array_append_val(array, (void *)(uintptr_t) ((rand() % 100) + 1));
    }
    ptr_array_prepend_val(array, (void *) value);
    print_test_result("ptr_array_prepend_val", (int)(uintptr_t) array->data[0] == (int) value);
    ptr_array_free_dum(array);
} /* test_ptr_array_prepend_val */

void test_ptr_array_insert_val()
{
    int i = 0;
    uintptr_t value = 8;
    PtrArray *array = ptr_array_sized_new(0, 5);
    for (i = 1; i < 6; i++) {
        ptr_array_append_val(array, (void *)(uintptr_t) ((rand() % 100) + 1));
    }
    ptr_array_insert_val(array, 2, (void *) value);
    print_test_result("ptr_array_insert_val", (int)(uintptr_t) array->data[2] == (int) value);
    ptr_array_free_dum(array);
} /* test_ptr_array_insert_val */

void test_ptr_array_remove_index()
{
    int i = 0;
    PtrArray *array = ptr_array_sized_new(0, 5);
    for (i = 1; i < 6; i++) {
        ptr_array_append_val(array, (void *)(uintptr_t) i);
    }
    ptr_array_remove_index(array, 2);
    print_test_result("ptr_array_remove_index", (int)(uintptr_t) array->data[2] == 4);

    ptr_array_free_dum(array);

} /* test_ptr_array_remove_index */

void test_ptr_array_remove_index_fast()
{
    int i = 0;
    PtrArray *array = ptr_array_sized_new(0, 5);
    for (i = 1; i < 6; i++) {
        ptr_array_append_val(array, (void *)(uintptr_t) i);
    }
    ptr_array_remove_index_fast(array, 2);
    print_test_result("ptr_array_remove_index_fast", (int)(uintptr_t) array->data[2] == 5);

    ptr_array_free_dum(array);
} /* test_ptr_array_remove_index_fast */

void test_ptr_array_remove_index_with_sub()
{
    int i = 0;
    PtrArray *array = ptr_array_sized_new(0, 5);
    for (i = 1; i < 6; i++) {
        ptr_array_append_val(array, (void *)(uintptr_t) i);
    }

    ptr_array_remove_index_with_sub(array, 2, NULL);
    print_test_result("ptr_array_remove_index_with_sub", (int)(uintptr_t) array->data[2] == 4);

    ptr_array_free_dum(array);
} /* test_ptr_array_remove_index_with_sub */

void test_ptr_array_replace_val()
{
    int i = 0;
    PtrArray *array = ptr_array_sized_new(0, 5);
    for (i = 1; i < 6; i++) {
        ptr_array_append_val(array, (void *)(uintptr_t) i);
    }

    ptr_array_replace_val(array, 2, (void*)(uintptr_t) 15);
    print_test_result("ptr_array_replace_val", (int)(uintptr_t) array->data[2] == 15);

    ptr_array_free_dum(array);
} /* test_ptr_array_replace_val */

void test_ptr_array_create_copy()
{
    int i = 0, is_copied = 1;
    PtrArray *array = NULL, *copy = NULL;
    array = ptr_array_sized_new(0, 5);
    for (i = 1; i < 6; i++) {
        ptr_array_append_val(array, (void *)(uintptr_t) i);
    }
    copy = ptr_array_create_copy(array);

    for (i = 0; i < array->len; i++) {
        if (copy->data[i] != array->data[i]) {
            is_copied = 0;
            break;
        }
    }
    if (is_copied == 1) {
        if (copy->len != array->len || copy->capacity != array->capacity || copy->sorted != array->sorted || copy->zero_terminated != array->zero_terminated) {
            is_copied = 0;
        }
    }
    print_test_result("ptr_array_create_copy", is_copied);

    ptr_array_free_dum(array);
    ptr_array_free_dum(copy);
} /* test_ptr_array_create_copy */

void test_ptr_array_sort()
{
    int i = 0, sorted = 1;
    PtrArray *array = ptr_array_sized_new(0, 5);
    srand(time(NULL));
    for (i = 1; i < 6; i++) {
        ptr_array_append_val(array, (void *)(uintptr_t) ((rand() % 100) + 1));
    }
    ptr_array_sort(array);
    for (i = 0; i < array->len - 1; i++) {
        if (array->data[i] > array->data[i + 1]) {
            sorted = 0;
            break;
        }
    }

    print_test_result("ptr_array_sort", sorted);
    ptr_array_free_dum(array);
} /* test_ptr_array_sort */

void test_ptr_array_sort_with_comp()
{
    int i = 0, sorted = 1;
    PtrArray *array = ptr_array_sized_new(0, 5);
    srand(time(NULL));
    for (i = 1; i < 6; i++) {
        ptr_array_append_val(array, (void *)(uintptr_t) ((rand() % 100) + 1));
    }


    ptr_array_sort_with_comp(array, comp1);
    for (i = 0; i < array->len - 1; i++) {
        if (array->data[i] > array->data[i + 1]) {
            sorted = 0;
            break;
        }
    }

    print_test_result("ptr_array_sort_with_comp", sorted);
    ptr_array_free_dum(array);
} /* test_ptr_array_sort_with_comp */

void test_ptr_array_unique()
{
    int i = 0, count = 0;
    int valid = 1;
    int arr[] = {1, 2, 3, 3, 4, 4, 4, 5};
    PtrArray *array = ptr_array_sized_new(0, 10);
    for (i = 0; i < 8; i++) {
        ptr_array_append_val(array, (void *)(uintptr_t) arr[i]);
    }

    count = ptr_array_unique(array);
    for (i = 0; i < count; i++) {
        if ((uintptr_t)array->data[i] != (uintptr_t)(i + 1)) {
            valid = 0;
        }
    }
    print_test_result("ptr_array_unique", count == 5 && valid);
    ptr_array_free_dum(array);
} /* test_ptr_array_unique */

void test_ptr_array_unique_without_sorting()
{
    int i = 0, count = 0;
    int expected[] = {3, 1, 4, 2};
    int valid = 1;
    int arr[] = {3, 1, 1, 4, 2, 1, 1, 2};
    PtrArray *array = ptr_array_sized_new(0, 10);
    for (i = 0; i < 8; i++) {
        ptr_array_append_val(array, (void *)(uintptr_t) arr[i]);
    }

    count = ptr_array_unique_without_sorting(array);
    for (i = 0; i < count; i++) {
        if ((uintptr_t)array->data[i] != (uintptr_t)expected[i]) {
            valid = 0;
        }
    }
    print_test_result("ptr_array_unique_without_sorting", count == 4 && valid);
    ptr_array_free_dum(array);
} /* test_ptr_array_unique_without_sorting */

void test_ptr_array_find_index()
{
    int i = 0, index;
    PtrArray *array = ptr_array_sized_new(0, 5);
    for (i = 1; i < 6; i++) {
        ptr_array_append_val(array, (void *)(uintptr_t) i);
    }
    index = ptr_array_find_index(array, (void *)(uintptr_t) 5);
    print_test_result("ptr_array_find_index", index == 4);

    ptr_array_free_dum(array);
} /* test_ptr_array_find_index */

void test_ptr_array_find_index_with_comp()
{
    int i = 0, index;
    PtrArray *array = ptr_array_sized_new(0, 5);
    for (i = 1; i < 6; i++) {
        ptr_array_append_val(array, (void *)(uintptr_t) i);
    }
    index = ptr_array_find_index_with_comp(array, (void *)(uintptr_t) 5, comp2);
    print_test_result("ptr_array_find_index_with_comp", index == 4);

    ptr_array_free_dum(array);
} /* test_ptr_array_find_index_with_comp */

void test_ptr_array_find_index_seqs()
{
    int i = 0, index;
    PtrArray *array = ptr_array_sized_new(0, 5);
    for (i = 1; i < 6; i++) {
        ptr_array_append_val(array, (void *)(uintptr_t) i);
    }
    index = ptr_array_find_index_seqs(array, (void *)(uintptr_t) 5);
    print_test_result("ptr_array_find_index_seqs", index == 4);

    ptr_array_free_dum(array);
} /* test_ptr_array_find_index_seqs */

void test_ptr_array_swap()
{
    int i = 0;
    PtrArray *array = ptr_array_sized_new(0, 5);
    for (i = 1; i < 6; i++) {
        ptr_array_append_val(array, (void *)(uintptr_t) i);
    }
    ptr_array_swap(array, 1, 3);
    print_test_result("ptr_array_swap", (int)(uintptr_t)array->data[1] == 4 && (int)(uintptr_t)array->data[3] == 2);

    ptr_array_free_dum(array);
} /* test_ptr_array_swap */

void test_ptr_array_set_unsorted()
{
    int i = 0;
    PtrArray *array = ptr_array_sized_new(0, 5);
    for (i = 1; i < 6; i++) {
        ptr_array_append_val(array, (void *)(uintptr_t) i);
    }
    ptr_array_set_sorted(array);
    ptr_array_set_unsorted(array);
    print_test_result("ptr_array_set_unsorted", array->sorted == 0);

    ptr_array_free_dum(array);
} /* test_ptr_array_set_unsorted */

void test_ptr_array_set_sorted()
{
    int i = 0;
    PtrArray *array = ptr_array_sized_new(0, 5);
    for (i = 1; i < 6; i++) {
        ptr_array_append_val(array, (void *)(uintptr_t) i);
    }
    ptr_array_set_sorted(array);
    print_test_result("ptr_array_set_sorted", array->sorted == 1);

    ptr_array_free_dum(array);
} /* test_ptr_array_set_sorted */

void test_ptr_array_is_sorted()
{
    int i = 0, is_sorted = 0;
    PtrArray *array = ptr_array_sized_new(0, 5);
    for (i = 1; i < 6; i++) {
        ptr_array_append_val(array, (void *)(uintptr_t) i);
    }
    ptr_array_set_sorted(array);
    is_sorted = ptr_array_is_sorted(array);
    print_test_result("ptr_array_is_sorted", is_sorted == 1);

    ptr_array_free_dum(array);
} /* test_ptr_array_is_sorted */

void test_ptr_array_zero_terminated_growth()
{
    int i, valid = 1;
    PtrArray *array = ptr_array_sized_new(1, 0);
    if (!array) {
        print_test_result("ptr_array_zero_terminated_growth", 0);
        return;
    }
    for (i = 0; i < 32; i++) {
        if (!ptr_array_append_val(array, (void *)(uintptr_t)(i + 1))) {
            valid = 0;
            break;
        }
        if (array->data[array->len] != NULL) {
            valid = 0;
            break;
        }
    }
    print_test_result("ptr_array_zero_terminated_growth", valid);
    ptr_array_free_dum(array);
} /* test_ptr_array_zero_terminated_growth */
