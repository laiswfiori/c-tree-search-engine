#ifndef LLRB_TREE_H
#define LLRB_TREE_H

#include <stdbool.h>
#include "lista.h"
#include "item.h"

typedef struct llrb_tree_ LLRB_TREE;

LLRB_TREE* llrb_tree_create();
void llrb_tree_delete(LLRB_TREE**);

bool llrb_tree_insert(LLRB_TREE*, void* key, TipoChave, long offset);
LISTA* llrb_tree_search(LLRB_TREE*, int);

int llrb_tree_node_count(LLRB_TREE*);
int llrb_tree_height(LLRB_TREE*);
int llrb_tree_comparisons(LLRB_TREE*);
int llrb_tree_rotations(LLRB_TREE*);
int llrb_tree_recolors(LLRB_TREE*);

#endif // !LLRB_TREE_H
