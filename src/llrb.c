#include <stdio.h>
#include <stdlib.h>

#include "llrb.h"

enum colors { BLK, RED };

typedef struct node_ NODE;

struct node_ {
  int key;
  int color;
  NODE *left;
  NODE *right;
};

struct llrb_tree_ {
  NODE* root;
};

LLRB_TREE* llrb_tree_create() {
  LLRB_TREE* tree = (LLRB_TREE*) malloc(sizeof(LLRB_TREE));
  if (tree != NULL) tree->root = NULL;
  return tree;
}

static void tree_delete_rec(NODE* del) {
  if (del == NULL) return;

  tree_delete_rec(del->left);
  tree_delete_rec(del->right);
  free(del);
}

void llrb_tree_delete(LLRB_TREE** tree) {
  if (tree == NULL || *tree == NULL) return;

  tree_delete_rec((*tree)->root);
  free(*tree);
  *tree = NULL;
}

NODE* node_create(int val) {
  NODE* res = malloc(sizeof(NODE));
  if (res != NULL) {
    res->key = val;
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

static NODE* tree_insert_rec(NODE* node, int val) {
  if (node == NULL) return node_create(val);

  if (val < node->key) node->left = tree_insert_rec(node->left, val);
  else if (val > node->key) node->right = tree_insert_rec(node->right, val);

  if (!red(node->left) && red(node->right)) node = rotate_left(node);
  if (red(node->left) && red(node->left->left)) node = rotate_right(node);
  if (red(node->left) && red(node->right)) invert(node);

  return node;
}

//impossivel diferenciar se foi inserido ou colisao, portanto bool ao inves de int
bool llrb_tree_insert(LLRB_TREE* tree, int val) {
  if (tree == NULL) return false;

  tree->root = tree_insert_rec(tree->root, val);
  if (tree->root != NULL) tree->root->color = BLK;
  return tree->root != NULL;
}

int llrb_tree_search(LLRB_TREE* tree, int val) {
  if (tree == NULL) return -1;

  NODE* parent = tree->root;

  printf("Caminho: ");
  while (parent != NULL) {
    printf("%d(%c) -> ", parent->key, parent->color ? 'R' : 'B');
    if (val == parent->key) {
      printf("Encontrado!\n");
      return true;
    }

    if (val < parent->key) parent = parent->left;
    else parent = parent->right;
  }
  printf("Fugiu!\n");
  return false;
}

void tree_preorder_rec(NODE* node) {
  if (node == NULL) return;

  printf(" %d(%c)", node->key, node->color ? 'R' : 'B');
  tree_preorder_rec(node->left);
  tree_preorder_rec(node->right);
}

void llrb_tree_preorder(LLRB_TREE* tree) {
  printf("Log Pre-ordem:");
  tree_preorder_rec(tree->root);
  printf("\n");
}
