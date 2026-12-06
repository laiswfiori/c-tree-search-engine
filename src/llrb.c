#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "llrb.h"

#define MAX(x, y) ((x) > (y) ? (x) : (y))

enum colors { BLK, RED };

typedef struct node_ NODE;

struct llrb_tree_ {
  NODE* root;
  TipoChave type;
  int insert_cmp;
  int search_cmp;
  int rotations;
  int recolors;
};

struct node_ {
  void* key;
  LISTA* offsets;
  int color;
  NODE *left;
  NODE *right;
};

LLRB_TREE* llrb_create(TipoChave type) {
  LLRB_TREE* tree = (LLRB_TREE*) malloc(sizeof(LLRB_TREE));
  if (tree != NULL) {
    tree->root = NULL;
    tree->type = type;
    tree->insert_cmp = 0;
    tree->search_cmp = 0;
    tree->rotations = 0;
    tree->recolors = 0;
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

void llrb_delete(LLRB_TREE** tree) {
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
    res->color = RED;
    res->left = NULL;
    res->right = NULL;
  }
  return res;
}

static int red(NODE* node) {
  return node != NULL ? node->color : BLK;
}

static NODE* rotate_left(NODE* a) {
  NODE* b = a->right;

  a->right = b->left;
  b->left = a;
  b->color = a->color;
  a->color = RED;
  
  return b;
}

static NODE* rotate_right(NODE* a) {
  NODE* b = a->left;

  a->left = b->right;
  b->right = a;
  b->color = a->color;
  a->color = RED;
  
  return b;
}

static void invert(NODE* node) {
  node->color = !node->color;
  if (node->left != NULL) node->left->color = !node->left->color;
  if (node->right != NULL) node->right->color = !node->right->color;
}

static int compare(void* a, void* b, TipoChave type) {
  return type == CHAVE_NUM ? *((double*) a) - *((double*) b) : strcmp((char*) a, (char*) b);
}

static NODE* rebalance(NODE* node, LLRB_TREE* tree) {
  if (!red(node->left) && red(node->right)) {
    node = rotate_left(node);
    tree->rotations++;
  }
  if (red(node->left) && red(node->left->left)) {
    node = rotate_right(node);
    tree->rotations++;
  }
  if (red(node->left) && red(node->right)) {
    invert(node);
    tree->recolors++;
  }

  return node;
}

static NODE* tree_insert_rec(NODE* node, void* key, TipoChave type, long offset, LLRB_TREE* tree) {
  if (node == NULL) {
    node = node_create(key);
    lista_inserir(node->offsets, offset, 0);
    return node;
  }

  double cmp = compare(key, node->key, type);
  tree->insert_cmp++;

  if (cmp < 0) node->left = tree_insert_rec(node->left, key, type, offset, tree);
  else if (cmp > 0) node->right = tree_insert_rec(node->right, key, type, offset, tree);
  else {
    lista_inserir(node->offsets, offset, 0);
    return node;
  }

  return rebalance(node, tree);
}

bool llrb_insert(LLRB_TREE* tree, void* key, TipoChave type, long offset) {
  if (tree == NULL || tree->type != type || offset < 0) return false;

  tree->root = tree_insert_rec(tree->root, key, type, offset, tree);
  if (tree->root != NULL) tree->root->color = BLK;
  return tree->root != NULL;
}

LISTA* llrb_search(LLRB_TREE* tree, void* key, TipoChave type) {
  if (tree == NULL || tree->type != type) return NULL;

  NODE* parent = tree->root;
  double cmp;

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

int llrb_node_count(LLRB_TREE* tree) {
  return tree != NULL ? node_count_rec(tree->root) : -1;
}

static int height_rec(NODE* node) {
  return node != NULL ? MAX(height_rec(node->left), height_rec(node->right)) + 1 : 0;
}

int llrb_height(LLRB_TREE* tree) {
  return tree != NULL ? height_rec(tree->root) + 1 : -1;
}

int avl_insert_cmp(LLRB_TREE* tree) {
  return tree != NULL ? tree->insert_cmp : -1;
}

int avl_search_cmp(LLRB_TREE* tree) {
  return tree != NULL ? tree->search_cmp : -1;
}

int llrb_rotations(LLRB_TREE* tree) {
  return tree != NULL ? tree->rotations : -1;
}

int llrb_recolors(LLRB_TREE* tree) {
  return tree != NULL ? tree->recolors : -1;
}
