#ifndef TREES_H
#define TREES_H

struct tree_node;

typedef struct Tree Tree;

/* Tree is a binary balanced tree that stores int-void pairs. Each int is the key with which the data is searched */
Tree *NewTree(void);

/* Insert an element into the tree. If a value already exists it is returned to old_value. If old_value is NULL it is ignored
 * returns 0 if no previous value exists, 1 if a value already exists */
int SetNodeData(Tree *tree, int key, void *data, void *old_value);

/* Searches the tree for a key k, if found the data is set with the value.
 * Returns 0 if the key exists or 1 if the key does not exist */
int GetNodeData(Tree *tree, int k, void *value);

/* applies a given function func to all tree nodes. Passes as arguments the data of the node and args */
void ForEveryIdSub(Tree *tree, void (*func)(void **value, void *args, int k), void *args);

/* Frees the tree's memeory. Also a given function fun is applied to all void*data */
void FreeTree(Tree *tree, void (*func)(void *ptr));

/* removes the tree node with the key provided and frees its data with the freeFunc */
int DelNode(Tree *tree, int key, void (*freeFunc)(void *ptr));

/* returns the number of elements inside the tree */
int GetTreeEntries(Tree *tree);

/* returns the key and data of the first element in the tree (returns 0 if there is any or 1 otherwise) */
int GetFirstId(Tree *tree, int *node_id, void *data);

/* returns the key and data of the next element in the tree, based on the value of the node_id (returns 0 if there is any or 1 otherwise) */
int GetNextId(Tree *tree, int *node_id, void *data);

#endif /* TREES_H */
