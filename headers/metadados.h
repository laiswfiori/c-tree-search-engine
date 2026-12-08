#ifndef METADADOS_H
#define METADADOS_H

#include <stdint.h>
#include <stddef.h>
#include <time.h>

typedef struct {
    uint64_t tamanho;
    time_t ultima_modificacao;
    uint64_t hash; /* FNV-1a de 64 bits calculado sobre todos os bytes do arquivo. */
} MetadadosArquivo;

/*
 * Obtém tamanho, data de modificação e hash do arquivo.
 * Retorno: 0 = sucesso; -1 = erro.
 */
int obter_metadados_arquivo(
    const char *caminho,
    MetadadosArquivo *metadados,
    char *err,
    size_t errn
);

/* Retorna 1 se tamanho e hash forem iguais; 0 caso contrário. */
int metadados_iguais(
    const MetadadosArquivo *a,
    const MetadadosArquivo *b
);

#endif