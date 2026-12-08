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

typedef struct {
    uint64_t registros_lidos;
    uint64_t registros_indexados;
    uint64_t chaves_distintas;
    int altura;
    uint64_t comparacoes_insercao;
    uint64_t rotacoes;
    uint64_t recolorizacoes;
    double build_ms;
    double save_index_ms;
} ResultadoIndexacao;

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

/* Busca exata e devolve uma cópia de todos os offsets da chave encontrada. */
int indice_buscar(Indice *idx, const char *valor, long **offsets, size_t *quantidade);
const char *indice_coluna(const Indice *idx);
const char *indice_leitor(const Indice *idx);
TipoChaveIndice indice_tipo_chave(const Indice *idx);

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
    const char *caminho_idx,
    ResultadoIndexacao *resultado
);

/* Libera o wrapper Indice e a árvore carregada (quando a propriedade estiver definida). */
void indice_destruir(Indice **idx);

#endif
