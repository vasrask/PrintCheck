#include "test_trees.h"
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
#include "printcheck/trees.h"

static int test_failures;
static int freed_items;

static void print_test_result(char *name, int expr)
{
    printf("%s: %s\n", name, expr ? "Pass" : "Fail");
    if (!expr) {
        test_failures++;
    }
} /* print_test_result */

int test_trees_failures(void)
{
    return test_failures;
}

static void free_test_item(void *item)
{
    if (item) {
        freed_items++;
        free(item);
    }
}

void test_NewTree()
{
    Tree *tree = NewTree();
    print_test_result("NewTree", tree != NULL && GetTreeEntries(tree) == 0 && GetTreeEntries(tree) == 0);
    FreeTree(tree, NULL);
} /* test_NewTree */

void test_SetNodeData()
{
    int return_value1, return_value2;
    Tree *tree = NewTree();
    int data1 = 1;
    int data2 = 2;
    int *ptr1 = &data1, *ptr2 = &data2;
    void *old_value = NULL;

    return_value1 = SetNodeData(tree, 1, ptr1, &old_value);
    return_value2 = SetNodeData(tree, 1, ptr2, &old_value);
    print_test_result("SetNodeData",
        return_value1 == 0 &&
        return_value2 == 1 &&
        old_value == ptr1 &&
        GetTreeEntries(tree) == 1);
    FreeTree(tree, NULL);
} /* test_SetNodeData */

void test_GetNodeData()
{
    int return_value1, return_value2;
    Tree *tree = NewTree();
    int data1 = 1, data2 = 2;
    int *ptr1 = &data1, *ptr2 = &data2;
    int *value1 = NULL, *value2 = NULL;
    int *old_value1 = (int *) malloc(sizeof(int));
    int *old_value2 = (int *) malloc(sizeof(int));

    SetNodeData(tree, 1, (void *) ptr1, (void *) old_value1);
    SetNodeData(tree, 2, (void *) ptr2, (void *) old_value2);

    return_value1 = GetNodeData(tree, 1, (void *) &value1);
    return_value2 = GetNodeData(tree, 3, (void *) &value2);
    print_test_result("GetNodeData", (return_value1 == 0) && (value1 == ptr1) && (return_value2 == 1));
    free(old_value1);
    free(old_value2);
    FreeTree(tree, NULL);
} /* test_GetNodeData */
static void add_constant(void **value, void *args, int key) {
    *((int *)(*value)) += *((int *)args);
} /* add_constant */

void test_ForEveryIdSub()
{
    Tree *tree = NewTree();
    int data1 = 1, data2 = 2, constant = 3;
    int *ptr1 = &data1, *ptr2 = &data2;
    int *value1 = NULL, *value2 = NULL;

    SetNodeData(tree, 1, ptr1, NULL);
    SetNodeData(tree, 2, ptr2, NULL);

    ForEveryIdSub(tree, &add_constant, &constant);

    GetNodeData(tree, 1, (void*) &value1);
    GetNodeData(tree, 2, (void*) &value2);
    print_test_result("ForEveryIdSub", (*value1 == 4) && (*value2 == 5));
    FreeTree(tree, NULL);
} /* test_ForEveryIdSub */

void test_DelNode()
{
    Tree *tree = NewTree();
    int data1 = 1, data2 = 2, n, return_value;
    int *ptr1 = &data1, *ptr2 = &data2;
    int *value = NULL;

    SetNodeData(tree, 1, ptr1, NULL);
    SetNodeData(tree, 2, ptr2, NULL);
    n = GetTreeEntries(tree);
    DelNode(tree, 1, NULL);

    return_value = GetNodeData(tree, 1, (void *) &value);
    print_test_result("DelNode", (n == 2) && (return_value == 1) && (GetTreeEntries(tree) == 1));
    FreeTree(tree, NULL);
} /* test_DelNode */

void test_GetTreeEntries()
{
    Tree *tree = NewTree();
    int data1 = 1, data2 = 2, n;
    int *ptr1 = &data1, *ptr2 = &data2;

    n = GetTreeEntries(tree);
    SetNodeData(tree, 1, ptr1, NULL);
    SetNodeData(tree, 2, ptr2, NULL);
    print_test_result("GetTreeEntries", (n == 0) && (GetTreeEntries(tree) == 2));
    FreeTree(tree, NULL);
} /* test_GetTreeEntries */

void test_GetFirstId()
{
    Tree *tree = NewTree();
    int data1 = 1, data2 = 2, node_id, return_value;
    int *ptr1 = &data1, *ptr2 = &data2;
    void *value = NULL;

    SetNodeData(tree, 1, ptr1, NULL);
    SetNodeData(tree, 2, ptr2, NULL);

    return_value = GetFirstId(tree, &node_id, &value);
    print_test_result("GetFirstId",
        (return_value == 0) && (node_id == 1) && (value == ptr1));
    FreeTree(tree, NULL);
} /* test_GetFirstId */

void test_GetNextId()
{
    Tree *tree = NewTree();
    int data1 = 1, data2 = 2, data3 = 3, node_id = 1, return_value1, return_value2, n;
    int *ptr1 = &data1, *ptr2 = &data2, *ptr3 = &data3;
    void *value1 = NULL;
    void *value2 = NULL;

    SetNodeData(tree, 1, ptr1, NULL);
    SetNodeData(tree, 2, ptr2, NULL);
    SetNodeData(tree, 3, ptr3, NULL);
    return_value1 = GetNextId(tree, &node_id, &value1);
    n = node_id;

    return_value2 = GetNextId(tree, &node_id, &value2);

    print_test_result("GetNextId",
        (return_value1 == 0) &&
        (n == 2) &&
        (value1 == ptr2) &&
        (return_value2 == 0) &&
        (node_id == 3) &&
        (value2 == ptr3));
    FreeTree(tree, NULL);
} /* test_GetNextId */

void test_tree_stress_insert_delete(void)
{
    Tree *tree = NewTree();
    int i, key, result, failed = 0;
    void *value = NULL;

    for (i = 1; i <= 1000; i++) {
        int *data = (int *)malloc(sizeof(*data));
        if (!data) {
            failed = 1;
            break;
        }
        *data = i * 2;
        if (SetNodeData(tree, i, data, NULL) != 0) {
            free(data);
            failed = 1;
            break;
        }
    }
    if (!failed && GetTreeEntries(tree) != 1000) {
        failed = 1;
    }
    if (!failed) {
        result = GetFirstId(tree, &key, &value);
        for (i = 1; i <= 1000; i++) {
            if (result != 0 || key != i || !value || *((int *)value) != i * 2) {
                failed = 1;
                break;
            }
            result = GetNextId(tree, &key, &value);
        }
        if (result == 0) {
            failed = 1;
        }
    }
    if (!failed) {
        for (i = 2; i <= 1000; i += 2) {
            if (DelNode(tree, i, free_test_item) != 0) {
                failed = 1;
                break;
            }
        }
    }
    if (GetTreeEntries(tree) != 500 ||
        DelNode(tree, 2001, free_test_item) == 0 ||
        GetTreeEntries(tree) != 500 ||
        freed_items != 500) {
        failed = 1;
    }
    FreeTree(tree, free_test_item);
    if (freed_items != 1000) {
        failed = 1;
    }
    print_test_result("tree_stress_insert_delete", !failed);
} /* test_tree_stress_insert_delete */
