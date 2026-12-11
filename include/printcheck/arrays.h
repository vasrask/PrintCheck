#ifndef ARRAYS_H
#define ARRAYS_H

typedef struct PtrArray {
    void **data;
    int capacity;
    int len;
    int sorted;
    int zero_terminated;
} PtrArray;

/* Create new array.
 * zero_terminated: Zero terminate the array.
 */
PtrArray *ptr_array_new(int zero_terminated);

/* Create new array.
 * zero_terminated: Zero terminate the array.
 * reserved_size  : Number of items the array can hold when created.
 */
PtrArray *ptr_array_sized_new(int zero_terminated, unsigned int reserved_size);

/* Add data to the end of the array.
 * data : Items to add to the array.
 */
PtrArray *ptr_array_append_val(PtrArray *array, void *data);

/* Add data to the beginning of the array.
 * data : Items to add to the array.
 */
PtrArray *ptr_array_prepend_val(PtrArray *array, void *data);

/* Add data to a specific possition in the array.
 * index: possition in the array.
 * data : Items to add to the array.
 */
PtrArray *ptr_array_insert_val(PtrArray *array, int index, void *data);

/* Remove index from an array.
 * ( order of the array's data is preserved as opposed to ptr_array_remove_index_fast )
 * index: Index to be removed.
 */
PtrArray *ptr_array_remove_index(PtrArray *array, int index);

/* Remove index from an array FAST.
 * ( order of the array's data is NOT preserved as opposed to ptr_array_remove_index )
 * ( the specified index id replaced by the last index of the array. )
 * index: Index to be removed.
 */
PtrArray *ptr_array_remove_index_fast(PtrArray *array, int index);

/* Remove index from an array.
 * ( order of the array's data is preserved as opposed to ptr_array_remove_index_fast )
 * index: Index to be removed.
 * Using custom free function to avoid memory leak of inner data of struct
 */
PtrArray *ptr_array_remove_index_with_sub(PtrArray *array, int index, void (*free_sub)(void *));

/* Free array.
 * Using custom free function to avoid memory leak of inner data of struct
 */
PtrArray *ptr_array_free_with_sub(PtrArray *array, void (*free_sub)(void *));

/* Free array.
 */
PtrArray *ptr_array_free_dum(PtrArray *array);

/* Clear the contents of the array, by calling free_fun for its data.
 * free_fun : Function to call for data.
 */
void ptr_array_clear(PtrArray *array, void (*free_fun)(void *node));

/* Store the value in position i with value data
 * i    : the position of the value that will be replaced
 * data : the new value that will replace the old one
 */
PtrArray *ptr_array_replace_val(PtrArray *array, int i, void *data);

/* Create an exact copy of array.
 */
PtrArray *ptr_array_create_copy(PtrArray *array);

/* Sort an array.
 */
void ptr_array_sort(PtrArray *array);

/* Sort an array with custom compare function.
 */
void ptr_array_sort_with_comp(PtrArray *array, int(*comp)(void *data1, void *data2));

/* Make items in array unique.
 * Array is explicitly SORTED.
 * Returns the number of unique items in the array.
 */
int ptr_array_unique(PtrArray *array);

/* Make items in array unique.
 * Array is NOT sorted.
 * It works like unique of STL. this means that
 *  array   [3, 1, 1, 4, 2, 1, 1, 2]
 *  becomes [3, 1, 4, 2, 1, 2]
 * removing the subsequent same items
 * Returns the number of unique items in the array.
 */
int ptr_array_unique_without_sorting(PtrArray *array);

/* Search the array for data.
 * Array is sorted by ptr_array_sort.
 * Returns the possition data was found, or -1 if not.
 */
int ptr_array_find_index(PtrArray *array, void *data);

/* Search the array for data.
 * Array is sorted with custom compare function.
 * Returns the possition data was found, or -1 if not.
 */
int ptr_array_find_index_with_comp(PtrArray *array, void *data, int(*comp)(void *data1, void *data2));

/* Search the array for data.
 * Array is searched sequentialy. Order of the array is preserved ( as opposed to ptr_array_find_index )
 * Returns the possition data was found, or -1 if not.
 */
int ptr_array_find_index_seqs(PtrArray *array, void *data);

/* Store the value in position j to position i and vice verca
 * i : the position of the first element
 * j : the position of the second element
 */
PtrArray *ptr_array_swap(PtrArray *array, int i, int j);

/* Set the array to be unsorted.
 */
void ptr_array_set_unsorted(PtrArray *array);

/* Set the array to be sorted.
 */
void ptr_array_set_sorted(PtrArray *array);

/* Return :
 * 0 - when is unsorted
 * 1 - when is sorted
 */
int ptr_array_is_sorted(PtrArray *array);

#endif /* ARRAYS_H */
