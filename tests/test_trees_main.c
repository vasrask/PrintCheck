#include "test_trees.h"

int main(void)
{
    test_NewTree();
    test_SetNodeData();
    test_GetNodeData();
    test_ForEveryIdSub();
    test_DelNode();
    test_GetTreeEntries();
    test_GetFirstId();
    test_GetNextId();
    test_tree_stress_insert_delete();
    return test_trees_failures() != 0;
}
