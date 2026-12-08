#ifndef ABB_TREE_H
#define ABB_TREE_H

#include <stdbool.h>
#include "lista.h"
#include "item.h"

typedef struct abb_tree_ ABB_TREE;

ABB_TREE* abb_create(TipoChave);
void abb_delete(ABB_TREE**);

ABB_TREE* abb_read_index(const char* filename);
bool abb_write_index(ABB_TREE*, const char* filename);

int abb_insert(ABB_TREE*, void* key, TipoChave, long offset);
LISTA* abb_search(ABB_TREE*, void* key, TipoChave);

int abb_node_count(ABB_TREE*);
int abb_height(ABB_TREE*);
int abb_insert_cmp(ABB_TREE*);
int abb_search_cmp(ABB_TREE*);

void abb_print(ABB_TREE*);

#endif // !ABB_TREE_H
