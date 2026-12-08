#ifndef INDEXACAO_H
#define INDEXACAO_H

#include <stddef.h>
#include "def.h"

typedef struct {
    long long registros_lidos;
    long long registros_indexados;
} EstatisticasIndexacao;

/*
 * Função chamada para cada registro válido.
 *
 * Para CHAVE_NUM:
 *   chave_num recebe o valor numérico.
 *
 * Para CHAVE_TXT:
 *   chave_texto recebe o texto da chave.
 *
 * O texto só pode ser utilizado enquanto o ITEM
 * correspondente ainda existir. Se precisar guardá-lo,
 * a função callback deverá fazer uma cópia.
 *
 * Retorne 0 para continuar ou diferente de 0 para interromper.
 */
typedef int (*PROCESSAR_CHAVE)(
    TipoChave tipo,
    double chave_num,
    const char *chave_texto,
    long offset,
    void *contexto
);

int indexacao_percorrer(
    const char *caminho_csv,
    const Dataset *dataset,
    const char *campo,
    char delimitador,
    long long limite,
    PROCESSAR_CHAVE processar,
    void *contexto,
    EstatisticasIndexacao *estatisticas,
    char *err,
    size_t errn
);

#endif
