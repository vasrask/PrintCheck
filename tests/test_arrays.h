#ifndef TEST_ARRAYS_H
#define TEST_ARRAYS_H

void test_ptr_array_new();

void test_ptr_array_append_val();

void test_ptr_array_prepend_val();

void test_ptr_array_insert_val();

void test_ptr_array_remove_index();

void test_ptr_array_remove_index_fast();

void test_ptr_array_remove_index_with_sub();

void test_ptr_array_replace_val();

void test_ptr_array_create_copy();

void test_ptr_array_sort();

void test_ptr_array_sort_with_comp();

void test_ptr_array_unique();

void test_ptr_array_unique_without_sorting();

void test_ptr_array_find_index();

void test_ptr_array_find_index_with_comp();

void test_ptr_array_find_index_seqs();

void test_ptr_array_swap();

void test_ptr_array_set_unsorted();

void test_ptr_array_set_sorted();

void test_ptr_array_is_sorted();

int test_arrays_failures(void);

void test_ptr_array_zero_terminated_growth(void);

#endif /* TEST_ARRAYS_H */
