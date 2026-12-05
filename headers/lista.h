#ifndef LISTA_H
#define LISTA_H

#include <stdbool.h>

typedef struct lista_ LISTA;

LISTA* lista_criar();
void lista_apagar(LISTA**);

bool lista_inserir(LISTA*, long offset, int pos);

bool lista_remover(LISTA*, int pos);

size_t lista_get(LISTA*, int pos);

int lista_buscar(LISTA*, long offset);
bool lista_vazia(LISTA*);
int lista_tamanho(LISTA*);

#endif // !LISTA_H
