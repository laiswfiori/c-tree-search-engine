#ifndef ABB_TREE_H
#define ABB_TREE_H

#include <stdbool.h>
#include "lista.h"
#include "item.h"

typedef struct abb_tree_ ABB_TREE;

ABB_TREE* abb_tree_create();
void abb_tree_delete(ABB_TREE**);

bool abb_tree_insert(ABB_TREE*, void* key, TipoChave, long offset);
LISTA* abb_tree_search(ABB_TREE*, void* key);

int abb_tree_node_count(ABB_TREE*);
int abb_tree_height(ABB_TREE*);
int abb_tree_comparisons(ABB_TREE*);

#endif // !ABB_TREE_H
