#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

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
  free(del->key);
  free(del);
}

void llrb_delete(LLRB_TREE** tree) {
  if (tree == NULL || *tree == NULL) return;

  tree_delete_rec((*tree)->root);
  free(*tree);
  *tree = NULL;
}

static NODE* llrb_node_create(void* key) {
  NODE* res = malloc(sizeof(NODE));
  if (res == NULL) { free(key); return NULL; }
  if (res != NULL) {
    res->key = key;
    res->offsets = lista_criar();
    if (res->offsets == NULL) { free(res->key); free(res); return NULL; }
    res->color = RED;
    res->left = NULL;
    res->right = NULL;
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

  res = llrb_node_create(key);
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

  res->color = get_flag(flags, &flag_pos);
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

LLRB_TREE* llrb_read_index(const char* filename) {
  FILE* fptr = fopen(filename, "rb");
  if (!fptr) return NULL;

  uint8_t flags, flag_pos = 0;
  bool ok = fread(&flags, sizeof(flags), 1, fptr) == 1;
  if (!ok) { fclose(fptr); return NULL; }

  TipoChave type = (TipoChave)get_flag(flags, &flag_pos);
  if (type != CHAVE_NUM && type != CHAVE_TXT) { fclose(fptr); return NULL; }
  LLRB_TREE* res = llrb_create(type);
  if (res == NULL) { fclose(fptr); return NULL; }
  if (fread(&res->rotations, sizeof(res->rotations), 1, fptr) != 1) ok = false;
  if (ok && fread(&res->recolors, sizeof(res->recolors), 1, fptr) != 1) ok = false;
  if (ok && get_flag(flags, &flag_pos)) res->root = read_index_rec(type, fptr, &ok);

  if (!ok || ferror(fptr)) llrb_delete(&res);
  fclose(fptr);
  return res;
}

static bool write_index_rec(NODE* node, TipoChave type, FILE* fptr) {
  if (ferror(fptr)) return false;
  if (node == NULL) return true;

  uint8_t flags = 0, flag_pos = 0;
  set_flag(node->color, &flags, &flag_pos);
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

bool llrb_write_index(LLRB_TREE* tree, const char* filename) {
  if (tree == NULL) return false;
  FILE* fptr = fopen(filename, "wb");
  if (!fptr) return NULL;

  uint8_t flags = 0, flag_pos = 0;
  set_flag(tree->type, &flags, &flag_pos);
  set_flag(tree->root != NULL, &flags, &flag_pos);
  fwrite(&flags, sizeof(flags), 1, fptr);

  fwrite(&tree->rotations, sizeof(tree->rotations), 1, fptr);
  fwrite(&tree->recolors, sizeof(tree->recolors), 1, fptr);

  bool res = write_index_rec(tree->root, tree->type, fptr);
  fclose(fptr);
  return res;
}

static int red(NODE* node) {
  return node != NULL ? node->color : BLK;
}

static NODE* rotate_left(NODE* a, LLRB_TREE* tree) {
  NODE* b = a->right;

  a->right = b->left;
  b->left = a;
  if (b->color != a->color) tree->recolors++;
  b->color = a->color;
  if (a->color != RED) tree->recolors++;
  a->color = RED;
  
  return b;
}

static NODE* rotate_right(NODE* a, LLRB_TREE* tree) {
  NODE* b = a->left;

  a->left = b->right;
  b->right = a;
  if (b->color != a->color) tree->recolors++;
  b->color = a->color;
  if (a->color != RED) tree->recolors++;
  a->color = RED;
  
  return b;
}

static int invert(NODE* node) {
  int changes = 0;
  if (node != NULL) { node->color = !node->color; changes++; }
  if (node != NULL && node->left != NULL) { node->left->color = !node->left->color; changes++; }
  if (node != NULL && node->right != NULL) { node->right->color = !node->right->color; changes++; }
  return changes;
}

static int compare(void* a, void* b, TipoChave type) {
  if (type == CHAVE_NUM) return (*((double*)a) > *((double*)b)) - (*((double*)a) < *((double*)b));
  return strcmp((char*)a, (char*)b);
}

static NODE* rebalance(NODE* node, LLRB_TREE* tree) {
  if (!red(node->left) && red(node->right)) {
    node = rotate_left(node, tree);
    tree->rotations++;
  }
  if (red(node->left) && red(node->left->left)) {
    node = rotate_right(node, tree);
    tree->rotations++;
  }
  if (red(node->left) && red(node->right)) {
    tree->recolors += invert(node);
  }

  return node;
}

static NODE* tree_insert_rec(NODE* node, void* key, TipoChave type, long offset, LLRB_TREE* tree) {
  if (node == NULL) {
    node = llrb_node_create(key);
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

  return rebalance(node, tree);
}

bool llrb_insert(LLRB_TREE* tree, void* key, TipoChave type, long offset) {
  if (tree == NULL || key == NULL || tree->type != type || offset < 0) { free(key); return false; }

  tree->root = tree_insert_rec(tree->root, key, type, offset, tree);
  if (tree->root != NULL && tree->root->color != BLK) { tree->root->color = BLK; tree->recolors++; }
  return tree->root != NULL;
}

LISTA* llrb_search(LLRB_TREE* tree, void* key, TipoChave type) {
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

int llrb_node_count(LLRB_TREE* tree) {
  return tree != NULL ? node_count_rec(tree->root) : -1;
}

static int height_rec(NODE* node) {
  return node != NULL ? MAX(height_rec(node->left), height_rec(node->right)) + 1 : -1;
}

int llrb_height(LLRB_TREE* tree) {
  return tree != NULL ? height_rec(tree->root) : -2;
}

int llrb_insert_cmp(LLRB_TREE* tree) {
  return tree != NULL ? tree->insert_cmp : -1;
}

int llrb_search_cmp(LLRB_TREE* tree) {
  return tree != NULL ? tree->search_cmp : -1;
}

int llrb_rotations(LLRB_TREE* tree) {
  return tree != NULL ? tree->rotations : -1;
}

int llrb_recolors(LLRB_TREE* tree) {
  return tree != NULL ? tree->recolors : -1;
}

static void llrb_preorder_rec(NODE* node, TipoChave type) {
  if (node == NULL) return;

  if (type == CHAVE_NUM) printf("%lf", *((double*) node->key));
  else printf("%s", (char*) node->key);
  printf("(%c): ", node->color == BLK ? 'B' : 'R');
  lista_print(node->offsets);

  llrb_preorder_rec(node->left, type);
  llrb_preorder_rec(node->right, type);
}

void llrb_print(LLRB_TREE* tree) {
  if (tree == NULL) return;

  printf("tipo: %s, insert_cmp: %d, search_cmp: %d, rotations: %d, recolors: %d\n", tree->type == CHAVE_NUM ? "CHAVE_NUM" : "CHAVE_TXT", tree->insert_cmp, tree->search_cmp, tree->rotations, tree->recolors);
  llrb_preorder_rec(tree->root, tree->type);
}
