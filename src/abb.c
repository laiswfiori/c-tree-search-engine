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

static bool get_flag(uint8_t flags, uint8_t* flag_pos) {
  return flags >> (*flag_pos)++ & true;
}

static void set_flag(bool flag, uint8_t* flags, uint8_t* flag_pos) {
  *flags |= flag << (*flag_pos)++;
}

static char* read_string(FILE* fptr) {
  size_t len = 0;
  int ch;
  while ((ch = fgetc(fptr)) != '\0') {
    if (ch == EOF) return NULL;
    len++;
  }
  char* res = malloc(sizeof(char)*(len + 1));

  fseek(fptr, -(len + 1), SEEK_CUR);
  fread(res, sizeof(char), len + 1, fptr);
  
  return res;
}

static NODE* read_index_rec(TipoChave type, FILE* fptr) {
  if (ferror(fptr)) return NULL;

  void* key;
  if (type == CHAVE_NUM) {
    key = (double*) malloc(sizeof(double));
    fread((double*) key, sizeof(double), 1, fptr);
  } else key = read_string(fptr);

  NODE* res = node_create(key);

  int offset_num;
  fread(&offset_num, sizeof(offset_num), 1, fptr);

  long curr_offset;
  for (int i = 0; i < offset_num; i++) {
    fread(&curr_offset, sizeof(curr_offset), 1, fptr);
    lista_inserir(res->offsets, curr_offset, 0);
  }
  
  uint8_t flags, flag_pos = 0;
  fread(&flags, sizeof(flags), 1, fptr);

  if (get_flag(flags, &flag_pos)) res->left = read_index_rec(type, fptr);
  if (get_flag(flags, &flag_pos)) res->right = read_index_rec(type, fptr);

  return res;
}

ABB_TREE* abb_read_index(const char* filename) {
  FILE* fptr = fopen(filename, "rb");
  if (!fptr) return NULL;
 
  uint8_t flags, flag_pos = 0;
  fread(&flags, sizeof(flags), 1, fptr);

  TipoChave type = get_flag(flags, &flag_pos);
  ABB_TREE* res = abb_create(type);
  if (get_flag(flags, &flag_pos)) res->root = read_index_rec(type, fptr);

  if (ferror(fptr)) abb_delete(&res);
  fclose(fptr);
  return res;
}

static bool write_index_rec(NODE* node, TipoChave type, FILE* fptr) {
  if (ferror(fptr)) return false;
  if (node == NULL) return true;

  if (type == CHAVE_NUM) fwrite((double*) node->key, sizeof(double), 1, fptr);
  else fwrite((char*) node->key, sizeof(char), strlen((char*) node->key) + 1, fptr);

  int offset_num = lista_tamanho(node->offsets);
  fwrite(&offset_num, sizeof(offset_num), 1, fptr);

  long* offsets = lista_get_vetor(node->offsets);
  if (offsets != NULL) fwrite(offsets, sizeof(offsets[0]), offset_num, fptr);

  uint8_t flags = 0, flag_pos = 0;
  set_flag(node->left != NULL, &flags, &flag_pos);
  set_flag(node->right != NULL, &flags, &flag_pos);
  fwrite(&flags, sizeof(flags), 1, fptr);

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

static double compare(void* a, void* b, TipoChave type) {
  return type == CHAVE_NUM ? *((double*) a) - *((double*) b) : strcmp((char*) a, (char*) b);
}

static int tree_insert_rec(NODE* node, void* key, TipoChave type, long offset, ABB_TREE* tree) {
  if (node == NULL) {
    node = node_create(key);
    return lista_inserir(node->offsets, offset, 0);
  }

  double cmp = compare(key, node->key, type);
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

void preorder_rec(NODE* node, TipoChave type) {
  if (node == NULL) return;

  if (type == CHAVE_NUM) printf("%lf: ", *((double*) node->key));
  else printf("%s: ", (char*) node->key);
  lista_print(node->offsets);

  preorder_rec(node->left, type);
  preorder_rec(node->right, type);
}

void abb_print(ABB_TREE* tree) {
  if (tree == NULL) return;

  printf("tipo: %s, insert_cmp: %d, search_cmp: %d\n", tree->type == CHAVE_NUM ? "CHAVE_NUM" : "CHAVE_TXT", tree->insert_cmp, tree->search_cmp);
  preorder_rec(tree->root, tree->type);
}
