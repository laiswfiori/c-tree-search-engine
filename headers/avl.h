#ifndef AVL_TREE_H
#define AVL_TREE_H

#include <stdbool.h>
#include "lista.h"
#include "item.h"

typedef struct avl_tree_ AVL_TREE;

AVL_TREE* avl_tree_create(TipoChave);
void avl_tree_delete(AVL_TREE**);

bool avl_tree_insert(AVL_TREE*, void* key, TipoChave, long offset);
LISTA* avl_tree_search(AVL_TREE*, void* key, TipoChave);

int avl_tree_node_count(AVL_TREE*);
int avl_tree_height(AVL_TREE*);
int avl_tree_insert_comparisons(AVL_TREE*);
int avl_tree_search_comparisons(AVL_TREE*);
int avl_tree_rotations(AVL_TREE*);

#endif // !AVL_TREE_H
