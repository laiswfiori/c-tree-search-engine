#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

#include "abb.h"

#define MAX(x, y) ((x) > (y) ? (x) : (y))

typedef struct node_ NODE;

struct abb_tree_ {
  NODE* root;
  TipoChave type;
  int insert_cmp;
  int search_cmp;
  uint32_t rng;
};

struct node_ {
  void* key;
  LISTA* offsets;
  NODE* left;
  NODE* right;
  uint32_t priority;
};

ABB_TREE* abb_create(TipoChave type) {
  ABB_TREE* tree = (ABB_TREE*) malloc(sizeof(ABB_TREE));
  if (tree != NULL) {
    tree->root = NULL;
    tree->type = type;
    tree->insert_cmp = 0;
    tree->search_cmp = 0;
    tree->rng = UINT32_C(0x9e3779b9);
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

void abb_delete(ABB_TREE** tree) {
  if (tree == NULL || *tree == NULL) return;

  tree_delete_rec((*tree)->root);
  free(*tree);
  *tree = NULL;
}

static NODE* abb_node_create(void* key) {
  NODE* res = malloc(sizeof(NODE));
  if (res == NULL) { free(key); return NULL; }
  if (res != NULL) {
    res->key = key;
    res->offsets = lista_criar();
    if (res->offsets == NULL) { free(res->key); free(res); return NULL; }
    res->left = NULL;
    res->right = NULL;
    res->priority = UINT32_MAX;
  }
  return res;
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

  res = abb_node_create(key);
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
  return res;
}

ABB_TREE* abb_read_index(const char* filename) {
  FILE* fptr = fopen(filename, "rb");
  if (!fptr) return NULL;

  uint8_t flags, flag_pos = 0;
  bool ok = fread(&flags, sizeof(flags), 1, fptr) == 1;
  if (!ok) { fclose(fptr); return NULL; }

  TipoChave type = (TipoChave)get_flag(flags, &flag_pos);
  if (type != CHAVE_NUM && type != CHAVE_TXT) { fclose(fptr); return NULL; }
  ABB_TREE* res = abb_create(type);
  if (res == NULL) { fclose(fptr); return NULL; }
  if (ok && get_flag(flags, &flag_pos)) res->root = read_index_rec(type, fptr, &ok);

  if (!ok || ferror(fptr)) abb_delete(&res);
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

bool abb_write_index(ABB_TREE* tree, const char* filename) {
  if (tree == NULL) return false;
  FILE* fptr = fopen(filename, "wb");
  if (!fptr) return NULL;

  uint8_t flags = 0, flag_pos = 0;
  set_flag(tree->type, &flags, &flag_pos);
  set_flag(tree->root != NULL, &flags, &flag_pos);
  fwrite(&flags, sizeof(flags), 1, fptr);

  bool res = write_index_rec(tree->root, tree->type, fptr);
  fclose(fptr);
  return res;
}

static int compare(void* a, void* b, TipoChave type) {
  if (type == CHAVE_NUM) return (*((double*)a) > *((double*)b)) - (*((double*)a) < *((double*)b));
  return strcmp((char*)a, (char*)b);
}

/* Randomized treap rotations keep the ordinary BST ordering while avoiding
   the linear-height tree produced by sorted input (common in the 60k data). */
static NODE* rotate_right(NODE* root) {
  NODE* pivot = root->left;
  root->left = pivot->right;
  pivot->right = root;
  return pivot;
}

static NODE* rotate_left(NODE* root) {
  NODE* pivot = root->right;
  root->right = pivot->left;
  pivot->left = root;
  return pivot;
}

static uint32_t next_priority(ABB_TREE* tree) {
  uint32_t x = tree->rng;
  x ^= x << 13; x ^= x >> 17; x ^= x << 5;
  tree->rng = x;
  return x;
}

static NODE* tree_insert_rec(NODE* node, void* key, TipoChave type, long offset, ABB_TREE* tree, int *ok) {
  if (node == NULL) {
    node = abb_node_create(key);
    if (node == NULL) { *ok = 0; return NULL; }
    node->priority = next_priority(tree);
    if (!lista_inserir(node->offsets, offset, 0)) { lista_apagar(&node->offsets); free(node->key); free(node); *ok = 0; return NULL; }
    *ok = 1;
    return node;
  }
  int cmp = type == CHAVE_NUM ? ((*((double*)key) > *((double*)node->key)) - (*((double*)key) < *((double*)node->key))) : strcmp((char*)key, (char*)node->key);
  tree->insert_cmp++;
  if (cmp < 0) {
    node->left = tree_insert_rec(node->left, key, type, offset, tree, ok);
    if (*ok && node->left != NULL && node->left->priority < node->priority)
      node = rotate_right(node);
  }
  else if (cmp > 0) {
    node->right = tree_insert_rec(node->right, key, type, offset, tree, ok);
    if (*ok && node->right != NULL && node->right->priority < node->priority)
      node = rotate_left(node);
  }
  else {
    *ok = lista_inserir_inicio(node->offsets, offset);
    free(key);
  } 
  return node;
}

int abb_insert(ABB_TREE* tree, void* key, TipoChave type, long offset) {
  int ok = 0;
  if (tree == NULL || key == NULL || tree->type != type || offset < 0) { free(key); return -1; }
  tree->root = tree_insert_rec(tree->root, key, type, offset, tree, &ok);
  return ok ? 0 : -1;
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
  return node != NULL ? MAX(height_rec(node->left), height_rec(node->right)) + 1 : -1;
}

int abb_height(ABB_TREE* tree) {
  return tree != NULL ? height_rec(tree->root) : -2;
}

int abb_insert_cmp(ABB_TREE* tree) {
  return tree != NULL ? tree->insert_cmp : -1;
}

int abb_search_cmp(ABB_TREE* tree) {
  return tree != NULL ? tree->search_cmp : -1;
}

static void abb_preorder_rec(NODE* node, TipoChave type) {
  if (node == NULL) return;

  if (type == CHAVE_NUM) printf("%lf: ", *((double*) node->key));
  else printf("%s: ", (char*) node->key);
  lista_print(node->offsets);

  abb_preorder_rec(node->left, type);
  abb_preorder_rec(node->right, type);
}

void abb_print(ABB_TREE* tree) {
  if (tree == NULL) return;

  printf("tipo: %s, insert_cmp: %d, search_cmp: %d\n", tree->type == CHAVE_NUM ? "CHAVE_NUM" : "CHAVE_TXT", tree->insert_cmp, tree->search_cmp);
  abb_preorder_rec(tree->root, tree->type);
}
