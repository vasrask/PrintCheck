#include "test_arrays.h"

int main(void)
{
    test_ptr_array_new();
    test_ptr_array_append_val();
    test_ptr_array_prepend_val();
    test_ptr_array_insert_val();
    test_ptr_array_remove_index();
    test_ptr_array_remove_index_fast();
    test_ptr_array_remove_index_with_sub();
    test_ptr_array_replace_val();
    test_ptr_array_create_copy();
    test_ptr_array_sort();
    test_ptr_array_sort_with_comp();
    test_ptr_array_unique();
    test_ptr_array_unique_without_sorting();
    test_ptr_array_find_index();
    test_ptr_array_find_index_with_comp();
    test_ptr_array_find_index_seqs();
    test_ptr_array_swap();
    test_ptr_array_set_unsorted();
    test_ptr_array_set_sorted();
    test_ptr_array_is_sorted();
    test_ptr_array_zero_terminated_growth();
    return test_arrays_failures() != 0;
}
