#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "abb.h"

#define MAX(x, y) ((x) > (y) ? (x) : (y))

typedef struct node_ NODE;

struct abb_tree_ {
  NODE* root;
  TipoChave type;
  int insert_cmp;
  int search_cmp;
};

struct node_ {
  void* key;
  LISTA* offsets;
  NODE* left;
  NODE* right;
};

ABB_TREE* abb_create(TipoChave type) {
  ABB_TREE* tree = (ABB_TREE*) malloc(sizeof(ABB_TREE));
  if (tree != NULL) {
    tree->root = NULL;
    tree->type = type;
    tree->insert_cmp = 0;
    tree->search_cmp = 0;
  }
  return tree;
}

static void tree_delete_rec(NODE* del) {
  if (del == NULL) return;

  tree_delete_rec(del->left);
  tree_delete_rec(del->right);
  lista_apagar(&del->offsets);
  free(del);
}

void abb_delete(ABB_TREE** tree) {
  if (tree == NULL || *tree == NULL) return;

  tree_delete_rec((*tree)->root);
  free(*tree);
  *tree = NULL;
}

NODE* node_create(void* key) {
  NODE* res = malloc(sizeof(NODE));
  if (res != NULL) {
    res->key = key;
    res->offsets = lista_criar();
    res->left = NULL;
    res->right = NULL;
  }
  return res;
}

static int compare(void* a, void* b, TipoChave type) {
  return type == CHAVE_NUM ? *((int*) a) - *((int*) b) : strcmp((char*) a, (char*) b);
}

static int tree_insert_rec(NODE* node, void* key, TipoChave type, long offset, ABB_TREE* tree) {
  if (node == NULL) {
    node = node_create(key);
    return lista_inserir(node->offsets, offset, 0);
  }

  int cmp = compare(key, node->key, type);
  tree->insert_cmp++;

  if (cmp < 0) return tree_insert_rec(node->left, key, type, offset, tree);
  else if (cmp > 0) return tree_insert_rec(node->right, key, type, offset, tree);
  else return lista_inserir(node->offsets, offset, 0);
}

int abb_insert(ABB_TREE* tree, void* key, TipoChave type, long offset) {
  if (tree == NULL || tree->type != type || offset < 0) return -1;

  return tree_insert_rec(tree->root, key, type, offset, tree);
}

LISTA* abb_search(ABB_TREE* tree, void* key, TipoChave type) {
  if (tree == NULL || tree->type != type) return NULL;

  NODE* parent = tree->root;
  int cmp;

  while (parent != NULL) {
    cmp = compare(key, parent->key, type);
    tree->search_cmp++;

    if (cmp < 0) parent = parent->left;
    else if (cmp > 0) parent = parent->right;
    else return parent->offsets;
  }

  return NULL;
}

static int node_count_rec(NODE* node) {
  return node != NULL ? node_count_rec(node->left) + node_count_rec(node->right) + 1 : 0;
}

int abb_node_count(ABB_TREE* tree) {
  return tree != NULL ? node_count_rec(tree->root) : -1;
}

static int height_rec(NODE* node) {
  return node != NULL ? MAX(height_rec(node->left), height_rec(node->right)) + 1 : 0;
}

int abb_height(ABB_TREE* tree) {
  return tree != NULL ? height_rec(tree->root) + 1 : -1;
}

int abb_insert_cmp(ABB_TREE* tree) {
  return tree != NULL ? tree->insert_cmp : -1;
}

int abb_search_cmp(ABB_TREE* tree) {
  return tree != NULL ? tree->search_cmp : -1;
}
