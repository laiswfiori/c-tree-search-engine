#include <stdio.h>
#include <stdlib.h>

#include "lista.h"

typedef struct no_ NO;

struct no_ {
  long offset;
  NO *prox;
};

struct lista_ {
  NO *cabeca;
  int tamanho;
};

LISTA* lista_criar() {
  LISTA *lista = (LISTA*) malloc(sizeof(LISTA));
  if (lista == NULL) return NULL;
  NO *cabeca = (NO*) malloc(sizeof(NO));
  if (cabeca == NULL) { free(lista); return NULL; }

  cabeca->offset = -1;
  cabeca->prox = NULL;

  lista->cabeca = cabeca;
  lista->tamanho = 0;

  return lista;
}

void lista_apagar(LISTA **lista) {
  if (lista == NULL || *lista == NULL) return;

  NO *del = NULL, *prox = (*lista)->cabeca;

  while (prox != NULL) {
    del = prox;
    prox = prox->prox;
    free(del);
  }

  free(*lista);
  *lista = NULL;
}

//faz uma busca preliminar do offset a ser inserido
//não faz sentido adicionar offsets duplicados a um nó
bool lista_inserir(LISTA *lista, long offset, int pos) {
  if (lista == NULL || offset < 0 || pos < 0 || lista_buscar(lista, offset) != -1) return false;

  NO *novo = malloc(sizeof(NO));
  if (novo == NULL) return false;
  
  NO *ante = lista->cabeca;
  for (int i = 0; i < pos && ante->prox != NULL; i++, ante = ante->prox);

  novo->offset = offset;
  novo->prox = ante->prox;
  ante->prox = novo;
  lista->tamanho++;

  return true;
}

int lista_remover(LISTA *lista, int pos) {
  if (lista == NULL || pos < 0) return -1;

  NO *ante = lista->cabeca;
  for (int i = 0; i < pos && ante->prox != NULL; i++, ante = ante->prox);

  NO *del = ante->prox;
  if (del == NULL) return false;

  ante->prox = del->prox;
  lista->tamanho--;

  free(del);
  return true;
}

long lista_get(LISTA *lista, int pos) {
  if (lista == NULL || pos < 0) return -1;

  NO *res = lista->cabeca->prox;
  for (int i = 0 ; i < pos && res != NULL; i++, res = res->prox);

  return res != NULL ? res->offset : -1;
}

long *lista_get_vetor(LISTA *lista) {
  if (lista == NULL || lista->tamanho == 0) return NULL;

  long* offsets = malloc(sizeof(long)*lista->tamanho);
  
  if (offsets == NULL) return NULL;
  NO *no = lista->cabeca->prox;
  for (int i = 0; no != NULL; i++, no = no->prox) offsets[i] = no->offset;
  return offsets;
}

int lista_buscar(LISTA *lista, long offset) {
  if (lista == NULL || offset < 0) return -2;

  NO *no = lista->cabeca->prox;
  for (int pos = 0; no != NULL; pos++, no = no->prox) {
    if (no->offset == offset) return pos;
  }
  return -1;
}

bool lista_vazia(LISTA *lista) {
  return lista != NULL ? lista->tamanho == 0 : false;
}

int lista_tamanho(LISTA *lista) {
  return lista != NULL ? lista->tamanho : -1;
}

void lista_print(LISTA *lista) {
  if (lista == NULL) return;

  NO *no = lista->cabeca->prox;
  while (no != NULL) {
    printf("%ld ", no->offset);
    no = no->prox;
  }
  printf("\n");
}

bool lista_inserir_inicio(LISTA *lista, long offset) {
    if (lista == NULL || offset < 0) return false;

    NO *novo = malloc(sizeof(NO));
    if (novo == NULL) return false;

    novo->offset = offset;
    novo->prox = lista->cabeca->prox;
    lista->cabeca->prox = novo;
    lista->tamanho++;

    return true;
}