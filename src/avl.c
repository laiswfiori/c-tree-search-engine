#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

#include "avl.h"

#define MAX(x, y) ((x) > (y) ? (x) : (y))
#define ABS(x) ((x) < 0 ? (-(x)) : (x))

typedef struct node_ NODE;

struct avl_tree_ {
  NODE* root;
  TipoChave type;
  int insert_cmp;
  int search_cmp;
  int rotations;
};

struct node_ {
  void* key;
  LISTA* offsets;
  int height;
  NODE* left;
  NODE* right;
};

AVL_TREE* avl_create(TipoChave type) {
  AVL_TREE* tree = (AVL_TREE*) malloc(sizeof(AVL_TREE));
  if (tree != NULL) {
    tree->root = NULL;
    tree->type = type;
    tree->insert_cmp = 0;
    tree->search_cmp = 0;
    tree->rotations = 0;
  }
  return tree;
}

static void tree_delete_rec(NODE* del) {
  if (del == NULL) return;

  tree_delete_rec(del->left);
  tree_delete_rec(del->right);
  lista_apagar(&del->offsets);
  free(del->key);
  free(del);
}

void avl_delete(AVL_TREE** tree) {
  if (tree == NULL || *tree == NULL) return;

  tree_delete_rec((*tree)->root);
  free(*tree);
  *tree = NULL;
}

static NODE* avl_node_create(void* key) {
  NODE* res = malloc(sizeof(NODE));
  if (res == NULL) { free(key); return NULL; }
  if (res != NULL) {
    res->key = key;
    res->offsets = lista_criar();
    if (res->offsets == NULL) { free(res->key); free(res); return NULL; }
    res->height = 0;
    res->left = NULL;
    res->right = NULL;
  }
  return res;
}

static int height(NODE* node) {
  return node != NULL ? node->height : -1;
}

static void update_height(NODE* node) {
  node->height = MAX(height(node->left), height(node->right)) + 1;
}

static bool get_flag(uint8_t flags, uint8_t* flag_pos) {
  return flags >> (*flag_pos)++ & true;
}

static void set_flag(bool flag, uint8_t* flags, uint8_t* flag_pos) {
  *flags |= flag << (*flag_pos)++;
}

static char* read_string(FILE* fptr, bool* ok) {
  size_t len = 0, capacity = 32;
  int ch;
  char* res = malloc(capacity);
  if (res == NULL) { *ok = false; return NULL; }

  while ((ch = fgetc(fptr)) != '\0') {
    if (ch == EOF) { free(res); *ok = false; return NULL; }
    if (len + 1 >= capacity) {
      size_t nova = capacity * 2;
      char* temp = realloc(res, nova);
      if (temp == NULL) { free(res); *ok = false; return NULL; }
      res = temp;
      capacity = nova;
    }
    res[len++] = (char)ch;
  }
  res[len] = '\0';
  return res;
}

static NODE* read_index_rec(TipoChave type, FILE* fptr, bool* ok) {
  uint8_t flags, flag_pos = 0;
  void* key = NULL;
  NODE* res = NULL;
  int offset_num;
  long curr_offset;

  if (!*ok || fread(&flags, sizeof(flags), 1, fptr) != 1) {
    *ok = false;
    return NULL;
  }

  if (type == CHAVE_NUM) {
    double* numeric_key = malloc(sizeof(double));
    if (numeric_key == NULL || fread(numeric_key, sizeof(double), 1, fptr) != 1) {
      free(numeric_key);
      *ok = false;
      return NULL;
    }
    key = numeric_key;
  } else {
    key = read_string(fptr, ok);
    if (!*ok) return NULL;
  }

  res = avl_node_create(key);
  if (res == NULL) { *ok = false; return NULL; }

  if (fread(&offset_num, sizeof(offset_num), 1, fptr) != 1 || offset_num < 0) {
    *ok = false;
    tree_delete_rec(res);
    return NULL;
  }

  for (int i = 0; i < offset_num; i++) {
    if (fread(&curr_offset, sizeof(curr_offset), 1, fptr) != 1 ||
        !lista_inserir(res->offsets, curr_offset, 0)) {
      *ok = false;
      tree_delete_rec(res);
      return NULL;
    }
  }

  if (get_flag(flags, &flag_pos)) {
    res->left = read_index_rec(type, fptr, ok);
    if (!*ok) { tree_delete_rec(res); return NULL; }
  }
  if (get_flag(flags, &flag_pos)) {
    res->right = read_index_rec(type, fptr, ok);
    if (!*ok) { tree_delete_rec(res); return NULL; }
  }
  update_height(res);
  return res;
}

AVL_TREE* avl_read_index(const char* filename) {
  FILE* fptr = fopen(filename, "rb");
  if (!fptr) return NULL;

  uint8_t flags, flag_pos = 0;
  bool ok = fread(&flags, sizeof(flags), 1, fptr) == 1;
  if (!ok) { fclose(fptr); return NULL; }

  TipoChave type = (TipoChave)get_flag(flags, &flag_pos);
  if (type != CHAVE_NUM && type != CHAVE_TXT) { fclose(fptr); return NULL; }
  AVL_TREE* res = avl_create(type);
  if (res == NULL) { fclose(fptr); return NULL; }
  if (fread(&res->rotations, sizeof(res->rotations), 1, fptr) != 1) ok = false;
  if (ok && get_flag(flags, &flag_pos)) res->root = read_index_rec(type, fptr, &ok);

  if (!ok || ferror(fptr)) avl_delete(&res);
  fclose(fptr);
  return res;
}

static bool write_index_rec(NODE* node, TipoChave type, FILE* fptr) {
  if (ferror(fptr)) return false;
  if (node == NULL) return true;

  uint8_t flags = 0, flag_pos = 0;
  set_flag(node->left != NULL, &flags, &flag_pos);
  set_flag(node->right != NULL, &flags, &flag_pos);
  fwrite(&flags, sizeof(flags), 1, fptr);

  if (type == CHAVE_NUM) fwrite((double*) node->key, sizeof(double), 1, fptr);
  else fwrite((char*) node->key, sizeof(char), strlen((char*) node->key) + 1, fptr);

  int offset_num = lista_tamanho(node->offsets);
  fwrite(&offset_num, sizeof(offset_num), 1, fptr);

  long* offsets = lista_get_vetor(node->offsets);
  if (offset_num > 0 && offsets == NULL) return false;
  if (offsets != NULL) {
    size_t gravados = fwrite(offsets, sizeof(offsets[0]), (size_t)offset_num, fptr);
    free(offsets);
    if (gravados != (size_t)offset_num) return false;
  }

  return write_index_rec(node->left, type, fptr) && write_index_rec(node->right, type, fptr);
}

bool avl_write_index(AVL_TREE* tree, const char* filename) {
  if (tree == NULL) return false;
  FILE* fptr = fopen(filename, "wb");
  if (!fptr) return NULL;

  uint8_t flags = 0, flag_pos = 0;
  set_flag(tree->type, &flags, &flag_pos);
  set_flag(tree->root != NULL, &flags, &flag_pos);
  fwrite(&flags, sizeof(flags), 1, fptr);

  fwrite(&tree->rotations, sizeof(tree->rotations), 1, fptr);

  bool res = write_index_rec(tree->root, tree->type, fptr);
  fclose(fptr);
  return res;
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
  if (type == CHAVE_NUM) return (*((double*)a) > *((double*)b)) - (*((double*)a) < *((double*)b));
  return strcmp((char*)a, (char*)b);
}

static NODE* rebalance(NODE* node, AVL_TREE* tree) {
  int balance = height(node->left) - height(node->right);

  if (ABS(balance) > 1) {
    NODE** child = balance > 0 ? &node->left : &node->right;

    if ((balance > 0 && height((*child)->right) > height((*child)->left)) ||
        (balance < 0 && height((*child)->left) > height((*child)->right))) {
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
    node = avl_node_create(key);
    if (node == NULL) return NULL;
    if (!lista_inserir(node->offsets, offset, 0)) { lista_apagar(&node->offsets); free(node->key); free(node); return NULL; }
    return node;
  }

  double cmp = compare(key, node->key, type);
  tree->insert_cmp++;

  if (cmp < 0) node->left = tree_insert_rec(node->left, key, type, offset, tree);
  else if (cmp > 0) node->right = tree_insert_rec(node->right, key, type, offset, tree);
  else {
    lista_inserir(node->offsets, offset, 0);
    free(key);
    return node;
  }

  update_height(node);
  return rebalance(node, tree);
}

bool avl_insert(AVL_TREE* tree, void* key, TipoChave type, long offset) {
  if (tree == NULL || key == NULL || tree->type != type || offset < 0) { free(key); return false; }

  return (tree->root = tree_insert_rec(tree->root, key, type, offset, tree)) != NULL;
}

LISTA* avl_search(AVL_TREE* tree, void* key, TipoChave type) {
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

int avl_node_count(AVL_TREE* tree) {
  return tree != NULL ? node_count_rec(tree->root) : -1;
}

int avl_height(AVL_TREE* tree) {
  return tree != NULL ? height(tree->root) : -1;
}

int avl_insert_cmp(AVL_TREE* tree) {
  return tree != NULL ? tree->insert_cmp : -1;
}

int avl_search_cmp(AVL_TREE* tree) {
  return tree != NULL ? tree->search_cmp : -1;
}

int avl_rotations(AVL_TREE* tree) {
  return tree != NULL ? tree->rotations : -1;
}

static void avl_preorder_rec(NODE* node, TipoChave type) {
  if (node == NULL) return;

  if (type == CHAVE_NUM) printf("%lf", *((double*) node->key));
  else printf("%s", (char*) node->key);
  printf("(%d): ", height(node->left) - height(node->right));
  lista_print(node->offsets);

  avl_preorder_rec(node->left, type);
  avl_preorder_rec(node->right, type);
}

void avl_print(AVL_TREE* tree) {
  if (tree == NULL) return;

  printf("tipo: %s, insert_cmp: %d, search_cmp: %d, rotations: %d\n", tree->type == CHAVE_NUM ? "CHAVE_NUM" : "CHAVE_TXT", tree->insert_cmp, tree->search_cmp, tree->rotations);
  avl_preorder_rec(tree->root, tree->type);
}
