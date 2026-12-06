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

/* Carrega o .idx e reconstrói a árvore correspondente. */
Indice *indice_carregar(const char *caminho_idx, char *err, size_t errn);

/* Compara tamanho e hash do CSV com o cabeçalho do índice. */
int indice_validar_dados(
    const Indice *idx,
    const char *dados,
    char *err,
    size_t errn
);

/* Define uma nova linha de base para os contadores, sem alterar a árvore. */
void indice_zerar_contadores(Indice *idx);

/*
 * PENDENTE — P3 / alinhamento de interface:
 * A assinatura solicitada retorna ITEM*, mas os nós atuais das árvores guardam
 * chave + LISTA de offsets, não um ITEM. Definir com P3/P1 se o retorno será
 * uma estrutura de resultado (chave + offsets) ou se será lido um ITEM do CSV.
 */
const ITEM *indice_buscar(Indice *idx, const ITEM *procurado);

/* Retorna os contadores desde a ultima chamada a indice_zerar_contadores. */
ContadoresArvore indice_contadores(const Indice *idx);

/* Executa a indexacao. Retorna 0 em sucesso e 1 em erro. */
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
