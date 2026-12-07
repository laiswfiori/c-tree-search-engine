#ifndef AVL_TREE_H
#define AVL_TREE_H

#include <stdbool.h>
#include "lista.h"
#include "item.h"

typedef struct avl_tree_ AVL_TREE;

AVL_TREE* avl_create(TipoChave);
void avl_delete(AVL_TREE**);

AVL_TREE* avl_read_index(const char* filename);
bool avl_write_index(AVL_TREE*, const char* filename);

bool avl_insert(AVL_TREE*, void* key, TipoChave, long offset);
LISTA* avl_search(AVL_TREE*, void* key, TipoChave);

int avl_node_count(AVL_TREE*);
int avl_height(AVL_TREE*);
int avl_insert_cmp(AVL_TREE*);
int avl_search_cmp(AVL_TREE*);
int avl_rotations(AVL_TREE*);

void avl_print(AVL_TREE*);

#endif // !AVL_TREE_H
