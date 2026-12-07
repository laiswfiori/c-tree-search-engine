#ifndef LLRB_TREE_H
#define LLRB_TREE_H

#include <stdbool.h>
#include "lista.h"
#include "item.h"

typedef struct llrb_tree_ LLRB_TREE;

LLRB_TREE* llrb_create(TipoChave);
void llrb_delete(LLRB_TREE**);

LLRB_TREE* llrb_read_index(const char* filename);
bool llrb_write_index(LLRB_TREE*, const char* filename);

bool llrb_insert(LLRB_TREE*, void* key, TipoChave, long offset);
LISTA* llrb_search(LLRB_TREE*, void* key, TipoChave);

int llrb_node_count(LLRB_TREE*);
int llrb_height(LLRB_TREE*);
int llrb_insert_cmp(LLRB_TREE*);
int llrb_search_cmp(LLRB_TREE*);
int llrb_rotations(LLRB_TREE*);
int llrb_recolors(LLRB_TREE*);

void llrb_print(LLRB_TREE*);

#endif // !LLRB_TREE_H
