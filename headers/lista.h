#ifndef LISTA_H
#define LISTA_H

#include <stdbool.h>

typedef struct lista_ LISTA;

LISTA* lista_criar();
void lista_apagar(LISTA**);

bool lista_inserir(LISTA*, long offset, int pos);

int lista_remover(LISTA*, int pos);

long lista_get(LISTA*, int pos);
long* lista_get_vetor(LISTA*);

int lista_buscar(LISTA*, long offset);
bool lista_vazia(LISTA*);
int lista_tamanho(LISTA*);

void lista_print(LISTA*);

bool lista_inserir_inicio(LISTA *lista, long offset);

#endif // !LISTA_H
