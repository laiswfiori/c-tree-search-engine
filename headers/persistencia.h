#ifndef PERSISTENCIA_H
#define PERSISTENCIA_H

#include <stdint.h>
#include <stddef.h>
#include <stdio.h>

#include "metadados.h"

#define IDX_VERSAO 3
#define IDX_TAM_LEITOR 16
#define IDX_TAM_COLUNA 128
#define IDX_TAM_CAMINHO 512

typedef enum {
    IDX_ABB = 1,
    IDX_AVL = 2,
    IDX_RUBRO_NEGRA = 3
} TipoArvoreIndice;

typedef enum {
    IDX_CHAVE_INT = 1,
    IDX_CHAVE_DOUBLE = 2,
    IDX_CHAVE_STRING = 3
} TipoChaveIndice;

typedef struct {
    TipoArvoreIndice arvore;
    TipoChaveIndice tipo_chave;
    char leitor[IDX_TAM_LEITOR];
    char coluna[IDX_TAM_COLUNA];
    char caminho_dados[IDX_TAM_CAMINHO];
    MetadadosArquivo metadados;
    uint64_t quantidade_nos;
} CabecalhoIndice;

/* Cria o cabeçalho do .idx; a serialização da árvore é anexada em seguida. */
int persistencia_criar(
    const char *caminho_idx,
    const CabecalhoIndice *cabecalho,
    char *err,
    size_t errn
);

/* Lê e valida o cabeçalho do .idx. */
int persistencia_ler_cabecalho(
    const char *caminho_idx,
    CabecalhoIndice *cabecalho,
    char *err,
    size_t errn
);

/* Serializa a árvore usando as funções *_write_index da P1. */
int persistencia_salvar_nos(
    const char *caminho_idx,
    const void *arvore,
    TipoArvoreIndice tipo,
    TipoChaveIndice tipo_chave,
    char *err,
    size_t errn
);

/* Reconstrói a árvore usando as funções *_read_index da P1. */
int persistencia_carregar_nos(
    const char *caminho_idx,
    void **arvore,
    TipoArvoreIndice tipo,
    TipoChaveIndice tipo_chave,
    char *err,
    size_t errn
);

#endif