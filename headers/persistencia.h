#ifndef PERSISTENCIA_H
#define PERSISTENCIA_H

#include <stdint.h>
#include <stddef.h>
#include <stdio.h>

#include "metadados.h"

#define IDX_VERSAO 2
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
    char coluna[IDX_TAM_COLUNA];
    char caminho_dados[IDX_TAM_CAMINHO];
    MetadadosArquivo metadados;
    uint64_t quantidade_nos;
} CabecalhoIndice;

/* Implementado: cria um .idx contendo somente o cabeçalho. */
int persistencia_criar(
    const char *caminho_idx,
    const CabecalhoIndice *cabecalho,
    char *err,
    size_t errn
);

/* Implementado: lê e valida somente o cabeçalho. */
int persistencia_ler_cabecalho(
    const char *caminho_idx,
    CabecalhoIndice *cabecalho,
    char *err,
    size_t errn
);

/*
 * PENDENTE: gravar os nós da árvore em pré/pós-ordem com marcadores de NULL,
 * chaves, offsets e vínculos entre filhos. Também salvar altura da AVL e cor
 * dos nós rubro-negros. A gravação precisa preservar a topologia exata.
 */
int persistencia_salvar_nos(
    const char *caminho_idx,
    const void *arvore,
    TipoArvoreIndice tipo,
    TipoChaveIndice tipo_chave,
    char *err,
    size_t errn
);

/*
 * PENDENTE: ler os nós gravados e reconstruir a árvore com a mesma topologia,
 * restaurando alturas/cores/offsets. Depende de funções de reconstrução da P1.
 */
int persistencia_carregar_nos(
    const char *caminho_idx,
    void **arvore,
    TipoArvoreIndice tipo,
    TipoChaveIndice tipo_chave,
    char *err,
    size_t errn
);

#endif