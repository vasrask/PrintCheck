#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <stdint.h>

#include "printcheck/arrays.h"
#include "printcheck/trees.h"

#define BENCHMARK_ENTRIES 100000

static double elapsed_seconds(clock_t start)
{
    return (double)(clock() - start) / CLOCKS_PER_SEC;
}

static void benchmark_pointer_array(void)
{
    PtrArray *array = ptr_array_sized_new(0, BENCHMARK_ENTRIES);
    clock_t start;
    int i;
    double insert_time;
    double lookup_time;

    if (!array) {
        puts("pointer array: allocation failed");
        return;
    }

    start = clock();
    for (i = 0; i < BENCHMARK_ENTRIES; i++) {
        ptr_array_append_val(array, (void *)(uintptr_t)(i + 1));
    }
    insert_time = elapsed_seconds(start);

    start = clock();
    for (i = 0; i < BENCHMARK_ENTRIES; i++) {
        (void)ptr_array_find_index_seqs(array, (void *)(uintptr_t)(i + 1));
    }
    lookup_time = elapsed_seconds(start);

    printf("Pointer array: append %.3f s, sequential lookup %.3f s\n",
           insert_time, lookup_time);
    ptr_array_free_dum(array);
}

static void benchmark_generic_tree(void)
{
    Tree *tree = NewTree();
    clock_t start;
    int i;
    double insert_time;
    double lookup_time;
    void *value = NULL;

    if (!tree) {
        puts("generic tree: allocation failed");
        return;
    }

    start = clock();
    for (i = 0; i < BENCHMARK_ENTRIES; i++) {
        SetNodeData(tree, i + 1, (void *)(uintptr_t)(i + 1), NULL);
    }
    insert_time = elapsed_seconds(start);

    start = clock();
    for (i = 0; i < BENCHMARK_ENTRIES; i++) {
        (void)GetNodeData(tree, i + 1, &value);
    }
    lookup_time = elapsed_seconds(start);

    printf("Generic tree: insert %.3f s, lookup %.3f s\n",
           insert_time, lookup_time);
    FreeTree(tree, NULL);
}

int main(void)
{
    benchmark_pointer_array();
    benchmark_generic_tree();
    return 0;
}
