#include "printcheck/trees.h"
#include <stdlib.h>
#include "printcheck/error_codes.h"

struct tree_node {
    int key;
    int height;
    void *data;
    struct tree_node *left_node;
    struct tree_node *right_node;
};

struct Tree {
    struct tree_node *root;
    int tree_entries;
};

Tree *NewTree(void) {
    Tree *tree = (Tree *)malloc(sizeof(*tree));
    if (!tree) {
        return NULL;
    }
    tree->root = NULL;
    tree->tree_entries = 0;
    return tree;
} /* NewTree */


static int height(struct tree_node *node)
{
    return node ? node->height : 0;
} /* height */

static int get_balance(struct tree_node *node)
{
    return node ? height(node->left_node) - height(node->right_node) : 0;
} /* get_balance */

static struct tree_node *rotate_right(struct tree_node *node)
{
    int max;
    struct tree_node *n = node->left_node;
    struct tree_node *m = n->right_node;
    n->right_node = node;
    node->left_node = m;

    max = height(node->left_node) > height(node->right_node) ? height(node->left_node) : height(node->right_node);
    node->height = max + 1;

    max = height(n->left_node) > height(n->right_node) ? height(n->left_node) : height(n->right_node);
    n->height = max + 1;
    return n;
} /* rotate_right */

static struct tree_node *rotate_left(struct tree_node *node) {
    int max;
    struct tree_node *n = node->right_node;
    struct tree_node *m = n->left_node;
    n->left_node = node;
    node->right_node = m;

    max = height(node->left_node) > height(node->right_node) ? height(node->left_node) : height(node->right_node);
    node->height = max + 1;

    max = height(n->left_node) > height(n->right_node) ? height(n->left_node) : height(n->right_node);
    n->height = max + 1;
    return n;
} /* rotate_left */

static struct tree_node *create_tree_node(int key, void *data) {
    struct tree_node *new = (struct tree_node *)malloc(sizeof(struct tree_node));
    if (!new) {
        return NULL;
    }
    new->key = key;
    new->height = 1;
    new->data = data;
    new->left_node = NULL;
    new->right_node = NULL;
    return new;
} /* create_tree_node */

int SetNodeData(Tree *tree, int key, void *data, void *old_value) {
    struct tree_node *new;
    struct tree_node *current, *stack[100];
    struct tree_node *parent = NULL;
    int left = 0, max, balance, left_height, right_height, sp = -1;
    if (!tree) {
        return MEMORY_ALLOCATION_ERROR;
    }
    new = create_tree_node(key, data);
    if (!new) {
        return MEMORY_ALLOCATION_ERROR;
    }

    if (!tree->root) {
        tree->root = new;
        tree->tree_entries++;
        return 0;
    }
    current = tree->root;
    while (current) {
        stack[++sp] = current;
        parent = current;
        if (key < current->key) {
            current = current->left_node;
            left = 1;
        } else if (key > current->key) {
            current = current->right_node;
            left = 0;
        } else {
            if (old_value) {
                *((void **)old_value) = current->data;
            }
            current->data = data;
            free(new);
            return 1;
        }
    }

    tree->tree_entries++;
    if (left) {
        parent->left_node = new;
    } else {
        parent->right_node = new;
    }

    while (sp >= 0) {
        current = stack[sp--];
        left_height = height(current->left_node);
        right_height = height(current->right_node);
        max = left_height > right_height ? left_height : right_height;
        current->height = max + 1;
        balance = get_balance(current);

        if (balance > 1 && key < current->left_node->key) {
               if (sp == -1) tree->root = rotate_right(current);
               else {
                    struct tree_node *parent = stack[sp];
                    if (parent->left_node == current) parent->left_node = rotate_right(current);
                    else parent->right_node = rotate_right(current);
               }
        } else if (balance < -1 && key > current->right_node->key) {
               if (sp == -1) tree->root = rotate_left(current);
                else {
                      struct tree_node *parent = stack[sp];
                      if (parent->left_node == current) parent->left_node = rotate_left(current);
                      else parent->right_node = rotate_left(current);
                }
        } else if (balance > 1 && key > current->left_node->key) {
               current->left_node = rotate_left(current->left_node);
                if (sp == -1) tree->root = rotate_right(current);
                else {
                      struct tree_node *parent = stack[sp];
                      if (parent->left_node == current) parent->left_node = rotate_right(current);
                      else parent->right_node = rotate_right(current);
                }
        } else if (balance < -1 && key < current->right_node->key) {
               current->right_node = rotate_right(current->right_node);
                if (sp == -1) tree->root = rotate_left(current);
                else {
                      struct tree_node *parent = stack[sp];
                      if (parent->left_node == current) parent->left_node = rotate_left(current);
                      else parent->right_node = rotate_left(current);
                }

        }
    }
    return SUCCESS;
} /* SetNodeData */

int GetNodeData(Tree *tree, int k, void *value) {
    struct tree_node *current;
    if (!tree || !tree->root) {
        return 1;
    }
    current = tree->root;
    while (current) {
        if (k < current->key) {
            current = current->left_node;
        } else if (k > current->key) {
            current = current->right_node;
        } else {
            *((void **)value) = current->data;
            return SUCCESS;
        }
    }
    return 1;
} /* GetNodeData */


static void for_each_tree_node(struct tree_node *node, void (*func)(void **value, void *args, int key), void *args)
{
    if (!node) {
        return;
    }
    for_each_tree_node(node->left_node, func, args);
    func(&node->data, args, node->key);
    for_each_tree_node(node->right_node, func, args);
} /* for_each_tree_node */

void ForEveryIdSub(Tree *tree, void (*func)(void **value, void *args, int key), void *args)
{
    if (!tree) {
        return;
    }
    for_each_tree_node(tree->root, func, args);
} /* ForEveryIdSub */


static void free_tree_nodes(struct tree_node *node, void (*func)(void *ptr))
{
    if (!node) {
        return;
    }
    free_tree_nodes(node->left_node, func);
    free_tree_nodes(node->right_node, func);
    if (func) {
        func(node->data);
    }
    free(node);
} /* free_tree_nodes */

void FreeTree(Tree *tree, void (*func)(void *ptr))
{
    if (!tree) {
        return;
    }
    free_tree_nodes(tree->root, func);
    free(tree);
} /* FreeTree */

static struct tree_node *min_value_node(struct tree_node *node)
{
    struct tree_node *current = node;
    while (current->left_node) {
        current = current->left_node;
    }
    return current;
} /* min_value_node */


static struct tree_node *delete_node(struct tree_node *node, int key, void (*freeFunc)(void *ptr), int *deleted)
{
    int left_height, right_height, max, balance;
    if (!node) {
        *deleted = 0;
        return NULL;
    }
    if (key < node->key) {
        node->left_node = delete_node(node->left_node, key, freeFunc, deleted);
    } else if (key > node->key) {
        node->right_node = delete_node(node->right_node, key, freeFunc, deleted);
    } else {
        *deleted = 1;
        if (freeFunc && node->data) freeFunc(node->data);
        if (!node->left_node || !node->right_node) {
            struct tree_node *tmp = node->left_node ? node->left_node : node->right_node;
            if (!tmp) {
                tmp = node;
                node = NULL;
            } else {
                *node = *tmp;
            }
            free(tmp);
        } else {
            struct tree_node *tmp = min_value_node(node->right_node);
            node->key = tmp->key;
            node->data = tmp->data;
            node->right_node = delete_node(node->right_node, tmp->key, NULL, deleted);
        }
    }
    if (!node) {
        return NULL;
    }
    left_height = height(node->left_node);
    right_height = height(node->right_node);
    max = left_height > right_height ? left_height : right_height;
    node->height = max + 1;
    balance = get_balance(node);

    if (balance > 1 && get_balance(node->left_node) >= 0) {
        return rotate_right(node);
    }
    if (balance > 1 && get_balance(node->left_node) < 0) {
        node->left_node = rotate_left(node->left_node);
        return rotate_right(node);
    }
    if (balance < -1 && get_balance(node->right_node) <= 0) {
        return rotate_left(node);
    }
    if (balance < -1 && get_balance(node->right_node) > 0) {
        node->right_node = rotate_right(node->right_node);
        return rotate_left(node);
    }
    return node;
} /* delete_node */


int DelNode(Tree *tree, int key, void (*freeFunc)(void *ptr))
{
    int deleted = 0;
    struct tree_node *new_root;
    if (!tree) {
        return 1;
    }
    new_root = delete_node(tree->root, key, freeFunc, &deleted);
    if (!deleted) {
        return 1;
    }
    tree->tree_entries--;
    tree->root = new_root;
    return SUCCESS;
} /* DelNode */

int GetTreeEntries(Tree *tree)
{
    return tree ? tree->tree_entries : 0;
} /* GetTreeEntries */

int GetFirstId(Tree *tree, int *node_id, void *data)
{
    struct tree_node *current;
    if (!tree || !tree->root) {
        return 1;
    }
    current = tree->root;

    while (current->left_node) {
        current = current->left_node;
    }

    if (node_id) {
        *node_id = current->key;
    }

    if (data) {
        *((void **)data)= current->data;
    }

    return 0;
} /* GetFirstId */

static struct tree_node *get_successor(Tree *tree, struct tree_node *node)
{
    struct tree_node *current, *parent = NULL;
    if (!node) {
        return NULL;
    }
    if (node->right_node) {
        current = node->right_node;
        while (current && current->left_node) {
            current = current->left_node;
        }
        return current;
    }
    current = tree->root;
    while (current) {
        if (node->key < current->key) {
            parent = current;
            current = current->left_node;
        } else if (node->key > current->key) {
            current = current->right_node;
        } else break;
    }
    return parent;
} /* get_successor */

int GetNextId(Tree *tree, int *node_id, void *data)
{
    struct tree_node *current;
    struct tree_node *target = NULL;
    struct tree_node *successor;
    if (!tree || !tree->root || !node_id || !data) {
        return 1;
    }
    current = tree->root;
    while (current) {
        if (*node_id < current->key) {
            current = current->left_node;
        } else if (*node_id > current->key) {
            current = current->right_node;
        } else {
            target = current;
            break;
        }
    }
    if (!target) {
        return 1;
    }
    successor = get_successor(tree, target);
    if (!successor) {
        return 1;
    }
    *node_id = successor->key;
    *((void **)data) = successor->data;
    return SUCCESS;
} /* GetNextId */
