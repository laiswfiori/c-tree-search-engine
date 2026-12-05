#include <stdio.h>
#include <stdlib.h>

#include "lista.h"

typedef struct no_ NO;

struct no_ {
  ITEM* item;
  NO *prox;
};

struct lista_ {
  NO *cabeca;
  size_t tamanho;
};

LISTA* lista_criar() {
  LISTA *lista = (LISTA*) malloc(sizeof(LISTA));
  NO *cabeca = (NO*) malloc(sizeof(NO));
  if (lista == NULL || cabeca == NULL) return NULL;

  cabeca->item = NULL;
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

    item_apagar(&del->item);
    free(del);
  }

  free(*lista);
  *lista = NULL;
}

bool lista_inserir(LISTA *lista, ITEM **item, int pos) {
  if (lista == NULL || item == NULL || pos < 0) return false;

  NO *novo = malloc(sizeof(NO));
  if (novo == NULL) return false;
  
  NO *ante = lista->cabeca;
  for (int i = 0; i < pos && ante->prox != NULL; i++, ante = ante->prox);

  novo->item = *item;
  novo->prox = ante->prox;
  ante->prox = novo;
  lista->tamanho++;

  *item = NULL;
  return true;
}

bool lista_remover(LISTA* lista, int pos) {
  if (lista == NULL || pos < 0) return false;

  NO *ante = lista->cabeca;
  for (int i = 0; i < pos && ante->prox != NULL; i++, ante = ante->prox);

  NO *del = ante->prox;
  if (del == NULL) return false;

  ante->prox = del->prox;
  lista->tamanho--;

  item_apagar(&del->item);
  free(del);
  return true;
}

ITEM* lista_get(LISTA *lista, int pos) {
  if (lista == NULL || pos < 0) return NULL;

  NO *res = lista->cabeca->prox;
  for (int i = 0 ; i < pos && res != NULL; i++, res = res->prox);

  return res != NULL ? item_copiar(res->item) : NULL;
}

int lista_buscar(LISTA* lista, ITEM* item) {
  if (lista == NULL || item == NULL) return -1;

  NO *no = lista->cabeca->prox;
  for (int pos = 0; no != NULL; pos++, no = no->prox) {
    if (item_comparar(no->item, item)) return pos;
  }
  return -1;
}

bool lista_vazia(LISTA* lista) {
  return lista != NULL ? lista->tamanho == 0 : false;
}

int lista_tamanho(LISTA* lista) {
  return lista != NULL ? lista->tamanho : -1;
}

void lista_imprimir(LISTA* lista) {
  if (lista == NULL || lista->tamanho == 0) return;
  NO* no = lista->cabeca->prox;
  printf("%d", item_get_chave(no->item));
  for (no = no->prox; no != NULL; no = no->prox) {
    printf(", %d", item_get_chave(no->item));
  }
  printf("\n");
}
