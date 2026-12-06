#ifndef INDICE_H
#define INDICE_H

#include <stddef.h>
#include <stdint.h>

#include "persistencia.h"
#include "item.h"

/* Estrutura opaca: a implementação interna será definida em indice.c. */
typedef struct indice_ Indice;

/* Contadores solicitados pela P3. */
typedef struct {
    uint64_t comparacoes;
    uint64_t rotacoes;
    uint64_t recolorizacoes;
} ContadoresArvore;

/*
 * PENDENTE — P3:
 * Abrir o .idx, validar cabeçalho/versão, alocar a árvore correta e reconstruir
 * todos os nós preservando filhos, offsets, alturas AVL e cores rubro-negras.
 * Retorna Indice* em sucesso ou NULL em erro.
 */
Indice *indice_carregar(const char *caminho_idx, char *err, size_t errn);

/*
 * PENDENTE — P3:
 * Calcular metadados (tamanho + hash) do CSV indicado por `dados` e comparar
 * com os metadados armazenados no cabeçalho do índice.
 * Retorna 0 se compatível e -1 se incompatível/erro.
 */
int indice_validar_dados(
    const Indice *idx,
    const char *dados,
    char *err,
    size_t errn
);

/*
 * PENDENTE — P3:
 * Zerar os contadores internos da árvore sem alterar nós, chaves ou offsets.
 */
void indice_zerar_contadores(Indice *idx);

/*
 * PENDENTE — P3 / alinhamento de interface:
 * A assinatura solicitada retorna ITEM*, mas os nós atuais das árvores guardam
 * chave + LISTA de offsets, não um ITEM. Definir com P3/P1 se o retorno será
 * uma estrutura de resultado (chave + offsets) ou se será lido um ITEM do CSV.
 */
const ITEM *indice_buscar(Indice *idx, const ITEM *procurado);

/*
 * PENDENTE — P3:
 * Consultar os contadores da árvore e preencher a struct. Definir com P1 como
 * obter recolorizações (ABB/AVL podem retornar zero).
 */
ContadoresArvore indice_contadores(const Indice *idx);

/*
 * PENDENTE — P2:
 * Resolver dataset/leitor, inferir/validar tipo de chave, criar a árvore,
 * percorrer o CSV via indexacao_percorrer, inserir chave->offset, obter
 * metadados, gravar cabeçalho e nós no .idx.
 * Contrato de retorno: 0 sucesso; 1 erro (mantendo a convenção pedida pela P3).
 */
int executar_indexacao(
    const char *leitor,
    const char *entrada,
    const char *arvore,
    const char *chave,
    const char *tipo_chave,
    long long limite,
    char delimitador,
    const char *caminho_idx
);

/* Libera o wrapper Indice e a árvore carregada (quando a propriedade estiver definida). */
void indice_destruir(Indice **idx);

#endif
