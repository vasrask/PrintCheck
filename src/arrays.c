#include "printcheck/arrays.h"
#include <limits.h>
#include <stdint.h>
#include <stdlib.h>
#include <assert.h>

#define CAPACITY 10

static int ptr_resize_array(PtrArray *array)
{
    if(array->len >= array->capacity) {
        int capacity;
        size_t slots;
        void **new_data;
        if (array->capacity > INT_MAX / 2) {
            return 0;
        }
        capacity = array->capacity > 0 ? 2 * array->capacity : 1;
        if (capacity > INT_MAX / (int)sizeof(void *) - 1) {
            return 0;
        }
        slots = (size_t)capacity + (array->zero_terminated != 0);
        new_data = (void **)realloc(array->data, slots * sizeof(void *));
        if (!new_data) {
            return 0;
        }
        array->data = new_data;
        array->capacity = capacity;
    }
    return 1;
} /* ptr_resize_array */

PtrArray *ptr_array_new(int zero_terminated)
{
    return ptr_array_sized_new(zero_terminated, CAPACITY);
} /* ptr_array_new */

PtrArray *ptr_array_sized_new(int zero_terminated, unsigned int reserved_size)
{
    PtrArray *array;
    size_t slots;
    if (reserved_size > (unsigned int)(INT_MAX / (int)sizeof(void *) - 1)) {
        return NULL;
    }
    array = (PtrArray *) calloc(1, sizeof(PtrArray));
    if (!array){
        return NULL;
    }
    array->capacity = reserved_size;
    array->zero_terminated = zero_terminated;

    slots = (size_t)array->capacity + (zero_terminated != 0);
    if (slots == 0) {
        slots = 1;
    }
    array->data = (void **)calloc(slots, sizeof(void *));
    if (!array->data) {
        free(array);
        return NULL;
    }
    if (zero_terminated){
        array->data[0] = NULL;
    }
    return array;
} /* ptr_array_sized_new */

PtrArray *ptr_array_append_val(PtrArray *array, void *data)
{
    if (!array || !ptr_resize_array(array)) {
        return NULL;
    }
    array->data[array->len++] = data;
    if (array->zero_terminated == 1){
        array->data[array->len] = NULL;
    }
    array->sorted = 0;
    return array;
} /* ptr_array_append_val */

PtrArray *ptr_array_prepend_val(PtrArray *array, void *data)
{
    int i = 0;
    if (!array || !ptr_resize_array(array)) {
        return NULL;
    }
    array->len++;
    for (i = array->len; i > 0; i--) {
        array->data[i] = array->data[i - 1];
    }
    array->data[0] = data;
    if (array->zero_terminated == 1){
        array->data[array->len] = NULL;
    }
    array->sorted = 0;
    return array;

} /* ptr_array_prepend_val */

PtrArray *ptr_array_insert_val(PtrArray *array, int index, void *data)
{
    int i = 0;
    if (!array || index < 0 || index > array->len || !ptr_resize_array(array)) {
        return NULL;
    }
    array->len++;
    for (i = array->len; i > index; i--) {
        array->data[i] = array->data[i - 1];
    }
    array->data[index] = data;
    if (array->zero_terminated == 1){
        array->data[array->len] = NULL;
    }
    array->sorted = 0;
    return array;

} /* ptr_array_insert_val */

PtrArray *ptr_array_remove_index(PtrArray *array, int index)
{
    int i = 0;
    assert(index >= 0 && index < array->len);
    for (i = index; i < array->len - 1; i++) {
        array->data[i] = array->data[i + 1];
    }

    array->len--;
    if (array->zero_terminated == 1){
        array->data[array->len] = NULL;
    }
    return array;

} /* ptr_array_remove_index */

PtrArray *ptr_array_remove_index_fast(PtrArray *array, int index)
{
    assert(index >= 0 && index < array->len);
    array->data[index] = array->data[--array->len];
    if (array->zero_terminated == 1){
        array->data[array->len] = NULL;
    }
    array->sorted = 0;
    return array;
} /* ptr_array_remove_index_fast */

PtrArray *ptr_array_remove_index_with_sub(PtrArray *array, int index, void (*free_sub)(void *))
{
    assert(index >= 0 && index < array->len);
    if (free_sub && array->data[index]) {
        free_sub(array->data[index]);
    }
    return ptr_array_remove_index(array, index);
} /* ptr_array_remove_index_with_sub */

PtrArray *ptr_array_free_with_sub(PtrArray *array, void (*free_sub)(void *))
{
    int i = 0;
    if (!array) {
        return NULL;
    }
    for (i = 0; i < array-> len; i++){
        if (array->data[i] && free_sub) {
            free_sub(array->data[i]);
        }
    }
    free(array->data);
    free(array);
    return NULL;
} /* ptr_array_free_with_sub */

PtrArray *ptr_array_free_dum(PtrArray *array)
{
    if (!array) {
        return NULL;
    }
    free(array->data);
    free(array);
    return NULL;
} /* ptr_array_free_dum */

void ptr_array_clear(PtrArray *array, void (*free_fun)(void *node))
{
    int i = 0;
    if (!array) {
        return;
    }
    for (i = 0; i < array->len; i++) {
        if (array->data[i] && free_fun) {
            free_fun(array->data[i]);
        }
    }
    array->len = 0;
    if (array->zero_terminated) {
        array->data[0] = NULL;
    }
    array->sorted = 0;
} /* ptr_array_clear */

PtrArray *ptr_array_replace_val(PtrArray *array, int i, void *data)
{
    if (!array) {
        return NULL;
    }
    assert(i >= 0 && i < array->len);
    array->data[i] = data;
    array->sorted = 0;
    return array;
} /* ptr_array_replace_val */

PtrArray *ptr_array_create_copy(PtrArray *array)
{
    int i = 0;
    PtrArray *copied_array = (PtrArray *) malloc(sizeof(PtrArray));
    if (!array) {
        if (copied_array) {
            free(copied_array);
        }
        return NULL;
    }
    if (!copied_array) {
        return NULL;
    }

    copied_array->capacity = array->capacity;
    copied_array->len = array->len;
    copied_array->sorted = array->sorted;
    copied_array->zero_terminated = array->zero_terminated;

    copied_array->data = (void **) calloc(copied_array->capacity, sizeof(void *));
    if (!copied_array->data) {
        free(copied_array);
        return NULL;
    }

    for (i = 0; i < array->len; i++) {
        copied_array->data[i] = array->data[i];
    }
    if (array->zero_terminated) {
        copied_array->data[copied_array->len] = NULL;
    }
    return copied_array;
} /* ptr_array_create_copy */

void ptr_array_sort(PtrArray *array)
{
    if (!array->sorted) {
        int j = 0;
        while (j < array->len - 1){
            int i = 0, swapped = 0;
            while(i < array->len - j - 1){
                if ((uintptr_t)array->data[i] > (uintptr_t)array->data[i + 1]) {
                    array = ptr_array_swap(array, i, i + 1);
                    swapped = 1;
                }
                i++;
            }
            if (!swapped) {
                break;
            }
            j++;
        }
    }
    array->sorted = 1;
} /* ptr_array_sort */

void ptr_array_sort_with_comp(PtrArray *array, int(*comp)(void *data1, void *data2))
{
    if (!array->sorted) {
        int j = 0;
        while (j < array->len - 1){
            int i = 0, swapped = 0;
            while(i < array->len - j - 1){
                if (comp(array->data[i], array->data[i + 1]) == 1) {
                    array = ptr_array_swap(array, i, i + 1);
                    swapped = 1;
                }
                i++;
            }
            if (!swapped) {
                break;
            }
            j++;
        }
    }
    array->sorted = 1;
} /* ptr_array_sort_with_comp */

int ptr_array_unique(PtrArray *array)
{
    int i = 0;
    int len_unique = 0;
    if (!array) {
        return 0;
    }
    if (!array->sorted) {
        ptr_array_sort(array);
    }
    for (i = 0; i < array->len; i++) {
        if (len_unique == 0 || array->data[i] != array->data[len_unique - 1]) {
            array->data[len_unique++] = array->data[i];
        }
    }
    array->len = len_unique;
    if (array->zero_terminated) {
        array->data[array->len] = NULL;
    }

    return array->len;
} /* ptr_array_unique */

int ptr_array_unique_without_sorting(PtrArray *array)
{
    int i = 0;
    int len_unique = 0;
    if (!array) {
        return 0;
    }
    for (i = 0; i < array->len; i++) {
        int is_duplicate = 0;
        int j;
        void *value = array->data[i];
        for (j = 0; j < len_unique; j++) {
            if (value == array->data[j]) {
                is_duplicate = 1;
                break;
            }
        }

        if (!is_duplicate) {
            array->data[len_unique++] = value;
        }
    }
    array->len = len_unique;
    array->sorted = 0;
    if (array->zero_terminated) {
        array->data[array->len] = NULL;
    }

    return array->len;
} /* ptr_array_unique_without_sorting */

int ptr_array_find_index(PtrArray *array, void *data)
{
    int low = 0;
    int high = array->len - 1;
    if (!array->sorted) {
        ptr_array_sort(array);
    }
    while (low <= high) {
        int mid = low + (high - low) / 2;
        if (array->data[mid] == data) {
            return mid;
        } else if ((uintptr_t)array->data[mid] < (uintptr_t)data) {
            low = mid + 1;
        } else {
            high = mid - 1;
        }
    }
    return -1;
} /* ptr_array_find_index */

int ptr_array_find_index_with_comp(PtrArray *array, void *data, int (*comp)(void *data1, void *data2))
{
    int low = 0;
    int high = array->len - 1;
    if (!array->sorted) {
        ptr_array_sort_with_comp(array, comp);
    }
    while (low <= high) {
        int mid = low + (high - low) / 2;
        int cmp = comp(array->data[mid], data);
        if (cmp == 0) {
            return mid;
        } else if (cmp == -1) {
            low = mid + 1;
        } else {
            high = mid - 1;
        }
    }
    return -1;
} /* ptr_array_find_index_with_comp */

int ptr_array_find_index_seqs(PtrArray *array, void *data)
{
    int i = 0;
    for (i = 0; i < array->len; i++) {
        if (array->data[i] == data) {
            return i;
        }
    }
    return -1;
} /* ptr_array_find_index_seqs */

PtrArray *ptr_array_swap(PtrArray *array, int i, int j)
{
    void *temp;
    temp = array->data[i];
    array->data[i] = array->data[j];
    array->data[j] = temp;

    return array;

} /* ptr_array_swap */

void ptr_array_set_unsorted(PtrArray *array)
{
    array->sorted = 0;
} /* ptr_array_set_unsorted */

void ptr_array_set_sorted(PtrArray *array)
{
    array->sorted = 1;
} /* ptr_array_set_sorted */

int ptr_array_is_sorted(PtrArray *array)
{
    return array->sorted;
} /* ptr_array_is_sorted */

