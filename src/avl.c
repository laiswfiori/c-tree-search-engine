#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "avl.h"

#define MAX(x, y) ((x) > (y) ? (x) : (y))
#define ABS(x) ((x) < 0 ? (-(x)) : (x))

typedef struct node_ NODE;

struct avl_tree_ {
  NODE* root;
  int insert_comparisons;
  int search_comparisons;
  int rotations;
  TipoChave type;
};

struct node_ {
  void* key;
  LISTA* offsets;
  NODE* left;
  NODE* right;
  int height;
};

AVL_TREE* avl_tree_create(TipoChave type) {
  AVL_TREE* tree = (AVL_TREE*) malloc(sizeof(AVL_TREE));
  if (tree != NULL) {
    tree->root = NULL;
    tree->insert_comparisons = 0;
    tree->search_comparisons = 0;
    tree->rotations = 0;
    tree->type = type;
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

void avl_tree_delete(AVL_TREE** tree) {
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
    res->height = 0;
  }
  return res;
}

static int height(NODE* node) {
  return node != NULL ? node->height : -1;
}

static void update_height(NODE* node) {
  node->height = MAX(height(node->left), height(node->right)) + 1;
}

static NODE* rotate_left(NODE* a) {
  NODE* b = a->right;

  a->right = b->left;
  b->left = a;
  update_height(a);
  update_height(b);

  return b;
}

static NODE* rotate_right(NODE* a) {
  NODE* b = a->left;

  a->left = b->right;
  b->right = a;
  update_height(a);
  update_height(b);

  return b;
}

static int compare(void* a, void* b, TipoChave type) {
  return type == CHAVE_NUM ? *((int*) a) - *((int*) b) : strcmp((char*) a, (char*) b);
}

static NODE* rebalance(NODE* node, AVL_TREE* tree) {
  int balance = height(node->left) - height(node->right);

  if (ABS(balance) > 1) {
    NODE** child = balance > 0 ? &node->left : &node->right;

    if (ABS(balance + height((*child)->left) - height((*child)->left)) <= 1) {
      *child = balance > 0 ? rotate_left(*child) : rotate_right(*child);
      tree->rotations++;
    }
    node = balance > 0 ? rotate_right(node) : rotate_left(node);
    tree->rotations++;
  }

  return node;
}

static NODE* tree_insert_rec(NODE* node, void* key, TipoChave type, long offset, AVL_TREE* tree) {
  if (node == NULL) {
    node = node_create(key);
    lista_inserir(node->offsets, offset, 0);
    return node;
  }

  int cmp = compare(key, node->key, type);
  tree->insert_comparisons++;

  if (cmp < 0) node->left = tree_insert_rec(node->left, key, type, offset, tree);
  else if (cmp > 0) node->right = tree_insert_rec(node->right, key, type, offset, tree);
  else {
    lista_inserir(node->offsets, offset, 0);
    return node;
  }

  update_height(node);
  return rebalance(node, tree);
}

//impossivel diferenciar se foi inserido ou colisao, portanto bool ao inves de int
bool avl_tree_insert(AVL_TREE* tree, void* key, TipoChave type, long offset) {
  if (tree == NULL || tree->type != type) return false;

  return (tree->root = tree_insert_rec(tree->root, key, type, offset, tree)) != NULL;
}

LISTA* avl_tree_search(AVL_TREE* tree, void* key, TipoChave type) {
  if (tree == NULL || tree->type != type) return NULL;

  NODE* parent = tree->root;
  int cmp;

  while (parent != NULL) {

    cmp = compare(key, parent->key, type);
    tree->search_comparisons++;

    if (cmp < 0) parent = parent->left;
    else if (cmp > 0) parent = parent->right;
    else return parent->offsets;
  }

  return NULL;
}

static int node_count_rec(NODE* node) {
  return node != NULL ? node_count_rec(node->left) + node_count_rec(node->right) + 1 : 0;
}

int avl_tree_node_count(AVL_TREE* tree) {
  return tree != NULL ? node_count_rec(tree->root) : -1;
}

int avl_tree_height(AVL_TREE* tree) {
  return tree != NULL ? height(tree->root) + 1 : -1;
}

int avl_tree_insert_comparisons(AVL_TREE* tree) {
  return tree != NULL ? tree->insert_comparisons : -1;
}

int avl_tree_search_comparisons(AVL_TREE* tree) {
  return tree != NULL ? tree->search_comparisons : -1;
}
